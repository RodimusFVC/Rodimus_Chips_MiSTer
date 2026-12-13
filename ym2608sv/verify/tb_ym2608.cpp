// Copyright (C) 2026 Rodimus
// tb_ym2608.cpp -- lockstep bench: ym2608sv (Verilator model of tb_top) against MAME's own ym2608_device
// (verify/ref_api.*: MAME's ymopn.cpp + ymfm compiled unmodified). Adapted from ym2203sv/verify/tb_ym2203.cpp (ours).
//
//   Vtb_top <mode> <ticks> <seed> [r<min>-<max>] [j] [m<max>] [a<max>] [cR] [cM]
//     mode: music | chaos | timers | ssg | rhythm | adpcmb | lfo | edge | quiet
//     r: clk / ce (default 6-6), j: jitter, m: ADPCM-B memory latency 0..max clk (default 8), a: rhythm ROM latency
//     controls that must fail: cR = the RTL's rhythm ROM differs from MAME's (every byte ^ 0x11), cM = the same for
//     the ADPCM-B memory, cL = port-3 accesses not spaced for the memory latency (must break the contract: exit 3)
//
// Time: the reference runs on the shim's exact clock (half chip clocks): chip clock (ce) k at time 2k, every bus event
// of a clk at 2 * (ce pulses before that clk) + 1, so events come before the ce of their own clk. Every clk the bench
// moves the reference to the clk's time and compares the bus side (dout for the current A1 / A0 and address latch,
// /IRQ, IRQ mask / enable / flag control, busy time left, both timers, status flags, timer / mode registers, address
// latch, prescaler, FM sample count, output sample index, port write callbacks), then applies the clk's events (/IC
// falling edge, write, read with its side effects: the RTL's dout of that clk must equal MAME's read), then the output
// tick (every 24th ce): MAME generates the sample and the bench keeps its outputs and whole state; at the RTL's
// sample_ce it compares the three outputs and the whole state: FM registers (both banks) as the RTL keeps them, LFO,
// key-on sources, envelope / prepare counters, modified flag, active mask, the 24 operators, the 6 feedback pipes,
// the SSG, the resampler, the 6 rhythm channels and their registers. The ADPCM-B unit works at the pins: its whole
// state (registers, status, buffer, addresses, ADPCM state) is compared whenever it has no event or memory access
// outstanding, the memory writes are compared in order. Memories: rhythm ROM (8 KB) and ADPCM-B memory (2 MB) hold
// random bytes, answered after a random latency. Exit 0 = no mismatch, 1 = mismatch, 3 = stimulus outside the contract.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cinttypes>
#include <deque>
#include <map>
#include <random>
#include <string>
#include <vector>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_api.h"

#define U(n) (top->tb_top__DOT__u__DOT__u_opn__DOT__##n)
#define A(n) (top->tb_top__DOT__u__DOT__u_a__DOT__##n)
#define B(n) (top->tb_top__DOT__u__DOT__u_b__DOT__##n)

struct Snap { int32_t out[3]; ym_ref_state s; uint64_t clk; bool rs_before; };

static const int OPOFF[12] = { 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14 };
static uint8_t g_rom[0x2000], g_romM[0x2000];      // rhythm ROM: the RTL's, MAME's (equal unless control cR)
static std::vector<uint8_t> g_memM, g_memR;      // ADPCM-B memory: MAME's side, the RTL's side
static std::deque<std::pair<uint32_t, uint8_t>> g_wlogM;

class Bench
{
public:
	Vtb_top *top;
	ym_ref *ref = nullptr;
	std::mt19937_64 rng;
	uint32_t clock_hz = 8000000;
	std::map<std::string, uint64_t> cov;
	// pins
	int cs_n = 1, we_n = 1, rd_n = 1, a0 = 0, a1 = 0, din = 0, ic_n = 1, ce = 0, rst = 0, pa = 0xff, pb = 0xff;
	// mirror of the RTL's capture registers
	int stb_prev = 0, rstb_prev = 0, ic_prev = 1, cecnt = 0, a0_h = 0, a1_h = 0, d_h = 0, ra0_h = 0, ra1_h = 0;
	int64_t nce = 0;
	uint64_t clks = 0, ticks = 0, samples = 0, max_proc = 0, rtl_port_calls[2] = { 0, 0 }, reads = 0, bcomp = 0;
	std::deque<Snap> snaps;
	int last_fb1[6] = { 0 }, fb0x[6] = { 0 };
	int last_tc = -1;
	bool adj_next = false, adj_cur = false, reset_pending = false, b_dirty = true;
	// ce generator
	unsigned rmin = 6, rmax = 6, rper = 6;
	bool jitter = false;
	uint64_t next_ce = 0;
	// memories
	unsigned mlat = 8, alat = 4;
	bool ctl_rom = false, ctl_mem = false, ctl_lat = false;
	bool ra_pend = false, mb_pend = false;
	unsigned ra_cnt = 0, mb_cnt = 0, ra_a = 0, mb_a = 0, mb_wd = 0, mb_w = 0;
	// bus driver
	struct W { int kind, port, d; };             // kind 0 write, 1 /IC pulse, 2 idle (d clks), 3 power-on, 4 read,
	                                             // 5 idle until an ADPCM-B memory read is out (at most d clks)
	std::deque<W> wq;
	int gapmin = 24;
	int hold = 0;                                // rhythm mode: items left without key on / dump
	uint64_t dbg_lo = ~0ull, dbg_hi = 0;

	uint64_t u(uint64_t n) { return n ? rng() % n : 0; }
	bool p(double x) { return std::uniform_real_distribution<double>(0, 1)(rng) < x; }
	Bench(uint64_t seed) : rng(seed) { top = new Vtb_top; }

	void fail(const char *fmt, ...)
	{
		va_list ap;
		va_start(ap, fmt);
		printf("MISMATCH tick %" PRIu64 " sample %" PRIu64 " clk %" PRIu64 ": ", ticks, samples, clks);
		vprintf(fmt, ap);
		printf("\n");
		va_end(ap);
		exit(1);
	}
	static int sx(uint64_t v, int bits) { int s = 64 - bits; return int(int64_t(v << s) >> s); }

	// ---------------------------------------------------------------- power-on
	void power_on()
	{
		static const uint32_t clocks[3] = { 8000000, 7987200, 4000000 };
		clock_hz = clocks[u(3)];
		rst = 1; cs_n = 1; we_n = 1; rd_n = 1; ic_n = 1; ce = 0;
		for (int k = 0; k < 3 + int(u(3)); k++) clock();
		rst = 0;
		if (ref) ym_ref_destroy(ref);
		for (int i = 0; i < 0x2000; i++) { g_romM[i] = uint8_t(rng()); g_rom[i] = g_romM[i] ^ (ctl_rom ? 0x11 : 0); }
		for (size_t i = 0; i < g_memM.size(); i++) { g_memM[i] = uint8_t(rng()); g_memR[i] = g_memM[i] ^ (ctl_mem ? 0x11 : 0); }
		g_wlogM.clear();
		ref = ym_ref_create(clock_hz, g_romM);
		snaps.clear();
		for (int c = 0; c < 6; c++) last_fb1[c] = fb0x[c] = 0;
		last_tc = -1;
		nce = 0;
		adj_next = adj_cur = false;
		b_dirty = true;
		rtl_port_calls[0] = rtl_port_calls[1] = 0;
		cov["power_on"]++;
		next_ce = clks + 1;
	}

	// ---------------------------------------------------------------- memories (fleet request / ack ports)
	void memories()
	{
		top->ra_ack = 0;
		top->mb_ack = 0;
		if (rst) { ra_pend = mb_pend = false; return; }
		if (top->ra_req) {
			if (!ra_pend) { ra_pend = true; ra_cnt = unsigned(u(alat + 1)); ra_a = top->ra_addr; }
			else if (top->ra_addr != ra_a) fail("rhythm ROM address changed while requested");
			if (ra_cnt == 0) { top->ra_ack = 1; top->ra_data = g_rom[ra_a]; ra_pend = false; }
			else { ra_cnt--; top->ra_data = uint8_t(rng()); }
		} else if (ra_pend) fail("rhythm ROM request dropped before its ack");
		if (top->mb_req) {
			if (!mb_pend) { mb_pend = true; mb_cnt = unsigned(u(mlat + 1)); mb_a = top->mb_addr; mb_w = top->mb_we; mb_wd = top->mb_wdata; }
			else if (top->mb_addr != mb_a || top->mb_we != mb_w || (mb_w && top->mb_wdata != mb_wd)) fail("ADPCM-B access changed while requested");
			if (mb_cnt == 0) {
				top->mb_ack = 1;
				uint32_t a = mb_a & 0x1fffff;
				if (mb_w) {
					if (g_wlogM.empty()) fail("RTL memory write %06x = %02x, MAME made none", mb_a, mb_wd);
					auto w = g_wlogM.front(); g_wlogM.pop_front();
					if (w.first != a || w.second != mb_wd) fail("memory write %06x = %02x vs MAME %06x = %02x", a, mb_wd, w.first, w.second);
					g_memR[a] = uint8_t(mb_wd);
					cov["b_mem_write"]++;
				} else
					top->mb_rdata = g_memR[a];
				mb_pend = false;
			} else { mb_cnt--; top->mb_rdata = uint8_t(rng()); }
		} else if (mb_pend) fail("ADPCM-B request dropped before its ack");
	}

	// ---------------------------------------------------------------- one clock
	void clock()
	{
		if (!rst) {
			ce = 0;
			if (clks >= next_ce) { ce = 1; next_ce = clks + (jitter ? rmin + u(rmax - rmin + 1) : rper); }
		}
		top->rst = rst; top->ce = ce; top->cs_n = cs_n; top->we_n = we_n; top->rd_n = rd_n; top->a0 = a0; top->a1 = a1;
		top->din = din; top->ic_n = ic_n; top->ioa_in = pa; top->iob_in = pb;
		memories();
		top->clk = 0;
		top->eval();
		int stb_now = (!cs_n && !we_n) ? 1 : 0;
		int rstb_now = (!cs_n && !rd_n) ? 1 : 0;
		if (rst) {
			stb_prev = 0; rstb_prev = 0; ic_prev = 1; cecnt = 0; a0_h = 0; a1_h = 0; d_h = 0; ra0_h = 0; ra1_h = 0;
			snaps.clear();
		} else {
			int64_t tc = 2 * nce + 1;
			ym_ref_set_port_in(0, uint8_t(pa));
			ym_ref_set_port_in(1, uint8_t(pb));
			ym_ref_advance(ref, tc);
			bus_compare(tc);
			int fall = (ic_prev && !ic_n) ? 1 : 0;
			int wr = (stb_prev && !stb_now) ? 1 : 0;
			int rd = (rstb_prev && !rstb_now) ? 1 : 0;
			int tk = (ce && cecnt == 23) ? 1 : 0;
			if (fall) { reset_pending = true; ym_ref_reset(ref); cov["ic_reset"]++; if (U(ra) || U(rb)) cov["ic_reset_timers_running"]++; b_dirty = true; }
			if (dbg_lo <= clks && clks <= dbg_hi) {
				if (fall) printf("DBG %" PRIu64 " /IC\n", clks);
				if (wr) printf("DBG %" PRIu64 " write port %d = %02x\n", clks, (a1_h << 1) | a0_h, d_h);
				if (rd) printf("DBG %" PRIu64 " read port %d\n", clks, (ra1_h << 1) | ra0_h);
				if (tk) printf("DBG %" PRIu64 " tick\n", clks);
				if (U(pop)) printf("DBG %" PRIu64 " pop %07x  a.st %d\n", clks, U(qhead), A(st));
			}
			if (wr) {
				ym_ref_bus_state b;
				ym_ref_get_bus(ref, &b);
				int port = (a1_h << 1) | a0_h;
				if (port == 1 || port == 3) {
					bool ign = ((b.address >> 8) & 1) != (port >> 1);
					if (ign) cov[port == 1 ? "ignored_write_port1_upper" : "ignored_write_port3_lower"]++;
					else if (port == 1) {
						int a = b.address & 0xff;
						cov[a < 0x10 ? "write_ssg" : a < 0x20 ? "write_rhythm" : a == 0x29 ? "write_29" : "write_fm0"]++;
					} else {
						int a = b.address & 0xff;
						cov[a < 0x10 ? "write_adpcmb" : a == 0x10 ? (d_h & 0x80 ? "write_110_reset" : "write_110_flags") : "write_fm1"]++;
						if (a <= 0x10) b_dirty = true;
					}
				} else if (port == 0 && d_h >= 0x2d && d_h <= 0x2f) cov["write_prescale_addr"]++;
				else if (port == 2 && d_h >= 0x2d && d_h <= 0x2f) cov["write_prescale_addr_upper"]++;
				ym_ref_write(ref, port, uint8_t(d_h));
				if ((fall || wr) && tk) cov["event_in_tick_clk"]++;
			}
			if (rd) {
				int port = (ra1_h << 1) | ra0_h;
				if (((a1 << 1) | a0) != port) { printf("BENCH: read port changed in its end clk\n"); exit(3); }
				ym_ref_bus_state b0;
				ym_ref_get_bus(ref, &b0);
				uint8_t v = ym_ref_read(ref, port);
				reads++;
				if (top->dout != v) fail("read port %d (address %03x) %02x vs MAME %02x", port, b0.address, top->dout, v);
				ym_ref_bus_state b1;
				ym_ref_get_bus(ref, &b1);
				if (port == 2) {
					cov["read_status_hi"]++;
					if (!b0.irq_line && b1.irq_line) cov["status_hi_read_raises_irq"]++;
					if (v & 0x08) cov["status_hi_brdy"]++;
					if (v & 0x04) cov["status_hi_eos"]++;
					if (v & 0x20) cov["status_hi_playing"]++;
				}
				if (port == 3) { cov[(b0.address & 0xff) == 0x08 ? "read_adpcmb_08" : "read_adpcmb_other"]++; b_dirty = true; }
				if (port == 1 && b0.address == 0xff) cov["read_id"]++;
				if (tk) cov["read_in_tick_clk"]++;
			}
			if (ce) {
				nce++;
				if (tk) {
					ticks++;
					ym_ref_advance(ref, 2 * nce);
					Snap sn;
					int32_t mx;
					ym_ref_sample(ref, sn.out, &mx);
					if (mx != 32768) fail("stream divisor %d", mx);
					ym_ref_get_state(ref, &sn.s);
					sn.clk = clks;
					sn.rs_before = reset_pending;
					reset_pending = false;
					snaps.push_back(sn);
					b_dirty = true;
				}
				cecnt = (cecnt + 1) % 24;
			}
			if (stb_now) { a0_h = a0; a1_h = a1; d_h = din; }
			if (rstb_now) { ra0_h = a0; ra1_h = a1; }
			stb_prev = stb_now; rstb_prev = rstb_now; ic_prev = ic_n;
		}
		// the RTL pops a tick entry with a CSM expiry from its own clk: that sample's expected state gets the source
		if (!rst && U(pop) && ((U(qhead) >> 22) & 1) && ((U(qhead) >> 21) & 1)) { adj_next = true; cov["csm_in_tick_clk"]++; }
		top->clk = 1;
		top->eval();
		clks++;
		if (top->ovf) {
			printf("BENCH: contract violated at clk %" PRIu64 ": %s\n", clks,
			       top->tb_top__DOT__u__DOT__c_ovf ? "event queue full" : "ADPCM-B memory / event queue");
			exit(3);
		}
		if (top->ioa_wr) rtl_port_calls[0]++;
		if (top->iob_wr) rtl_port_calls[1]++;
		if (top->sample_ce && !rst) on_sample();
		if (!rst && b_dirty && b_quiet()) { b_dirty = false; compare_b(); }
	}

	// ---------------------------------------------------------------- bus side, every clk
	bool b_quiet() { return B(eqn) == 0 && !B(co) && !B(rp) && B(opn) == 0 && !B(mb_req) && !mb_pend; }

	void bus_compare(int64_t tc)
	{
		ym_ref_bus_state b;
		ym_ref_get_bus(ref, &b);
		int port = (a1 << 1) | a0;
		// ports 2 / 3 read ADPCM-B state: compared every clk while the unit is up to date (always at a read's end)
		if (port < 2 || (port == 2 && B(eqn) == 0 && !B(co)) || (port == 3 && b_quiet())) {
			uint8_t exp_d = ym_ref_peek(ref, port);
			if (top->dout != exp_d) fail("dout (port %d, address %03x) %02x vs %02x", port, b.address, top->dout, exp_d);
			if (port == 0) { if (exp_d & 0x80) cov["busy_seen"]++; if (exp_d & 3) cov["status_flag_seen"]++; }
			else if (port == 1 && b.address < 0x10) cov["data_read_ssg"]++;
			if (port == 1 && (b.address == 0x0e || b.address == 0x0f)) cov["data_read_port"]++;
		}
		if ((top->irq_n ? 0 : 1) != b.irq_line || b.irq_line != b.irq_state) fail("irq_n %d vs line %d state %d", top->irq_n, b.irq_line, b.irq_state);
		if (U(r24) != b.r24 || U(r25) != (b.r25 & 3) || U(r26) != b.r26 || U(r27) != b.r27)
			fail("timer regs %02x %02x %02x %02x vs %02x %02x %02x %02x", U(r24), U(r25), U(r26), U(r27), b.r24, b.r25 & 3, b.r26, b.r27);
		if ((U(addr) | (U(addr8) << 8)) != b.address) fail("address %03x vs %03x", U(addr) | (U(addr8) << 8), b.address);
		if (U(irqen) != b.irq_enable) fail("IRQ enable %02x vs %02x", U(irqen), b.irq_enable);
		if (U(fctl) != (b.flag_control & 0x1f)) fail("flag control %02x vs %02x", U(fctl), b.flag_control);
		if (U(imask) != b.irq_mask) fail("IRQ mask %02x vs %02x", U(imask), b.irq_mask);
		static const int PS[3] = { 6, 3, 2 };
		if (U(psc) > 2 || PS[U(psc)] != b.prescale) fail("prescale %d vs %d", U(psc), b.prescale);
		if (U(tclk) != (b.total_clocks & 15)) fail("FM sample count %d vs %d", U(tclk), b.total_clocks & 15);
		if (U(sidx) != b.sampindex % 12) fail("output sample index %d vs %u", U(sidx), b.sampindex);
		int st4 = U(fa) | (U(fb) << 1) | (U(s2) << 2) | (U(s3) << 3);
		if (st4 != (b.status & 0x0f) || (b.status & 0xd0)) fail("status flags %x vs %02x", st4, b.status);
		int64_t bl = (b.busy_end > tc) ? (b.busy_end - tc) : 0;
		if ((bl & 1) || int64_t(U(bcnt)) != bl / 2) fail("busy chip clocks left %d vs %" PRId64, U(bcnt), bl / 2);
		for (int t = 0; t < 2; t++) {
			int run = t ? U(rb) : U(ra);
			if (run != b.timer_running[t] || b.tmr_en[t] != b.timer_running[t]) fail("timer %c running %d vs %d (armed %d)", 'A' + t, run, b.timer_running[t], b.tmr_en[t]);
			if (run && b.timer_running[t]) {
				int64_t left = (b.tmr_exp[t] - tc) / 2;
				int64_t cnt = t ? U(cb) : U(ca);
				if (((b.tmr_exp[t] - tc) & 1) || cnt != left) fail("timer %c chip clocks left %" PRId64 " vs %" PRId64, 'A' + t, cnt, left);
			}
		}
		for (int t = 0; t < 2; t++) {
			if (rtl_port_calls[t] != b.port_calls[t]) fail("port %c write calls %" PRIu64 " vs %" PRIu64, 'A' + t, rtl_port_calls[t], b.port_calls[t]);
			int sr = t ? b.sreg15 : b.sreg14;
			if ((t ? top->iob_out : top->ioa_out) != sr) fail("port %c register %02x vs %02x", 'A' + t, t ? top->iob_out : top->ioa_out, sr);
		}
		if (top->ioa_oe != ((b.sreg7 >> 6) & 1) || top->iob_oe != ((b.sreg7 >> 7) & 1)) fail("port directions %d%d vs reg 7 %02x", top->iob_oe, top->ioa_oe, b.sreg7);
		static ym_ref_bus_state pbs;
		static bool have = false;
		if (have) {
			if (pbs.timer_running[0] && b.timer_running[0] && b.tmr_exp[0] > pbs.tmr_exp[0] && pbs.tmr_exp[0] <= tc) { cov["timer_a_expiry"]++; if ((b.r27 >> 6) == 2) cov["csm_expiry"]++; }
			if (pbs.timer_running[1] && b.timer_running[1] && b.tmr_exp[1] > pbs.tmr_exp[1] && pbs.tmr_exp[1] <= tc) cov["timer_b_expiry"]++;
			if (!pbs.timer_running[1] && b.timer_running[1]) cov["timer_b_load"]++;
			if (!pbs.irq_state && b.irq_state) { cov["irq_rise"]++; if (b.status & b.irq_mask & 0x0c) cov["irq_rise_adpcmb"]++; }
			if (pbs.irq_state && !b.irq_state) cov["irq_fall"]++;
			if (pbs.prescale != b.prescale) cov[b.prescale == 6 ? "prescale_to_6" : b.prescale == 3 ? "prescale_to_3" : "prescale_to_2"]++;
			if (b.port_calls[0] != pbs.port_calls[0]) cov["port_a_write"]++;
			if (b.port_calls[1] != pbs.port_calls[1]) cov["port_b_write"]++;
			if (pbs.irq_mask != b.irq_mask) cov["irq_mask_change"]++;
		}
		pbs = b;
		have = true;
	}

	// ---------------------------------------------------------------- ADPCM-B at the pins, whenever it is up to date
	void compare_b()
	{
		ym_ref_state s;
		ym_ref_get_state(ref, &s);
		bcomp++;
		const uint8_t *r = s.bregs;
		if (B(r0) != r[0] || B(r1) != r[1] || B(rstart) != (r[2] | (r[3] << 8)) || B(rend) != (r[4] | (r[5] << 8)) || B(cpd) != r[8] ||
		    B(rdn) != (r[9] | (r[10] << 8)) || B(rlvl) != r[11] || B(rlim) != (r[12] | (r[13] << 8)))
			fail("ADPCM-B registers %02x %02x %04x %04x %02x %04x %02x %04x vs %02x %02x %04x %04x %02x %04x %02x %04x",
			     B(r0), B(r1), B(rstart), B(rend), B(cpd), B(rdn), B(rlvl), B(rlim),
			     r[0], r[1], r[2] | (r[3] << 8), r[4] | (r[5] << 8), r[8], r[9] | (r[10] << 8), r[11], r[12] | (r[13] << 8));
		uint32_t st = B(s_eos) | (B(s_brdy) << 1) | (B(s_play) << 2) | (B(s_drain) << 3) | (B(s_iplay) << 4) | (B(s_sup) << 5);
		if (st != s.b_status) fail("ADPCM-B status %02x vs %02x", st, s.b_status);
		uint32_t cur = B(latch) ? 0xffffffffu : B(cur);
		if (B(buff) != s.b_buffer || B(nib) != s.b_nibbles || B(pos) != s.b_position || cur != s.b_curaddress)
			fail("ADPCM-B buffer %08x/%d pos %04x addr %08x vs %08x/%u %04x %08x", B(buff), B(nib), B(pos), cur, s.b_buffer, s.b_nibbles, s.b_position, s.b_curaddress);
		if (int16_t(B(acc)) != s.b_accumulator || int16_t(B(outv)) != s.b_output || int16_t(B(prev)) != s.b_prev_output || int(B(stp)) != s.b_adpcm_step)
			fail("ADPCM-B acc %d out %d prev %d step %d vs %d %d %d %d", int16_t(B(acc)), int16_t(B(outv)), int16_t(B(prev)), B(stp),
			     s.b_accumulator, s.b_output, s.b_prev_output, s.b_adpcm_step);
		// coverage
		static uint32_t pst = 0, paddr = 0;
		bool ex = r[0] & 0x80, rec = r[0] & 0x40, ext = r[0] & 0x20, rep = r[0] & 0x10;
		int sh = (r[1] & 3) ? 5 : 2;
		if ((s.b_status & 0x10) && ex) {
			cov[!ext ? "b_play_cpu" : (r[1] & 1) ? "b_play_rom" : (r[1] & 2) ? "b_play_dram8" : "b_play_dram1"]++;
			if (s.b_position && s.b_output != s.b_prev_output) cov["b_interpolate"]++;
		}
		if ((s.b_status & 1) && !(pst & 1)) { cov["b_eos"]++; if (ex && rep) cov["b_eos_repeat"]++; if (!ex) cov["b_eos_memory_access"]++; }
		if ((s.b_status & 8) && !(pst & 8)) cov["b_drain"]++;
		if ((s.b_status & 0x20) && !(pst & 0x20)) cov["b_suppress"]++;
		if (!ex && rec && ext) cov["b_record_mode"]++;
		if (!ex && !rec && ext) cov["b_memory_read_mode"]++;
		if (s.b_curaddress != 0xffffffffu && paddr != 0xffffffffu && s.b_curaddress == 0 && paddr > 4 && (s.b_status & 0x10)) cov["b_limit_wrap"]++;
		if (s.b_accumulator == 32767 || s.b_accumulator == -32768) cov["b_acc_clamp"]++;
		if (s.b_adpcm_step == 24576) cov["b_step_max"]++;
		if (r[0] & 1) cov["b_reset_flag"]++;
		if (sh == 5 && ext) cov["b_unit_32"]++;
		if (sh == 2 && ext) cov["b_unit_4"]++;
		pst = s.b_status;
		paddr = s.b_curaddress;
	}

	// ---------------------------------------------------------------- per sample
	void on_sample()
	{
		if (snaps.empty()) fail("sample_ce without a pending tick");
		Snap sn = snaps.front();
		snaps.pop_front();
		samples++;
		uint64_t d = clks - sn.clk;
		if (d > max_proc) max_proc = d;
		adj_cur = adj_next;
		adj_next = false;
		const ym_ref_state &s = sn.s;
		// outputs
		if (top->ssg != sn.out[0]) fail("SSG output %d vs %d", top->ssg, sn.out[0]);
		if (sx(top->fm_l, 16) != sn.out[1] || sx(top->fm_r, 16) != sn.out[2])
			fail("FM + ADPCM outputs %d %d vs %d %d", sx(top->fm_l, 16), sx(top->fm_r, 16), sn.out[1], sn.out[2]);
		if (sn.out[1] != s.last_fm[0] || sn.out[2] != s.last_fm[1]) fail("bench: MAME output != last_fm");
		// FM engine
		if (U(egcnt) != (s.env_counter & 0xffff)) fail("envelope counter %04x vs %08x", U(egcnt), s.env_counter);
		if (U(pcount) != s.prepare_count) fail("prepare count %d vs %u", U(pcount), s.prepare_count);
		uint32_t act = (U(active) & 7) | ((U(active) >> 1) & 0x38);
		if (act != s.active) fail("active %x vs %x", act, s.active);
		bool modexp = s.modified != 0 || adj_cur;
		if (U(modified) != (modexp ? 1 : 0)) fail("modified %d vs %d", U(modified), modexp);
		if (U(mode27) != (s.regs[0x27] >> 6)) fail("mode bits %d vs %02x", U(mode27), s.regs[0x27]);
		if (U(lb8) != s.regs[0xb8] || U(lb9) != s.regs[0xb9]) fail("frequency latches %02x %02x vs %02x %02x", U(lb8), U(lb9), s.regs[0xb8], s.regs[0xb9]);
		if (U(lcnt) != (s.lfo_counter & 0x7fff) || U(lam) != s.lfo_am) fail("LFO %04x / %02x vs %08x / %02x", U(lcnt), U(lam), s.lfo_counter, s.lfo_am);
		if (U(lfo_en) != ((s.regs[0x22] >> 3) & 1) || U(lfo_rt) != (s.regs[0x22] & 7)) fail("LFO register %d %d vs %02x", U(lfo_en), U(lfo_rt), s.regs[0x22]);
		for (int c = 0; c < 6; c++) {
			int bk = c / 3, cc = c % 3, ix = bk * 4 + cc, ro = bk * 0x100 + cc;
			if (U(b0r)[ix] != (s.regs[0xb0 + ro] & 0x3f)) fail("B0 ch %d %02x vs %02x", c, U(b0r)[ix], s.regs[0xb0 + ro]);
			int b4 = s.regs[0xb4 + ro];
			if (U(b4r)[ix] != (((b4 >> 4) << 3) | (b4 & 7))) fail("B4 ch %d %02x vs %02x", c, U(b4r)[ix], b4);
			unsigned f = ((s.regs[0xa4 + ro] & 0x3f) << 8) | s.regs[0xa0 + ro];
			if (U(fqm)[bk * 8 + cc] != f) fail("frequency ch %d %04x vs %04x", c, U(fqm)[bk * 8 + cc], f);
			if (c < 3) {
				unsigned m = ((s.regs[0xac + c] & 0x3f) << 8) | s.regs[0xa8 + c];
				if (U(fqm)[3 + c] != m) fail("special frequency %d %04x vs %04x", c, U(fqm)[3 + c], m);
			}
		}
		for (int op = 0; op < 24; op++) {
			int bk = op / 12, o = OPOFF[op % 12], slot = bk * 16 + o, ro = bk * 0x100 + o;
			uint32_t ra = U(rega)[slot], rb = U(regb)[slot];
			if ((ra & 0x7f) != (s.regs[0x30 + ro] & 0x7f) || ((ra >> 8) & 0x7f) != (s.regs[0x40 + ro] & 0x7f) ||
			    ((ra >> 16) & 0xdf) != (s.regs[0x50 + ro] & 0xdf) || ((ra >> 24) & 0x9f) != (s.regs[0x60 + ro] & 0x9f) ||
			    (rb & 0x1f) != (s.regs[0x70 + ro] & 0x1f) || ((rb >> 8) & 0xff) != s.regs[0x80 + ro] || ((rb >> 16) & 0xf) != (s.regs[0x90 + ro] & 0xf))
				fail("operator %d registers", op);
			uint64_t q = U(opmem)[slot];
			uint32_t ph = uint32_t(q >> 14) & 0xfffff;
			int att = int(q >> 4) & 0x3ff, est = int(q >> 2) & 3, key = int(q >> 1) & 1, inv = int(q & 1);
			if (ph != (s.phase[op] & 0xfffff)) fail("op %d phase %05x vs %08x", op, ph, s.phase[op]);
			if (att != s.att[op]) fail("op %d attenuation %03x vs %03x", op, att, s.att[op]);
			if (est + 1 != s.egst[op]) fail("op %d envelope state %d vs %d", op, est + 1, s.egst[op]);
			if (key != s.key[op]) fail("op %d key %d vs %d", op, key, s.key[op]);
			if (inv != (s.inv[op] & 1)) fail("op %d SSG-EG inverted %d vs %d", op, inv, s.inv[op]);
			int kon = (U(kon) >> slot) & 1;
			int csm = (U(csm_pend) && slot < 16 && (o & 3) == 2) ? 1 : 0;
			int lexp = s.live[op] | ((adj_cur && slot < 16 && (o & 3) == 2) ? 4 : 0);
			if ((kon | (csm << 2)) != lexp) fail("op %d key-on sources %d vs %d", op, kon | (csm << 2), lexp);
		}
		if (U(kon) & 0x88888888u) fail("key-on source at a non-operator slot %08x", U(kon));
		if (sn.rs_before) for (int c = 0; c < 6; c++) last_fb1[c] = fb0x[c] = 0;
		bool fmt = int(s.total_clocks) != last_tc;
		last_tc = s.total_clocks;
		for (int c = 0; c < 6; c++) {
			int ix = (c / 3) * 4 + c % 3;
			if (fmt) { fb0x[c] = last_fb1[c]; last_fb1[c] = sx(U(chmem)[ix] >> 14, 14); }
			uint32_t e = U(chmem)[ix];
			int f1 = sx(e >> 14, 14), fin = sx(e, 14);
			if (f1 != s.fb1[c] || fin != s.fbin[c] || fb0x[c] != s.fb0[c])
				fail("ch %d feedback %d %d %d vs %d %d %d", c, fb0x[c], f1, fin, s.fb0[c], s.fb1[c], s.fbin[c]);
		}
		// SSG
		for (int r = 0; r < 16; r++) {
			int v = ((U(svld) >> r) & 1) ? U(smem)[r] : 0;
			if (v != s.sregs[r]) fail("SSG register %d %02x vs %02x", r, v, s.sregs[r]);
		}
		for (int c = 0; c < 3; c++) {
			if (U(tcnt)[c] != s.tone_count[c] || ((U(tst) >> c) & 1) != (s.tone_state[c] & 1)) fail("SSG tone %d %d/%d vs %u/%u", c, U(tcnt)[c], (U(tst) >> c) & 1, s.tone_count[c], s.tone_state[c]);
			if (U(lastv)[c] != s.rs_last[c]) fail("resampler held value %d: %d vs %d", c, U(lastv)[c], s.rs_last[c]);
		}
		if (U(ecnt) != s.env_count || U(est) != (s.env_state & 63)) fail("SSG envelope %d/%d vs %u/%u", U(ecnt), U(est), s.env_count, s.env_state);
		if (U(ncnt) != s.noise_count || U(nst) != s.noise_state) fail("SSG noise %d/%05x vs %u/%05x", U(ncnt), U(nst), s.noise_count, s.noise_state);
		// rhythm
		if (A(tl) != (s.aregs[1] & 0x3f)) fail("rhythm total level %02x vs %02x", A(tl), s.aregs[1]);
		for (int c = 0; c < 6; c++) {
			int pr = s.aregs[8 + c];
			if (A(pl)[c] != (((pr >> 6) << 5) | (pr & 0x1f))) fail("rhythm %d pan / level %02x vs %02x", c, A(pl)[c], pr);
			uint64_t q = A(cst)[c];
			int nib = int(q >> 36) & 1, lo = int(q >> 32) & 15, cur = int(q >> 18) & 0x3fff, acc = int(q >> 6) & 0xfff, idx = int(q & 63);
			if (int((A(play) >> c) & 1) != int(s.a_playing[c])) fail("rhythm %d playing %d vs %u", c, int((A(play) >> c) & 1), s.a_playing[c]);
			if (nib != int(s.a_curnibble[c]) || lo != int(s.a_curbyte[c] & 15) || cur != int(s.a_curaddress[c]) || acc != s.a_accumulator[c] || idx != s.a_step_index[c])
				fail("rhythm %d state %d %x %04x %03x %d vs %u %x %04x %03x %d", c, nib, lo, cur, acc, idx, s.a_curnibble[c], s.a_curbyte[c] & 15,
				     s.a_curaddress[c], s.a_accumulator[c], s.a_step_index[c]);
		}
		cov_sample(s, sn.out);
	}

	void cov_sample(const ym_ref_state &s, const int32_t *out)
	{
		static ym_ref_state pv;
		static bool have = false;
		char b[64];
		if (have) {
			bool fmtick = s.total_clocks != pv.total_clocks;
			if (fmtick) {
				snprintf(b, sizeof b, "fm_tick_prescale_%d", s.clock_prescale); cov[b]++;
				for (int c = 0; c < 6; c++) if ((s.active >> c) & 1) {
					int ro = (c / 3) * 0x100 + c % 3;
					snprintf(b, sizeof b, "alg_%d_active", s.regs[0xb0 + ro] & 7); cov[b]++;
					if ((s.regs[0xb0 + ro] >> 3) & 7) cov["feedback_active"]++;
					if (c >= 3) cov[(s.irq_enable & 0x80) ? "upper_channel_output" : "upper_channel_3ch_mode"]++;
					int pan = s.regs[0xb4 + ro] >> 6;
					cov[pan == 3 ? "pan_lr" : pan == 2 ? "pan_l" : pan == 1 ? "pan_r" : "pan_off"]++;
					if (s.regs[0x22] & 8) {
						if (s.regs[0xb4 + ro] & 7) { snprintf(b, sizeof b, "lfo_pms_%d", s.regs[0xb4 + ro] & 7); cov[b]++; }
						if ((s.regs[0xb4 + ro] >> 4) & 3) { snprintf(b, sizeof b, "lfo_ams_%d", (s.regs[0xb4 + ro] >> 4) & 3); cov[b]++; }
					} else if ((s.regs[0xb4 + ro] >> 4) & 3) cov["am_with_lfo_off"]++;
				}
				if (s.regs[0x22] & 8) { snprintf(b, sizeof b, "lfo_rate_%d", s.regs[0x22] & 7); cov[b]++; }
				if ((s.regs[0x27] >> 6) && (s.active & 4)) cov["ch3_special_mode_active"]++;
				for (int op = 0; op < 24; op++) {
					int ro = (op / 12) * 0x100 + OPOFF[op % 12];
					if ((s.regs[0x90 + ro] & 8) && s.inv[op] != pv.inv[op]) cov["ssgeg_invert_change"]++;
					if (pv.key[op] != s.key[op]) cov[s.key[op] ? "key_on" : "key_off"]++;
					if (pv.egst[op] != s.egst[op]) { snprintf(b, sizeof b, "eg_%d_to_%d", pv.egst[op], s.egst[op]); cov[b]++; }
					if ((s.regs[0x60 + ro] & 0x80) && (s.active >> ((op % 12) % 3 + 3 * (op / 12)) & 1)) cov["am_enabled_operator"]++;
				}
				if (s.prepare_count == 0 && pv.prepare_count == 4096) cov["periodic_prepare"]++;
				if (out[1] == 32767 || out[1] == -32768 || out[2] == 32767 || out[2] == -32768) cov["output_clamp"]++;
				// rhythm
				for (int c = 0; c < 6; c++) {
					if (s.a_playing[c] && !pv.a_playing[c]) { snprintf(b, sizeof b, "rhythm_%d_keyon", c); cov[b]++; }
					static const uint32_t END1[6] = { 0x1c0, 0x440, 0x1b80, 0x1d00, 0x1f80, 0x2000 };
					if (!s.a_playing[c] && pv.a_playing[c] && s.a_curaddress[c] == END1[c]) {
						snprintf(b, sizeof b, "rhythm_%d_end", c); cov[b]++;
					}
					if (s.a_playing[c] && s.a_curaddress[c] != pv.a_curaddress[c] && (s.env_counter & 4) && c >= 4) cov["rhythm_45_odd_cycle"]++;
					if (s.a_playing[c] && s.a_accumulator[c] != pv.a_accumulator[c]) {
						int vol = ((s.aregs[8 + c] & 0x1f) ^ 0x1f) + ((s.aregs[1] & 0x3f) ^ 0x3f);
						cov[vol >= 63 ? "rhythm_silent_volume" : "rhythm_audible"]++;
						if (s.a_step_index[c] == 48) cov["rhythm_index_max"]++;
					}
				}
			}
			for (int op = 0; op < 24; op++) if (s.live[op] & 4) { cov["csm_source_pending"]++; break; }
			snprintf(b, sizeof b, "resample_p%d_step%d", s.clock_prescale, (s.sampindex - 1) & (s.clock_prescale == 6 ? 3 : 1)); cov[b]++;
			if (s.env_state != pv.env_state) { snprintf(b, sizeof b, "ssg_env_step_shape%d", s.sregs[13] & 15); cov[b]++; }
			if (s.noise_state != pv.noise_state) cov[(s.sregs[6] & 31) == 0 ? "ssg_noise_step_period0" : "ssg_noise_step"]++;
			if (out[0]) cov["ssg_output"]++;
			if (s.b_output != 0 && (s.bregs[1] & 0xc0) && s.bregs[11]) cov["adpcmb_audible"]++;
		}
		pv = s;
		have = true;
	}

	// ---------------------------------------------------------------- bus driver
	void drive_one()
	{
		if (wq.empty()) { cs_n = 1; we_n = 1; rd_n = 1; clock(); return; }
		W w = wq.front();
		wq.pop_front();
		if (w.kind == 2) {
			for (int i = 0; i < w.d; i++) {
				if (p(0.02)) { a0 = int(u(2)); a1 = int(u(2)); }
				if (p(0.01)) pa = int(u(256));
				if (p(0.01)) pb = int(u(256));
				clock();
			}
			return;
		}
		if (w.kind == 3) { power_on(); return; }
		if (w.kind == 5) { for (int i = 0; i < w.d && !B(rp); i++) clock(); if (B(rp)) cov["b_write_during_fetch"]++; return; }
		if (w.kind == 1) { ic_n = 0; int n = 1 + int(u(4)); for (int i = 0; i < n; i++) clock(); ic_n = 1; clock(); return; }
		int len = 1 + int(u(3));
		if (w.kind == 4) {                       // read: A1 / A0 held through its end clk
			a1 = w.port >> 1; a0 = w.port & 1;
			for (int i = 0; i < len; i++) { cs_n = 0; rd_n = 0; we_n = 1; clock(); }
			if (p(0.5)) { cs_n = 1; rd_n = 1; } else { cs_n = 0; rd_n = 1; }
			clock();
		} else {
			for (int i = 0; i < len; i++) {
				cs_n = 0; we_n = 0; rd_n = 1;
				bool last = (i == len - 1);
				a1 = last ? (w.port >> 1) : int(u(2));
				a0 = last ? (w.port & 1) : int(u(2));
				din = last ? w.d : int(u(256));
				clock();
			}
			int k = int(u(3));
			cs_n = (k == 1) ? 0 : 1; we_n = (k == 1) ? 1 : 0;
			if (k == 2) { cs_n = 1; we_n = 1; }
			clock();
		}
		cs_n = 1; we_n = 1; rd_n = 1;
		int g = gapmin + int(u(gapmin));
		// contract: an ADPCM-B data access may start two memory accesses (record end in repeat mode: a write, then a
		// read); both finish before the next CPU access to the chip
		if (!ctl_lat && w.port == 3 && g < int(2 * mlat + 8)) g = int(2 * mlat + 8);
		for (int i = 0; i < g; i++) clock();
	}
	void wrp(int port, int d) { wq.push_back({ 0, port, d & 0xff }); }
	void wr(int a, int d) { if (a & 0x100) { wrp(2, a); wrp(3, d); } else { wrp(0, a); wrp(1, d); } }
	void rdp(int port) { wq.push_back({ 4, port, 0 }); }
	void idle(int n) { wq.push_back({ 2, 0, n }); }

	// ---------------------------------------------------------------- stimulus
	int cbase(int c) { return (c / 3) * 0x100 + c % 3; }
	void voice(int c, bool lfo = false)
	{
		static const int bases[4] = { 0, 8, 4, 12 };
		int cb = cbase(c);
		wr(0xb0 + cb, int(u(64)));
		wr(0xb4 + cb, (p(0.8) ? 0xc0 : int(u(4)) << 6) | (lfo || p(0.3) ? int(u(4)) << 4 : 0) | (lfo || p(0.3) ? int(u(8)) : 0));
		for (int k = 0; k < 4; k++) {
			int o = cb + bases[k];
			wr(0x30 + o, int(u(128)));
			wr(0x40 + o, p(0.5) ? int(u(32)) : int(u(128)));
			wr(0x50 + o, int(u(256)) | (p(0.3) ? 0x1f : 0));
			wr(0x60 + o, int(u(32)) | ((lfo ? p(0.6) : p(0.2)) ? 0x80 : 0));
			wr(0x70 + o, int(u(32)));
			wr(0x80 + o, int(u(256)));
			wr(0x90 + o, p(0.2) ? 8 | int(u(8)) : int(u(16)) & (p(0.8) ? 7 : 15));
		}
		freq(c);
	}
	void freq(int c)
	{
		int cb = cbase(c);
		if (p(0.9)) wr(0xa4 + cb, int(u(64)));
		wr(0xa0 + cb, int(u(256)));
	}
	void special()
	{
		wr(0x27, (p(0.5) ? 0x40 : 0x80) | (int(u(256)) & 0x3f & ~3) | (p(0.5) ? 1 : 0));
		for (int n = 0; n < 3; n++) { if (p(0.9)) wr(0xac + n, int(u(64))); wr(0xa8 + n, int(u(256))); }
		if (p(0.2)) { wr(0x1ac + int(u(3)), int(u(64))); wr(0x1a8 + int(u(3)), int(u(256))); }   // upper bank: latch only
	}
	void timers()
	{
		wr(0x24, p(0.5) ? 0xff : int(u(256)));
		wr(0x25, int(u(4)));
		wr(0x26, p(0.5) ? 0xf8 + int(u(8)) : int(u(256)));
		wr(0x27, int(u(256)) & (p(0.5) ? 0x3f : 0xff));
	}
	void irqregs()
	{
		if (p(0.5)) wr(0x29, (p(0.7) ? 0x80 : 0) | int(u(32)));
		if (p(0.5)) wr(0x110, p(0.2) ? 0x80 : int(u(32)) | (p(0.1) ? 0x60 : 0));
		if (p(0.7)) rdp(2);
		if (p(0.3)) rdp(0);
		if (p(0.1)) { wrp(0, 0xff); rdp(1); }                    // ID register
	}
	void ssg()
	{
		int r = int(u(16));
		int v = int(u(256));
		if (r <= 5 && p(0.5)) v = (r & 1) ? int(u(2)) : int(u(32));
		if (r == 6 && p(0.3)) v = int(u(2));
		if ((r == 11 || r == 12) && p(0.6)) v = (r == 12) ? 0 : int(u(8));
		if (r >= 8 && r <= 10 && p(0.4)) v = 16 | int(u(16));
		wr(r, v);
		if (p(0.1)) { wrp(0, r); rdp(1); }
	}
	void presc() { int a = 0x2d + int(u(3)); wrp(p(0.85) ? 0 : 2, a); if (p(0.3)) wrp(0, 0x2d + int(u(3))); }
	void keyon(int c) { wr(0x28, (int(u(16)) << 4) | (c % 3) | ((c / 3) << 2) | (p(0.03) ? 3 : 0)); }
	void lfo() { wr(0x22, (p(0.85) ? 8 : 0) | int(u(8))); }
	void upper_inert() { wr(0x111 + int(u(0x1f)), int(u(256))); cov["write_upper_inert"]++; }   // 111-12F: no function
	void loud()
	{
		static const int bases[4] = { 0, 8, 4, 12 };
		for (int c = 0; c < 6; c++) {
			int cb = cbase(c);
			wr(0xb0 + cb, 7 | (int(u(8)) << 3));
			wr(0xb4 + cb, 0xc0);
			for (int k = 0; k < 4; k++) {
				int o = cb + bases[k];
				wr(0x30 + o, 1 + int(u(4))); wr(0x40 + o, 0); wr(0x50 + o, 0x1f); wr(0x60 + o, 0); wr(0x70 + o, 0); wr(0x80 + o, 0x0f); wr(0x90 + o, 0);
			}
			wr(0xa4 + cb, 0x22); wr(0xa0 + cb, int(u(256)));
			keyon(c);
			wr(0x28, 0xf0 | (c % 3) | ((c / 3) << 2));
		}
		wr(0x29, 0x80);
	}
	void rhythm()
	{
		int k = int(u(10));
		if (hold > 0) { hold--; k = 6 + int(u(3)); }               // let the drums play to their ends
		if (k < 4) wr(0x10, int(u(64)));                             // key on
		else if (k < 6) wr(0x10, 0x80 | int(u(64)));                // dump
		else if (k < 7) wr(0x11, p(0.7) ? 0x30 + int(u(16)) : int(u(256)));
		else if (k < 9) wr(0x18 + int(u(6)), p(0.8) ? (int(u(4)) << 6) | 0x10 | int(u(16)) : int(u(256)));
		else wr(0x10 + int(u(16)), int(u(256)));                    // any register 10-1F
	}
	void adpcmb_setup(bool exec, bool ext, bool rec)
	{
		int rr = int(u(4));
		int r1 = (p(0.8) ? 0xc0 : int(u(4)) << 6) | (rr == 0 ? 1 : rr == 1 ? 2 : rr == 2 ? 0 : 3) | (p(0.1) ? int(u(4)) << 2 : 0);
		int st = int(u(0x400)), len = 1 + int(u(p(0.7) ? 6 : 40));
		wr(0x101, r1);
		wr(0x102, st); wr(0x103, st >> 8);
		wr(0x104, st + len); wr(0x105, (st + len) >> 8);
		if (p(0.3)) { int lim = st + int(u(len + 2)); wr(0x10c, lim); wr(0x10d, lim >> 8); }
		else { wr(0x10c, 0xff); wr(0x10d, 0xff); }
		int dn = p(0.5) ? 0x8000 + int(u(0x8000)) : int(u(0x10000));
		wr(0x109, dn); wr(0x10a, dn >> 8);
		wr(0x10b, p(0.8) ? 0x80 + int(u(128)) : int(u(256)));
		if (p(0.1)) wr(0x100 + 6 + int(u(2)), int(u(256)));          // prescale registers (no function here)
		wr(0x100, (exec ? 0x80 : 0) | (rec ? 0x40 : 0) | (ext ? 0x20 : 0) | (p(0.4) ? 0x10 : 0) | (p(0.1) ? 0x08 : 0));
	}
	void adpcmb_drain_latch()                                       // read mode to its end, then a reset flag
	{                                                                // (drain kept), external off, register 08
		int st = int(u(0x400));                                      // writes: read_ram's repeat path latches
		wr(0x101, 0xc0); wr(0x102, st); wr(0x103, st >> 8); wr(0x104, st); wr(0x105, st >> 8);
		wr(0x100, 0x30);
		wrp(2, 0x08);
		for (int i = 0, n = 3 + int(u(6)); i < n; i++) rdp(3);
		wr(0x100, 0x11);
		wrp(2, 0x08);
		for (int i = 0, n = 1 + int(u(4)); i < n; i++) wrp(3, int(u(256)));
	}
	void adpcmb()
	{
		int k = int(u(14));
		if (k < 4) {
			adpcmb_setup(true, true, false);
			if (p(0.4)) { for (int i = 0; i < 3; i++) { idle(int(u(3000))); wr(0x108, int(u(256))); rdp(2); } }   // CPU byte while external
			else if (p(0.5)) {                                       // restart while a tick's fetch is out
				for (int i = 0; i < 4; i++) { wrp(2, 0x00); wq.push_back({ 5, 0, 20000 }); wrp(3, 0xa0 | (p(0.5) ? 0x10 : 0)); }
			}
			idle(int(u(30000)));
		}
		else if (k < 6) {                                            // CPU-fed playback: poll BRDY, feed bytes
			adpcmb_setup(true, false, false);
			int n = 4 + int(u(20));
			for (int i = 0; i < n; i++) { if (p(0.7)) rdp(2); wr(0x108, int(u(256))); idle(int(u(3000))); }
		} else if (k < 8) {                                          // record: write bytes through register 08
			adpcmb_setup(false, true, true);
			int n = 4 + int(u(40));
			wrp(2, 0x08);
			for (int i = 0; i < n; i++) { wrp(3, int(u(256))); if (p(0.3)) rdp(2); }
		} else if (k < 10) {                                         // memory read through register 08
			adpcmb_setup(false, true, false);
			int n = 2 + int(u(40));
			wrp(2, 0x08);
			for (int i = 0; i < n; i++) { rdp(3); if (p(0.2)) rdp(2); if (p(0.05)) wrp(3, int(u(256))); }
		} else if (k < 11) { if (p(0.5)) wr(0x100, 0x01 | (p(0.5) ? 0x80 : 0)); else adpcmb_drain_latch(); }   // reset flag
		else if (k < 12) {
			if (p(0.5)) wr(0x100 + int(u(16)), int(u(256)));          // any register
			else {                                               // external memory off: register 08 reads do nothing;
				if (p(0.5)) wr(0x100, 0x11 | (p(0.5) ? 0x20 : 0)); // a reset flag keeps the drain state
				else wr(0x100, int(u(2)) << 4);
				wrp(2, 0x08);
				for (int i = 0; i < 3; i++) { rdp(3); if (p(0.5)) wrp(3, int(u(256))); }
			}
		}
		else if (k < 13) { if (p(0.5)) irqregs(); else upper_inert(); }
		else { wrp(2, int(u(16))); rdp(3); }
	}

	void gen(const std::string &mode)
	{
		int k = int(u(100));
		if (mode == "chaos") {
			if (k < 3) { wq.push_back({ 1, 0, 0 }); return; }
			if (k < 10) { presc(); return; }
			if (k < 45) { wrp(int(u(4)), int(u(256))); if (p(0.3)) rdp(int(u(4))); idle(int(u(400))); return; }
			if (k < 50) { upper_inert(); return; }
			if (k < 60) { ssg(); return; }
			if (k < 70) { rhythm(); return; }
			if (k < 80) { adpcmb(); return; }
			keyon(int(u(6)));
			idle(int(u(2000)));
			return;
		}
		if (mode == "timers") {
			if (k < 35) timers();
			else if (k < 50) irqregs();
			else if (k < 60) special();
			else if (k < 70) voice(int(u(6)));
			else if (k < 78) presc();
			else if (k < 81) wq.push_back({ 1, 0, 0 });
			else keyon(int(u(6)));
			idle(int(u(3000)));
			return;
		}
		if (mode == "ssg") {
			if (k < 70) ssg();
			else if (k < 78) presc();
			else if (k < 80) wq.push_back({ 1, 0, 0 });
			else if (k < 90) { rdp(int(u(4))); }
			else { voice(int(u(6))); keyon(int(u(6))); }
			idle(int(u(1500)));
			return;
		}
		if (mode == "rhythm") {
			if (hold == 0 && k < 2) { wrp(0, 0x2f); wr(0x10, 0x3f); hold = p(0.25) ? 6000 : 1200; cov["rhythm_hold"]++; return; }
			if (hold > 0) { rhythm(); idle(int(u(4000))); return; }   // drums run to their ends (no prescale change)
			if (k < 60) rhythm();
			else if (k < 65) presc();
			else if (k < 67) wq.push_back({ 1, 0, 0 });
			else if (k < 75) { voice(int(u(6))); keyon(int(u(6))); }
			else if (k < 80) wr(0x29, (p(0.5) ? 0x80 : 0) | int(u(32)));
			idle(int(u(4000)));
			return;
		}
		if (mode == "adpcmb") {
			if (k < 75) adpcmb();
			else if (k < 80) presc();
			else if (k < 82) wq.push_back({ 1, 0, 0 });
			else if (k < 90) { voice(int(u(6))); keyon(int(u(6))); }
			else rhythm();
			idle(int(u(3000)));
			return;
		}
		if (mode == "lfo") {
			if (k < 20) lfo();
			else if (k < 55) { voice(int(u(6)), true); keyon(int(u(6))); }
			else if (k < 70) freq(int(u(6)));
			else if (k < 75) presc();
			else if (k < 85) keyon(int(u(6)));
			else if (k < 87) wq.push_back({ 1, 0, 0 });
			else if (k < 90) wr(0x29, 0x80 | int(u(32)));
			idle(int(u(5000)));
			return;
		}
		if (mode == "quiet") {
			if (k < 30) { loud(); idle(20000); return; }
			if (k < 50) { voice(int(u(6))); keyon(int(u(6))); }
			if (k < 55) presc();
			if (k < 85) { for (int i = 0; i < 30; i++) { ssg(); idle(40000); } return; }
			idle(400000);
			return;
		}
		if (mode == "edge") {
			gapmin = 4 + int(u(8));
			if (k < 20) presc(); else if (k < 40) ssg(); else if (k < 50) keyon(int(u(6))); else if (k < 60) timers();
			else if (k < 70) rhythm(); else if (k < 80) { irqregs(); rdp(int(u(4))); } else if (k < 88) adpcmb();
			else wq.push_back({ 1, 0, 0 });
			idle(int(u(40)));
			return;
		}
		// music
		if (k < 2) loud();
		else if (k < 12) voice(int(u(6)));
		else if (k < 30) keyon(int(u(6)));
		else if (k < 38) freq(int(u(6)));
		else if (k < 41) special();
		else if (k < 44) timers();
		else if (k < 47) presc();
		else if (k < 55) ssg();
		else if (k < 63) rhythm();
		else if (k < 70) adpcmb();
		else if (k < 73) lfo();
		else if (k < 76) irqregs();
		else if (k < 77) wr(0x29, 0x80 | int(u(32)));
		else if (k < 78) upper_inert();
		else if (k < 79) wq.push_back({ 1, 0, 0 });
		else if (k < 80 && p(0.2)) wq.push_back({ 3, 0, 0 });
		else idle(int(u(6000)));
	}
};

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 4) { printf("usage: Vtb_top <music|chaos|timers|ssg|rhythm|adpcmb|lfo|edge|quiet> <ticks> <seed> [r<min>-<max>] [j] [m<max>] [a<max>]\n"); return 2; }
	std::string mode = argv[1];
	uint64_t nt = strtoull(argv[2], nullptr, 0);
	g_memM.assign(1 << 21, 0);
	g_memR.assign(1 << 21, 0);
	ym_ref_set_mem([](uint32_t a) { return g_memM[a & 0x1fffff]; },
	               [](uint32_t a, uint8_t d) { g_memM[a & 0x1fffff] = d; g_wlogM.push_back({ a & 0x1fffff, d }); });
	Bench b(0x9E3779B97F4A7C15ULL * (strtoull(argv[3], nullptr, 0) + 1));
	for (int i = 4; i < argc; i++) {
		if (argv[i][0] == 'r') sscanf(argv[i] + 1, "%u-%u", &b.rmin, &b.rmax);
		if (argv[i][0] == 'j') b.jitter = true;
		if (argv[i][0] == 'm') b.mlat = unsigned(atoi(argv[i] + 1));
		if (argv[i][0] == 'a') b.alat = unsigned(atoi(argv[i] + 1));
		if (!strcmp(argv[i], "cR")) b.ctl_rom = true;
		if (!strcmp(argv[i], "cM")) b.ctl_mem = true;
		if (!strcmp(argv[i], "cL")) b.ctl_lat = true;
	}
	b.rper = b.rmin + unsigned(b.u(b.rmax - b.rmin + 1));
	if (getenv("YM_DBG")) sscanf(getenv("YM_DBG"), "%" SCNu64 "-%" SCNu64, &b.dbg_lo, &b.dbg_hi);
	b.power_on();
	while (b.ticks < nt) {
		if (b.wq.empty()) b.gen(mode);
		b.drive_one();
	}
	// drain
	b.cs_n = 1; b.we_n = 1; b.rd_n = 1;
	for (int i = 0; i < 8000 && !b.snaps.empty(); i++) b.clock();
	if (!g_wlogM.empty()) b.fail("MAME made %zu memory writes the RTL did not", g_wlogM.size());
	printf("PASS %s: ticks %" PRIu64 ", samples %" PRIu64 ", clocks %" PRIu64 ", reads %" PRIu64 ", adpcmb compares %" PRIu64
	       ", max processing %" PRIu64 " clk, clk/ce %u-%u%s, mem %u / %u, mismatches 0\n",
	       mode.c_str(), b.ticks, b.samples, b.clks, b.reads, b.bcomp, b.max_proc, b.rmin, b.rmax, b.jitter ? " jitter" : "", b.mlat, b.alat);
	printf("COV");
	for (auto &kv : b.cov) printf(" %s=%" PRIu64, kv.first.c_str(), kv.second);
	printf("\n");
	return 0;
}
