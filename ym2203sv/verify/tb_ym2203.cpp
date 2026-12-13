// tb_ym2203.cpp -- lockstep bench: ym2203sv (Verilator model of tb_top) against MAME's own ym2203_device
// (verify/ref_api.*: MAME's ymopn.cpp + ymfm compiled unmodified). Time conventions as ym2151sv's bench (ours).
//
//   Vtb_top <mode> <ticks> <seed> [r<min>-<max>] [j]     mode: music | chaos | timers | ssg | edge
//
// Time: the reference runs on the shim's exact clock (half chip clocks): chip clock (ce) k at time 2k, every bus event
// of a clk at 2 * (ce pulses before that clk) + 1, so events come before the ce of their own clk, and a MAME timer due
// at the same odd time fires before them (the RTL shows an expiry from the clk after its ce). Every clk the bench
// moves the reference to the clk's time and compares the bus side (dout for the current A0 and address latch, /IRQ,
// busy time left, both timers with their remaining chip clocks, status flags, timer / mode registers, address latch,
// prescaler, FM sample count, output sample index, port write callbacks), then applies the clk's events (/IC falling
// edge, write) to the reference, then the output tick (every 12th ce): MAME generates the sample and the bench keeps
// its outputs and whole state; at the RTL's sample_ce it compares the four outputs and the whole state: FM registers
// as the RTL keeps them, key-on sources, envelope counter, prepare counter, modified flag, active mask, every operator
// (phase, attenuation, state, SSG-EG inversion, key), every channel (feedback pipe), the SSG registers and its
// counters / states, the resampler's held values. Exit 0 = no mismatch.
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
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_api.h"

#define U(n) (top->tb_top__DOT__u__DOT__c__DOT__##n)

struct Snap { int32_t out[4]; ym_ref_state s; uint64_t clk; bool rs_before; };

static const int OPOFF[12] = { 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14 };

class Bench
{
public:
	Vtb_top *top;
	ym_ref *ref = nullptr;
	std::mt19937_64 rng;
	uint32_t clock_hz = 4000000;
	std::map<std::string, uint64_t> cov;
	// pins
	int cs_n = 1, we_n = 1, a0 = 0, din = 0, ic_n = 1, ce = 0, rst = 0, pa = 0xff, pb = 0xff;
	// mirror of the RTL's capture registers
	int stb_prev = 0, ic_prev = 1, cecnt = 0, a0_h = 0, d_h = 0;
	int64_t nce = 0;
	uint64_t clks = 0, ticks = 0, samples = 0, max_proc = 0, rtl_port_calls[2] = { 0, 0 };
	std::deque<Snap> snaps;
	int last_fb1[3] = { 0, 0, 0 }, fb0x[3] = { 0, 0, 0 };   // RTL feedback[1] at the last FM sample; expected feedback[0]
	int last_tc = -1;
	bool adj_next = false, adj_cur = false, reset_pending = false;
	// ce generator
	unsigned rmin = 8, rmax = 24, rper = 12;
	bool jitter = false;
	uint64_t next_ce = 0;
	// bus driver
	struct W { int kind, a0, d; };              // kind 0 write, 1 /IC pulse, 2 idle (d clks), 3 power-on
	std::deque<W> wq;
	int gapmin = 24;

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
		static const uint32_t clocks[4] = { 4000000, 3000000, 3579545, 1500000 };
		clock_hz = clocks[u(4)];
		rst = 1; cs_n = 1; we_n = 1; ic_n = 1; ce = 0;
		for (int k = 0; k < 3 + int(u(3)); k++) clock();
		rst = 0;
		if (ref) ym_ref_destroy(ref);
		ref = ym_ref_create(clock_hz);
		snaps.clear();
		for (int c = 0; c < 3; c++) last_fb1[c] = fb0x[c] = 0;
		last_tc = -1;
		nce = 0;
		adj_next = adj_cur = false;
		rtl_port_calls[0] = rtl_port_calls[1] = 0;
		cov["power_on"]++;
		next_ce = clks + 1;
	}

	// ---------------------------------------------------------------- one clock
	void clock()
	{
		if (!rst) {
			ce = 0;
			if (clks >= next_ce) { ce = 1; next_ce = clks + (jitter ? rmin + u(rmax - rmin + 1) : rper); }
		}
		top->rst = rst; top->ce = ce; top->cs_n = cs_n; top->we_n = we_n; top->rd_n = 1; top->a0 = a0; top->din = din;
		top->ic_n = ic_n; top->ioa_in = pa; top->iob_in = pb;
		top->clk = 0;
		top->eval();
		int stb_now = (!cs_n && !we_n) ? 1 : 0;
		if (rst) {
			stb_prev = 0; ic_prev = 1; cecnt = 0; a0_h = 0; d_h = 0;
			snaps.clear();
		} else {
			int64_t tc = 2 * nce + 1;
			ym_ref_set_port_in(0, uint8_t(pa));
			ym_ref_set_port_in(1, uint8_t(pb));
			ym_ref_advance(ref, tc);
			bus_compare(tc);
			int fall = (ic_prev && !ic_n) ? 1 : 0;
			int wr = (stb_prev && !stb_now) ? 1 : 0;
			int tk = (ce && cecnt == 11) ? 1 : 0;
			if (fall) { reset_pending = true; ym_ref_reset(ref); cov["ic_reset"]++; if (U(ra) || U(rb)) cov["ic_reset_timers_running"]++; }
			if (wr) {
				ym_ref_bus_state b;
				ym_ref_get_bus(ref, &b);
				if (a0_h) cov[b.address < 0x10 ? "write_ssg" : "write_fm"]++;
				else if (d_h >= 0x2d && d_h <= 0x2f) cov["write_prescale_addr"]++;
				ym_ref_write(ref, a0_h, uint8_t(d_h));
				if ((fall || wr) && tk) cov["event_in_tick_clk"]++;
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
				}
				cecnt = (cecnt + 1) % 12;
			}
			if (stb_now) { a0_h = a0; d_h = din; }
			stb_prev = stb_now; ic_prev = ic_n;
		}
		// the RTL pops a tick entry with a CSM expiry from its own clk: that sample's expected state gets the source
		if (!rst && U(pop) && ((U(qhead) >> 22) & 1) && ((U(qhead) >> 21) & 1)) { adj_next = true; cov["csm_in_tick_clk"]++; }
		top->clk = 1;
		top->eval();
		clks++;
		if (top->ovf) { printf("BENCH: event queue overflow (stimulus outside the README contract)\n"); exit(3); }
		if (top->ioa_wr) rtl_port_calls[0]++;
		if (top->iob_wr) rtl_port_calls[1]++;
		if (top->sample_ce && !rst) on_sample();
	}

	// ---------------------------------------------------------------- bus side, every clk
	void bus_compare(int64_t tc)
	{
		ym_ref_bus_state b;
		ym_ref_get_bus(ref, &b);
		ym_ref_state s;
		uint8_t exp_d = ym_ref_read(ref, a0);
		if (top->dout != exp_d) fail("dout (A0 %d, address %02x) %02x vs %02x", a0, b.address, top->dout, exp_d);
		if (a0 == 0) { if (exp_d & 0x80) cov["busy_seen"]++; if (exp_d & 3) cov["status_flag_seen"]++; }
		else if (b.address < 0x10) cov["data_read_ssg"]++;
		if (a0 && (b.address == 0x0e || b.address == 0x0f)) cov["data_read_port"]++;
		if ((top->irq_n ? 0 : 1) != b.irq_line || b.irq_line != b.irq_state) fail("irq_n %d vs line %d state %d", top->irq_n, b.irq_line, b.irq_state);
		if (U(r24) != b.r24 || U(r25) != (b.r25 & 3) || U(r26) != b.r26 || U(r27) != b.r27)
			fail("timer regs %02x %02x %02x %02x vs %02x %02x %02x %02x", U(r24), U(r25), U(r26), U(r27), b.r24, b.r25 & 3, b.r26, b.r27);
		if (U(addr) != b.address) fail("address %02x vs %02x", U(addr), b.address);
		static const int PS[3] = { 6, 3, 2 };
		if (U(psc) > 2 || PS[U(psc)] != b.prescale) fail("prescale %d vs %d", U(psc), b.prescale);
		if (U(tclk) != (b.total_clocks & 15)) fail("FM sample count %d vs %d", U(tclk), b.total_clocks & 15);
		ym_ref_get_state(ref, &s);
		if (U(sidx) != s.sampindex % 12) fail("output sample index %d vs %u", U(sidx), s.sampindex);
		if (U(fa) != (b.status & 1) || U(fb) != ((b.status >> 1) & 1) || (b.status & 0xfc)) fail("flags A %d B %d vs status %02x", U(fa), U(fb), b.status);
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
			if ((t ? top->iob_out : top->ioa_out) != s.sregs[14 + t]) fail("port %c register %02x vs %02x", 'A' + t, t ? top->iob_out : top->ioa_out, s.sregs[14 + t]);
		}
		if (top->ioa_oe != ((s.sregs[7] >> 6) & 1) || top->iob_oe != ((s.sregs[7] >> 7) & 1)) fail("port directions %d%d vs reg 7 %02x", top->iob_oe, top->ioa_oe, s.sregs[7]);
		static ym_ref_bus_state pbs;
		static bool have = false;
		if (have) {
			if (pbs.timer_running[0] && b.timer_running[0] && b.tmr_exp[0] > pbs.tmr_exp[0] && pbs.tmr_exp[0] <= tc) { cov["timer_a_expiry"]++; if ((b.r27 >> 6) == 2) cov["csm_expiry"]++; }
			if (pbs.timer_running[1] && b.timer_running[1] && b.tmr_exp[1] > pbs.tmr_exp[1] && pbs.tmr_exp[1] <= tc) cov["timer_b_expiry"]++;
			if (!pbs.timer_running[1] && b.timer_running[1]) cov["timer_b_load"]++;
			if (!pbs.irq_state && b.irq_state) cov["irq_rise"]++;
			if (pbs.irq_state && !b.irq_state) cov["irq_fall"]++;
			if (pbs.prescale != b.prescale) cov[b.prescale == 6 ? "prescale_to_6" : b.prescale == 3 ? "prescale_to_3" : "prescale_to_2"]++;
			if (b.port_calls[0] != pbs.port_calls[0]) cov["port_a_write"]++;
			if (b.port_calls[1] != pbs.port_calls[1]) cov["port_b_write"]++;
		}
		pbs = b;
		have = true;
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
		if (top->ssg_a != sn.out[0] || top->ssg_b != sn.out[1] || top->ssg_c != sn.out[2])
			fail("SSG outputs %d %d %d vs %d %d %d", top->ssg_a, top->ssg_b, top->ssg_c, sn.out[0], sn.out[1], sn.out[2]);
		if (sx(top->fm, 16) != sn.out[3]) fail("FM output %d vs %d", sx(top->fm, 16), sn.out[3]);
		if (sn.out[3] != s.last_fm) fail("bench: MAME FM output %d != last_fm %d", sn.out[3], s.last_fm);
		// FM engine
		if (U(egcnt) != (s.env_counter & 0xffff)) fail("envelope counter %04x vs %08x", U(egcnt), s.env_counter);
		if (U(pcount) != s.prepare_count) fail("prepare count %d vs %u", U(pcount), s.prepare_count);
		if (U(active) != s.active) fail("active %x vs %x", U(active), s.active);
		bool modexp = s.modified != 0 || adj_cur;
		if (U(modified) != (modexp ? 1 : 0)) fail("modified %d vs %d", U(modified), modexp);
		if (U(mode27) != (s.regs[0x27] >> 6)) fail("mode bits %d vs %02x", U(mode27), s.regs[0x27]);
		if (U(lb8) != s.regs[0xb8] || U(lb9) != s.regs[0xb9]) fail("frequency latches %02x %02x vs %02x %02x", U(lb8), U(lb9), s.regs[0xb8], s.regs[0xb9]);
		for (int c = 0; c < 3; c++) {
			if (U(b0r)[c] != (s.regs[0xb0 + c] & 0x3f)) fail("B%d %02x vs %02x", c, U(b0r)[c], s.regs[0xb0 + c]);
			unsigned f = ((s.regs[0xa4 + c] & 0x3f) << 8) | s.regs[0xa0 + c];
			unsigned m = ((s.regs[0xac + c] & 0x3f) << 8) | s.regs[0xa8 + c];
			if (U(fqm)[c] != f) fail("frequency ch %d %04x vs %04x", c, U(fqm)[c], f);
			if (U(fqm)[3 + c] != m) fail("special frequency %d %04x vs %04x", c, U(fqm)[3 + c], m);
		}
		for (int op = 0; op < 12; op++) {
			int o = OPOFF[op];
			uint32_t ra = U(rega)[o], rb = U(regb)[o];
			if ((ra & 0x7f) != (s.regs[0x30 + o] & 0x7f) || ((ra >> 8) & 0x7f) != (s.regs[0x40 + o] & 0x7f) ||
			    ((ra >> 16) & 0xdf) != (s.regs[0x50 + o] & 0xdf) || ((ra >> 24) & 0x1f) != (s.regs[0x60 + o] & 0x1f) ||
			    (rb & 0x1f) != (s.regs[0x70 + o] & 0x1f) || ((rb >> 8) & 0xff) != s.regs[0x80 + o] || ((rb >> 16) & 0xf) != (s.regs[0x90 + o] & 0xf))
				fail("operator %d registers", op);
			uint64_t q = U(opmem)[o];
			uint32_t ph = uint32_t(q >> 14) & 0xfffff;
			int att = int(q >> 4) & 0x3ff, est = int(q >> 2) & 3, key = int(q >> 1) & 1, inv = int(q & 1);
			if (ph != (s.phase[op] & 0xfffff)) fail("op %d phase %05x vs %08x", op, ph, s.phase[op]);
			if (att != s.att[op]) fail("op %d attenuation %03x vs %03x", op, att, s.att[op]);
			if (est + 1 != s.egst[op]) fail("op %d envelope state %d vs %d", op, est + 1, s.egst[op]);
			if (key != s.key[op]) fail("op %d key %d vs %d", op, key, s.key[op]);
			if (inv != (s.inv[op] & 1)) fail("op %d SSG-EG inverted %d vs %d", op, inv, s.inv[op]);
			int kon = (U(kon) >> o) & 1;
			int csm = (U(csm_pend) && (o & 3) == 2) ? 1 : 0;
			int lexp = s.live[op] | ((adj_cur && (o & 3) == 2) ? 4 : 0);
			if ((kon | (csm << 2)) != lexp) fail("op %d key-on sources %d vs %d", op, kon | (csm << 2), lexp);
		}
		if (sn.rs_before) for (int c = 0; c < 3; c++) last_fb1[c] = fb0x[c] = 0;
		bool fmt = int(s.total_clocks) != last_tc;
		last_tc = s.total_clocks;
		if (U(kon) & 0x8888) fail("key-on source at a non-operator offset %04x (MAME has no operator there)", U(kon));
		for (int c = 0; c < 3; c++) {
			if (fmt) { fb0x[c] = last_fb1[c]; last_fb1[c] = sx(U(chmem)[c] >> 14, 14); }
			uint32_t e = U(chmem)[c];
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
				for (int c = 0; c < 3; c++) if ((s.active >> c) & 1) { snprintf(b, sizeof b, "alg_%d_active", s.regs[0xb0 + c] & 7); cov[b]++; if ((s.regs[0xb0 + c] >> 3) & 7) cov["feedback_active"]++; }
				if ((s.regs[0x27] >> 6) && (s.active & 4)) cov["ch3_special_mode_active"]++;
				for (int op = 0; op < 12; op++) {
					int o = OPOFF[op];
					if (s.regs[0x90 + o] & 8) {
						if (s.inv[op] != pv.inv[op]) { snprintf(b, sizeof b, "ssgeg_mode%d_invert_change", s.regs[0x90 + o] & 7); cov[b]++; }
						if (pv.egst[op] != 1 && s.egst[op] == 1 && pv.key[op] == s.key[op]) cov["ssgeg_restart"]++;
					}
					if (pv.key[op] != s.key[op]) cov[s.key[op] ? "key_on" : "key_off"]++;
					if (pv.egst[op] != s.egst[op]) { snprintf(b, sizeof b, "eg_%d_to_%d", pv.egst[op], s.egst[op]); cov[b]++; }
				}
				if (s.prepare_count == 0 && pv.prepare_count == 4096) cov["periodic_prepare"]++;
				if (out[3] == 32767 || out[3] == -32768) cov["fm_clamp"]++;
			}
			for (int op = 0; op < 12; op++) if (s.live[op] & 4) { cov["csm_source_pending"]++; break; }
			snprintf(b, sizeof b, "resample_p%d_step%d", s.clock_prescale, (s.sampindex - 1) & (s.clock_prescale == 6 ? 3 : 1)); cov[b]++;
			if (s.env_state >= 32 && ((s.sregs[13] & 1) || !(s.sregs[13] & 8))) { snprintf(b, sizeof b, "ssg_env_hold_shape%d", s.sregs[13] & 15); cov[b]++; }
			if (s.env_state != pv.env_state) { snprintf(b, sizeof b, "ssg_env_step_shape%d", s.sregs[13] & 15); cov[b]++; }
			if (s.noise_state != pv.noise_state) cov[(s.sregs[6] & 31) == 0 ? "ssg_noise_step_period0" : "ssg_noise_step"]++;
			for (int c = 0; c < 3; c++) {
				if (s.tone_state[c] != pv.tone_state[c] && ((s.sregs[2 * c] | (s.sregs[2 * c + 1] << 8)) & 0xfff) == 0) cov["ssg_tone_period0"]++;
				if (out[c] && (s.sregs[8 + c] & 16)) cov["ssg_env_output"]++;
				if (out[c] && !(s.sregs[8 + c] & 16)) cov["ssg_fixed_output"]++;
			}
		}
		pv = s;
		have = true;
	}

	// ---------------------------------------------------------------- bus driver
	void drive_one()
	{
		if (wq.empty()) { cs_n = 1; we_n = 1; clock(); return; }
		W w = wq.front();
		wq.pop_front();
		if (w.kind == 2) { for (int i = 0; i < w.d; i++) { if (p(0.02)) a0 = int(u(2)); if (p(0.01)) pa = int(u(256)); if (p(0.01)) pb = int(u(256)); clock(); } return; }
		if (w.kind == 3) { power_on(); return; }
		if (w.kind == 1) { ic_n = 0; int n = 1 + int(u(4)); for (int i = 0; i < n; i++) clock(); ic_n = 1; clock(); return; }
		int len = 1 + int(u(3));
		for (int i = 0; i < len; i++) {
			cs_n = 0; we_n = 0;
			a0 = (i == len - 1) ? w.a0 : int(u(2));
			din = (i == len - 1) ? w.d : int(u(256));
			clock();
		}
		int k = int(u(3));
		cs_n = (k == 1) ? 0 : 1; we_n = (k == 1) ? 1 : 0;
		if (k == 2) { cs_n = 1; we_n = 1; }
		clock();
		cs_n = 1; we_n = 1;
		int g = gapmin + int(u(gapmin));
		for (int i = 0; i < g; i++) clock();
	}
	void wr(int a, int d, bool addr = true) { if (addr) wq.push_back({ 0, 0, a }); wq.push_back({ 0, 1, d }); }
	void idle(int n) { wq.push_back({ 2, 0, n }); }

	// ---------------------------------------------------------------- stimulus
	void voice(int c)
	{
		static const int bases[4] = { 0, 8, 4, 12 };
		wr(0xb0 + c, int(u(64)));
		for (int k = 0; k < 4; k++) {
			int o = c + bases[k];
			wr(0x30 + o, int(u(128)));
			wr(0x40 + o, p(0.5) ? int(u(32)) : int(u(128)));
			wr(0x50 + o, int(u(256)) | (p(0.3) ? 0x1f : 0));
			wr(0x60 + o, int(u(32)));
			wr(0x70 + o, int(u(32)));
			wr(0x80 + o, int(u(256)));
			wr(0x90 + o, p(0.35) ? 8 | int(u(8)) : int(u(16)) & (p(0.8) ? 7 : 15));
		}
		freq(c);
	}
	void freq(int c)
	{
		if (p(0.9)) wr(0xa4 + c, int(u(64)));
		wr(0xa0 + c, int(u(256)));
	}
	void special()
	{
		wr(0x27, (p(0.5) ? 0x40 : 0x80) | (int(u(256)) & 0x3f & ~3) | (p(0.5) ? 1 : 0));
		for (int n = 0; n < 3; n++) { if (p(0.9)) wr(0xac + n, int(u(64))); wr(0xa8 + n, int(u(256))); }
	}
	void timers()
	{
		wr(0x24, p(0.5) ? 0xff : int(u(256)));
		wr(0x25, int(u(4)));
		wr(0x26, p(0.5) ? 0xf8 + int(u(8)) : int(u(256)));
		wr(0x27, int(u(256)) & (p(0.5) ? 0x3f : 0xff));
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
	}
	void presc() { int a = 0x2d + int(u(3)); wq.push_back({ 0, 0, a }); if (p(0.3)) { wq.push_back({ 0, 0, 0x2d + int(u(3)) }); } }
	void keyon(int c) { wr(0x28, (int(u(16)) << 4) | c | (p(0.03) ? 3 : 0)); }
	void loud()
	{
		static const int bases[4] = { 0, 8, 4, 12 };
		for (int c = 0; c < 3; c++) {
			wr(0xb0 + c, 7 | (int(u(8)) << 3));
			for (int k = 0; k < 4; k++) {
				int o = c + bases[k];
				wr(0x30 + o, 1 + int(u(4))); wr(0x40 + o, 0); wr(0x50 + o, 0x1f); wr(0x60 + o, 0); wr(0x70 + o, 0); wr(0x80 + o, 0x0f); wr(0x90 + o, 0);
			}
			wr(0xa4 + c, 0x22); wr(0xa0 + c, int(u(256)));
			wr(0x28, 0xf0 | c);
		}
	}
	void read_status() { wq.push_back({ 0, 0, int(u(16)) }); a0 = int(u(2)); }

	void gen(const std::string &mode)
	{
		int k = int(u(100));
		if (mode == "chaos") {
			if (k < 3) { wq.push_back({ 1, 0, 0 }); return; }
			if (k < 10) { presc(); return; }
			if (k < 60) { wr(int(u(256)), int(u(256)), p(0.9)); idle(int(u(400))); return; }
			if (k < 80) { ssg(); return; }
			keyon(int(u(3)));
			idle(int(u(2000)));
			return;
		}
		if (mode == "timers") {
			if (k < 40) timers();
			else if (k < 55) special();
			else if (k < 70) voice(int(u(3)));
			else if (k < 80) presc();
			else if (k < 83) wq.push_back({ 1, 0, 0 });
			else keyon(int(u(3)));
			idle(int(u(3000)));
			return;
		}
		if (mode == "ssg") {
			if (k < 70) ssg();
			else if (k < 78) presc();
			else if (k < 80) wq.push_back({ 1, 0, 0 });
			else if (k < 90) read_status();
			else { voice(int(u(3))); keyon(int(u(3))); }
			idle(int(u(1500)));
			return;
		}
		if (mode == "quiet") {                   // long stretches without FM writes: the periodic prepare (4097 samples)
			if (k < 30) { loud(); idle(20000); return; }
			if (k < 50) { voice(int(u(3))); keyon(int(u(3))); }
			if (k < 55) presc();
			if (k < 85) { for (int i = 0; i < 30; i++) { ssg(); idle(40000); } return; }
			idle(400000);
			return;
		}
		if (mode == "edge") {
			gapmin = 4 + int(u(8));
			if (k < 30) presc(); else if (k < 60) ssg(); else if (k < 75) keyon(int(u(3))); else if (k < 85) timers();
			else wq.push_back({ 1, 0, 0 });
			idle(int(u(40)));
			return;
		}
		// music
		if (k < 2) loud();
		else if (k < 15) voice(int(u(3)));
		else if (k < 40) keyon(int(u(3)));
		else if (k < 50) freq(int(u(3)));
		else if (k < 56) special();
		else if (k < 60) timers();
		else if (k < 65) presc();
		else if (k < 80) ssg();
		else if (k < 81) wq.push_back({ 1, 0, 0 });
		else if (k < 82 && p(0.2)) wq.push_back({ 3, 0, 0 });
		else idle(int(u(6000)));
	}
};

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 4) { printf("usage: Vtb_top <music|chaos|timers|ssg|edge> <ticks> <seed> [r<min>-<max>] [j]\n"); return 2; }
	std::string mode = argv[1];
	uint64_t nt = strtoull(argv[2], nullptr, 0);
	Bench b(0x9E3779B97F4A7C15ULL * (strtoull(argv[3], nullptr, 0) + 1));
	for (int i = 4; i < argc; i++) {
		if (argv[i][0] == 'r') sscanf(argv[i] + 1, "%u-%u", &b.rmin, &b.rmax);
		if (argv[i][0] == 'j') b.jitter = true;
	}
	b.rper = b.rmin + unsigned(b.u(b.rmax - b.rmin + 1));
	b.power_on();
	while (b.ticks < nt) {
		if (b.wq.empty()) b.gen(mode);
		b.drive_one();
	}
	// drain
	b.cs_n = 1; b.we_n = 1;
	for (int i = 0; i < 4000 && !b.snaps.empty(); i++) b.clock();
	printf("PASS %s: ticks %" PRIu64 ", samples %" PRIu64 ", clocks %" PRIu64 ", max processing %" PRIu64 " clk, clk/ce %u-%u%s, mismatches 0\n",
	       mode.c_str(), b.ticks, b.samples, b.clks, b.max_proc, b.rmin, b.rmax, b.jitter ? " jitter" : "");
	printf("COV");
	for (auto &kv : b.cov) printf(" %s=%" PRIu64, kv.first.c_str(), kv.second);
	printf("\n");
	return 0;
}
