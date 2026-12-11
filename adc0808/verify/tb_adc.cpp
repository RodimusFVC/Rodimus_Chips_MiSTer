// tb_adc.cpp — lockstep bench: rtl/adc0808.sv (one instance per DIV in tb_top.sv) vs adc_ref.h (MAME transcription).
//
// Every clock, every instance gets its own pins; the reference gets the same pins through clock() (the RTL's order).
// Compared after EVERY clock: dout vs m_sar, eoc vs m_eoc, eoc_ff vs the flip-flop, state vs m_state (same enum
// order), countdown vs the reference timer, start latch vs m_start, address vs m_address.
//
// usage: Vtb_top [all|directed|random] [--seed S] [--seeds K] [--cycles N]
#include "Vtb_top.h"
#include "verilated.h"
#include "adc_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <algorithm>

static const int N = 4;
static const int DIVS[N] = {1, 2, 3, 48};
static const char *SN[4] = {"IDLE", "START", "READY", "RUNNING"};

static std::mt19937_64 rng(1);
static inline uint64_t R() { return rng(); }
static inline bool P(double p) { return (R() % 1000000) < (uint64_t)(p * 1000000); }

struct Pins { bool reset = false; int start = 0; bool ale = false, aos = false, rd = false; int addr = 0; };

struct Cov {
	uint64_t rise_in[4] = {}, upd[4] = {};             // start rising edges by state; update_state calls by state
	uint64_t done = 0, cut = 0, restart_run = 0, end_rd = 0, end_aos = 0, ale_run = 0, aos_high = 0,
	         vin_mid = 0, reset_run = 0, fall_rearm = 0, rd_ff = 0;
};

struct Inst {
	int D;
	adc0808_ref *ref;
	u8 vin[8];
	Pins p;
	Cov c;
	// random driver
	int mode = 0;                                        // 0 board, 1 pin level, 2 chaos
	double p_rd = 0, p_ale = 0, p_vin = 0, p_aos = 0, p_flip = 0, p_rst = 0;
	long wait = 0;                                       // board: clocks to the next aos; pin: clocks to the next edge
	long run_at = -1;                                    // clock RUNNING was entered (cut-short detection)
	u8 run_val = 0;                                      // sample taken on entering RUNNING
	// history for divergence dumps
	struct H { uint64_t cyc; Pins p; u8 st, sar, eoc, ff; uint32_t t; };
	H hist[16]; unsigned hn = 0;
	std::vector<Pins> script; size_t sp = 0;            // directed
};

static Inst I[N];
static Vtb_top *top;
static uint64_t cyc = 0;

static void reroll(Inst &x)
{
	x.mode  = R() % 3;
	x.p_rd  = (R() % 1000) / 1000.0 * 0.05;
	x.p_ale = (R() % 1000) / 1000.0 * 0.02;
	x.p_vin = (R() % 1000) / 1000.0 * 0.05;
	x.p_aos = (R() % 1000) / 1000.0 * 0.05;
	x.p_flip = (R() % 1000) / 1000.0 * 0.05;
	x.p_rst = P(0.3) ? 0.00002 : 0;
}

// random pins for the next clock
static void drive_random(Inst &x)
{
	Pins &p = x.p;
	p.reset = P(x.p_rst);
	p.ale = false; p.aos = false; p.rd = false;
	p.addr = R() & 7;
	if (P(x.p_vin)) { int n = R() & 7; x.vin[n] = P(0.1) ? 0xff : u8(R()); }
	switch (x.mode) {
		case 0:                                          // board: aos now and then, read before (Escape) or any time
			if (x.wait > 0) x.wait--;
			else {
				p.aos = true;
				p.rd = P(0.5);
				long span = 80L * x.D;
				x.wait = P(0.3) ? (R() % (3 * x.D + 1)) : (P(0.5) ? 66L * x.D + (R() % (4 * x.D + 1)) - 2 * x.D : R() % span);
			}
			if (P(x.p_rd)) p.rd = true;
			if (P(x.p_ale * 0.2)) p.ale = true;
			p.start = 0;
			break;
		case 1:                                          // pin level: start held for random lengths, ale / rd
			if (x.wait > 0) x.wait--;
			else {
				p.start ^= 1;
				x.wait = P(0.4) ? (R() % (3 * x.D + 2)) : R() % (90L * x.D);
			}
			if (P(x.p_ale)) p.ale = true;
			if (P(x.p_rd)) p.rd = true;
			if (P(x.p_aos * 0.1)) p.aos = true;
			break;
		default:                                         // chaos
			if (P(x.p_flip)) p.start ^= 1;
			p.ale = P(x.p_ale * 4);
			p.aos = P(x.p_aos);
			p.rd = P(x.p_rd * 4);
			break;
	}
}

static void dump_and_die(Inst &x, int i, const char *what)
{
	fprintf(stderr, "DIVERGENCE cyc %llu inst %d (DIV %d): %s\n", (unsigned long long)cyc, i, x.D, what);
	fprintf(stderr, "  rtl: st %s t %u start %u adr %u sar %02x eoc %u ff %u\n",
	        SN[(top->st >> (i * 2)) & 3], unsigned((top->tmr >> (i * 16)) & 0xffff), unsigned((top->mstart >> i) & 1),
	        unsigned((top->adr >> (i * 3)) & 7), unsigned((top->dout >> (i * 8)) & 0xff), unsigned((top->eoc >> i) & 1),
	        unsigned((top->eoc_ff >> i) & 1));
	fprintf(stderr, "  ref: st %s t %u start %d adr %d sar %02x eoc %d ff %d\n", SN[x.ref->m_state], x.ref->timer,
	        x.ref->m_start, x.ref->m_address, x.ref->m_sar, x.ref->eoc_r(), x.ref->eoc_ff);
	fprintf(stderr, "  last clocks (pins in, ref state after):\n");
	for (unsigned k = 0; k < 16; k++) {
		const Inst::H &h = x.hist[(x.hn + k) & 15];
		fprintf(stderr, "   %8llu rst %d start %d ale %d aos %d rd %d addr %d | %-7s t %5u sar %02x eoc %u ff %u\n",
		        (unsigned long long)h.cyc, h.p.reset, h.p.start, h.p.ale, h.p.aos, h.p.rd, h.p.addr, SN[h.st], h.t,
		        h.sar, h.eoc, h.ff);
	}
	exit(1);
}

// one clock for every instance: pins in, both sides step, compare
static void step()
{
	top->clk = 0;
	CData rst = 0, start = 0, ale = 0, aos = 0, rd = 0;
	SData addr = 0;
	for (int w = 0; w < 8; w++) top->vin[w] = 0;
	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		rst |= CData(x.p.reset) << i; start |= CData(x.p.start & 1) << i; ale |= CData(x.p.ale) << i;
		aos |= CData(x.p.aos) << i; rd |= CData(x.p.rd) << i; addr |= SData(x.p.addr & 7) << (i * 3);
		for (int n = 0; n < 8; n++) top->vin[i * 2 + n / 4] |= uint32_t(x.vin[n]) << ((n % 4) * 8);
	}
	top->reset = rst; top->start = start; top->ale = ale; top->aos = aos; top->rd = rd; top->addr = addr;
	top->eval();
	top->clk = 1;
	top->eval();
	cyc++;
	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		adc0808_ref &r = *x.ref;
		auto s0 = r.m_state; int start0 = r.m_start; uint32_t t0 = r.timer;
		for (int n = 0; n < 8; n++) r.in[n] = x.vin[n];
		// coverage, from the reference's view of this clock (computed before stepping it)
		bool will_fire = t0 == 1 && !x.p.reset;
		if (!x.p.reset) {
			if (will_fire) {
				x.c.upd[s0]++;
				if (s0 == adc0808_ref::STATE_CONVERSION_RUNNING) {
					x.c.done++;
					if (x.run_at >= 0 && long(cyc) - x.run_at < 64L * x.D) x.c.cut++;
					if (x.p.rd) x.c.end_rd++;
					if (x.p.aos) x.c.end_aos++;
					if (r.in[r.m_address] != x.run_val) x.c.vin_mid++;
				}
			}
			auto s_after_timer = s0;
			if (will_fire) s_after_timer = s0 == adc0808_ref::STATE_CONVERSION_START ? adc0808_ref::STATE_CONVERSION_READY :
			                               s0 == adc0808_ref::STATE_CONVERSION_READY ? adc0808_ref::STATE_CONVERSION_RUNNING :
			                               adc0808_ref::STATE_IDLE;
			// start_w(pin) runs before aos: after it m_start == pin, so an aos rises exactly when the pin is low
			bool pin_rise = x.p.start && !start0;
			auto s_after_pin = pin_rise ? adc0808_ref::STATE_CONVERSION_START : s_after_timer;
			if (pin_rise) { x.c.rise_in[s_after_timer]++; if (s_after_timer == adc0808_ref::STATE_CONVERSION_RUNNING) x.c.restart_run++; }
			if (!x.p.start && start0) x.c.fall_rearm++;
			if (x.p.aos && x.p.start) x.c.aos_high++;
			if (x.p.aos && !x.p.start) { x.c.rise_in[s_after_pin]++; if (s_after_pin == adc0808_ref::STATE_CONVERSION_RUNNING) x.c.restart_run++; }
			if (x.p.ale && s_after_pin == adc0808_ref::STATE_CONVERSION_RUNNING) x.c.ale_run++;
			if (x.p.rd && r.eoc_ff) x.c.rd_ff++;
		}
		else if (s0 == adc0808_ref::STATE_CONVERSION_RUNNING) x.c.reset_run++;
		r.clock(x.p.reset, x.p.start, x.p.ale, x.p.aos, x.p.rd, x.p.addr);
		if (r.m_state == adc0808_ref::STATE_CONVERSION_RUNNING && s0 != adc0808_ref::STATE_CONVERSION_RUNNING) {
			x.run_at = long(cyc);
			x.run_val = r.m_sar;
		}
		Inst::H &h = x.hist[x.hn++ & 15];
		h = {cyc, x.p, u8(r.m_state), r.m_sar, u8(r.eoc_r()), u8(r.eoc_ff), r.timer};
		// compare
		if (((top->dout >> (i * 8)) & 0xff) != r.m_sar)            dump_and_die(x, i, "dout");
		if (((top->eoc >> i) & 1) != unsigned(r.eoc_r()))          dump_and_die(x, i, "eoc");
		if (((top->eoc_ff >> i) & 1) != unsigned(r.eoc_ff))        dump_and_die(x, i, "eoc_ff");
		if (((top->st >> (i * 2)) & 3) != unsigned(r.m_state))     dump_and_die(x, i, "state");
		if (((top->tmr >> (i * 16)) & 0xffff) != r.timer)          dump_and_die(x, i, "timer");
		if (((top->mstart >> i) & 1) != unsigned(r.m_start))       dump_and_die(x, i, "start latch");
		if (((top->adr >> (i * 3)) & 7) != unsigned(r.m_address))  dump_and_die(x, i, "address");
	}
}

static void reset_all()
{
	for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.reset = true; }
	step();
	for (int i = 0; i < N; i++) { I[i].p.reset = false; I[i].run_at = -1; }
}

// ---------------- directed ----------------
// times in ADC clocks (scaled by each instance's DIV); every scenario starts from reset
struct Op { long at; Pins p; bool set_vin; int ch; u8 v; };

static void run_script(const std::vector<Op> &ops, long len_adc)
{
	reset_all();
	long len = 0;
	for (int i = 0; i < N; i++) len = std::max(len, len_adc * I[i].D + 4);
	for (long k = 0; k < len; k++) {
		for (int i = 0; i < N; i++) {
			Inst &x = I[i];
			int keep_start = x.p.start;
			x.p = Pins(); x.p.start = keep_start;
			for (const Op &o : ops) {
				if (o.at * x.D != k) continue;
				if (o.set_vin) { x.vin[o.ch] = o.v; continue; }
				x.p = o.p;
			}
		}
		step();
	}
}

static Pins aos(int a, bool rd = false) { Pins p; p.aos = true; p.addr = a; p.rd = rd; return p; }
static Pins lvl(int s) { Pins p; p.start = s; return p; }
static Pins alep(int a) { Pins p; p.ale = true; p.addr = a; return p; }
static Pins rdp() { Pins p; p.rd = true; return p; }

static void directed()
{
	uint64_t c0 = cyc;
	for (int ch = 0; ch < 8; ch++) {                                    // one conversion per channel, read after
		std::vector<Op> s = { {0, {}, true, ch, u8(0x10 * ch + 3)}, {1, aos(ch), false, 0, 0}, {40, {}, true, ch, u8(0xf0 - ch)},
		                      {70, rdp(), false, 0, 0} };
		run_script(s, 75);
	}
	for (long f = 1; f <= 70; f++)                                      // start pin falling at every ADC clock of a conversion
		run_script({ {1, lvl(1), false, 0, 0}, {1 + f, lvl(0), false, 0, 0} }, 80);
	for (long r2 = 1; r2 <= 70; r2 += 3)                                // restart by aos at every phase
		run_script({ {1, aos(1), false, 0, 0}, {1 + r2, aos(2), false, 0, 0} }, 150);
	for (long a2 = 1; a2 <= 70; a2 += 3)                                // ale at every phase
		run_script({ {0, {}, true, 5, 0x55}, {1, aos(4), false, 0, 0}, {1 + a2, alep(5), false, 0, 0} }, 80);
	run_script({ {1, aos(0), false, 0, 0}, {67, aos(6, true), false, 0, 0} }, 140);        // end + read + aos together
	run_script({ {1, lvl(1), false, 0, 0}, {5, aos(7), false, 0, 0}, {9, lvl(0), false, 0, 0} }, 90);   // aos with start high
	printf("directed: %llu clocks x %d instances, 0 divergences\n", (unsigned long long)(cyc - c0), N);
}

// ---------------- random ----------------
static void random_run(long cycles)
{
	for (int i = 0; i < N; i++) { reroll(I[i]); I[i].wait = 0; }
	for (long k = 0; k < cycles; k++) {
		for (int i = 0; i < N; i++) {
			if ((k & 4095) == 0) reroll(I[i]);
			drive_random(I[i]);
		}
		step();
	}
}

static int coverage_report()
{
	int holes = 0;
	for (int i = 0; i < N; i++) {
		const Cov &c = I[i].c;
		printf("DIV %2d: rise in IDLE/START/READY/RUN %llu/%llu/%llu/%llu, update IDLE/START/READY/RUN %llu/%llu/%llu/%llu\n"
		       "        done %llu cut %llu restart_run %llu end+rd %llu end+aos %llu ale_run %llu aos_high %llu vin_mid %llu"
		       " reset_run %llu fall %llu rd_ff %llu\n",
		       DIVS[i], (unsigned long long)c.rise_in[0], (unsigned long long)c.rise_in[1], (unsigned long long)c.rise_in[2],
		       (unsigned long long)c.rise_in[3], (unsigned long long)c.upd[0], (unsigned long long)c.upd[1],
		       (unsigned long long)c.upd[2], (unsigned long long)c.upd[3], (unsigned long long)c.done,
		       (unsigned long long)c.cut, (unsigned long long)c.restart_run, (unsigned long long)c.end_rd,
		       (unsigned long long)c.end_aos, (unsigned long long)c.ale_run, (unsigned long long)c.aos_high,
		       (unsigned long long)c.vin_mid, (unsigned long long)c.reset_run, (unsigned long long)c.fall_rearm,
		       (unsigned long long)c.rd_ff);
		const uint64_t need[] = {c.rise_in[0], c.rise_in[1], c.rise_in[2], c.rise_in[3], c.upd[0], c.upd[1], c.upd[2],
		                         c.upd[3], c.done, c.cut, c.restart_run, c.end_rd, c.end_aos, c.ale_run, c.aos_high,
		                         c.vin_mid, c.reset_run, c.fall_rearm, c.rd_ff};
		for (int k = 0; k < int(sizeof need / sizeof need[0]); k++) {
			// DIV 1 exception (asserted, not skipped): START always lasts one clock and its timer (1) fires before
			// any pin event of the next clock, so a start rising edge while in START cannot happen.
			if (DIVS[i] == 1 && k == 1) {
				if (need[k] != 0) { printf("DIV 1: start rising in START is unreachable but counted %llu\n", (unsigned long long)need[k]); holes++; }
				continue;
			}
			if (need[k] == 0) holes++;
		}
	}
	printf("coverage: %d holes\n", holes);
	return holes;
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	std::string what = "all";
	uint64_t seed = 1; int seeds = 8; long cycles = 4000000;
	for (int a = 1; a < argc; a++) {
		std::string s = argv[a];
		if (s == "--seed" && a + 1 < argc) seed = strtoull(argv[++a], nullptr, 0);
		else if (s == "--seeds" && a + 1 < argc) seeds = atoi(argv[++a]);
		else if (s == "--cycles" && a + 1 < argc) cycles = atol(argv[++a]);
		else if (s[0] != '-' && s[0] != '+') what = s;
	}
	top = new Vtb_top;
	top->clk = 0;
	top->reset = 0xf;
	top->eval();                                         // outputs (divno) are valid only after a first eval
	for (int i = 0; i < N; i++) {
		I[i].D = DIVS[i];
		I[i].ref = new adc0808_ref(DIVS[i]);
		for (auto &v : I[i].vin) v = 0xff;
		if (((top->divno >> (i * 16)) & 0xffff) != uint64_t(DIVS[i])) {
			fprintf(stderr, "tb_top DIV %d != DIVS[%d] %d\n", int((top->divno >> (i * 16)) & 0xffff), i, DIVS[i]);
			return 2;
		}
	}
	reset_all();                                         // power-on state on both sides before any suite
	if (what == "all" || what == "directed") directed();
	if (what == "all" || what == "random") {
		for (int s = 0; s < seeds; s++) {
			rng.seed(seed + s);
			random_run(cycles);
			printf("random seed %llu: %ld clocks x %d instances, 0 divergences\n", (unsigned long long)(seed + s), cycles, N);
		}
	}
	int holes = (what == "all") ? coverage_report() : 0;
	delete top;
	return holes ? 3 : 0;
}
