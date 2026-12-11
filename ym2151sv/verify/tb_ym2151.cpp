// tb_ym2151.cpp -- lockstep bench: ym2151sv (Verilator model of tb_top) against MAME's own ym2151_device
// (verify/ref_api.*, MAME's ymopm.cpp + ymfm compiled unmodified). Adapted from ym3526sv/verify/tb_ym3526.cpp (ours).
//
//   Vtb_top rand <samples> <seed> [ce_period] [jitter]   random campaign (ce_period 0 = pick per segment)
//   Vtb_top directed <seed>                             directed sequences, then a random tail
//
// Time: the reference runs on the shim's exact clock (half chip clocks): chip clock (ce) k at time 2k, every bus event
// of a clk at 2 * (ce pulses before that clk) + 1, so events come before the ce of their own clk, and a MAME timer due
// at the same odd time fires before them (the RTL shows an expiry from the clk after its ce). Every clk the bench
// moves the reference to the clk's time, compares the bus side (dout for the current A0, /IRQ, busy time left, timers
// with their remaining chip clocks, status flags, timer registers, address latch, CT pins, sample count), then applies
// the clk's events (/IC edge, write) to the reference, then the sample tick (every 64th ce): MAME generates the sample
// and the bench keeps a snapshot of its outputs and whole synthesizer state, which is compared when the RTL's
// sample_ce comes: outputs (and the stream divisor / floats), registers, key-on sources, envelope counter, LFO, noise,
// noise waveform, prepare counter, modified flag, active mask, every operator (phase, attenuation, state, key) and
// every channel (feedback pipe). Exit status 0 = no mismatch.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cinttypes>
#include <deque>
#include <random>
#include <string>
#include <vector>
#include <algorithm>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_api.h"

#define U(n) (top->tb_top__DOT__u__DOT__##n)
#define L(n) (top->tb_top__DOT__u__DOT__u_lfo__DOT__##n)
#define P(n) (top->tb_top__DOT__u__DOT__u_pg__DOT__##n)

static const char *EGN[5] = { "??", "AT", "DC", "SU", "RL" };
static const int ALG_OUT[8] = { 0x8, 0x8, 0x8, 0x8, 0xa, 0xe, 0xe, 0xf };   // operators in the sum (bit k = m_op[k])

struct Cov
{
	uint64_t egst[5] = {}, trans[5][5] = {}, rate_at[64] = {}, rate_ev[64] = {};
	uint64_t alg[8] = {}, fb[8] = {}, dt1[8] = {}, dt2[4] = {}, mul[16] = {}, ks[4] = {}, blk[8] = {}, note[16] = {};
	uint64_t wave_am[4] = {}, wave_pm[4] = {}, pms[8] = {}, ams[4] = {}, amen = 0, rl[4] = {};
	uint64_t noise_on = 0, noise_frq[32] = {}, lfo_rst = 0, lfo_rate_hi = 0, nwave_used = 0;
	uint64_t pg_under = 0, pg_under0 = 0, pg_over1 = 0, pg_over2 = 0, pg_overmax = 0, pg_norm = 0;
	uint64_t keyon_at = 0, keyon_instant = 0, keyoff = 0, at_to_dc = 0, to_su = 0, prep_count = 0, prep_4097 = 0;
	uint64_t stale_active = 0, out_clamp_hi = 0, out_clamp_lo = 0, chan_out_off = 0, inactive_frozen_fb = 0;
	uint64_t wr_addr[256] = {}, wr_data = 0, wr_addronly = 0, wr_dataonly = 0, resets = 0, por = 0, ic_writes = 0;
	uint64_t ev_same_tick = 0, ev_tick_m1 = 0, ev_tick_p1 = 0, ev_busy = 0, ev_rs_wr = 0;
	// timers / status / pins
	uint64_t a_exp = 0, b_exp = 0, a_load = 0, b_load_ph[16] = {}, a_stop = 0, b_stop = 0;
	uint64_t flag_reset_a = 0, flag_reset_b = 0, irq_rise = 0, irq_fall = 0, exp_noflag = 0;
	uint64_t csm_queue = 0, csm_after = 0, exp_and_write = 0, exp_and_tick = 0, reset_running = 0;
	uint64_t busy_seen = 0, busy_write = 0, ct_change = 0, dout_a0 = 0, status_seen[256] = {};
	uint64_t max_q = 0, max_proc = 0;
	uint64_t rw_op = 0, rw_ch = 0, rw_bank_used = 0;   // same-address read + write in one clk
};

struct Snap
{
	int32_t out[2], mx;
	float f[2];
	uint64_t clk;
	bool rs_before;      // a /IC reset came between the previous tick and this one
	ym_ref_state s;
};

class Bench
{
public:
	Vtb_top *top;
	ym_ref *ref = nullptr;
	std::mt19937_64 rng;
	uint32_t clock_hz = 3579545;
	Cov cov;

	// pins
	int cs_n = 1, we_n = 1, rd_n = 1, a0 = 0, din = 0, ic_n = 1, ce = 0, rst = 0;
	// mirror of the RTL's capture registers
	int stb_prev = 0, ic_prev = 1, cecnt = 0, a0_h = 0, d_h = 0;
	int64_t nce = 0;
	uint64_t clks = 0, samples = 0, ticks = 0, mism = 0, last_tick_clk = 0, last_ev_clk = ~0ull;
	std::deque<Snap> snaps;
	int last_fb1[8] = {};
	bool written[256] = {};
	bool reset_pending = false, pending_addr = false, fin_cx = false;
	int fixed = 0;
	bool stop1 = getenv("YM_STOP1") != nullptr;
	int64_t dbg_sample = getenv("YM_DBGS") ? atoll(getenv("YM_DBGS")) : -1;
	ym_ref_bus_state pb{};
	bool have_pb = false;
	ym_ref_state prev{};
	bool have_prev = false;

	// ce generator
	int ce_period = 4, ce_jitter = 0;
	uint64_t next_ce = 0;
	// bus driver
	struct W { int a0, d, rs; };
	std::deque<W> wq;
	int drv = 0, stb_left = 0, gap_left = 0, stb_len_max = 3, gap_max = 4, style = 0, glitch = 0, burst = 0, short_ok = 0;
	int ic_hold = 0, ic_low_left = 0;
	W cur{};
	uint64_t proc_start = 0;
	bool in_proc = false;

	// shadow of the channel / operator registers the stimulus builds on
	uint8_t r20[8] = {}, r28[8] = {}, r38[8] = {};

	uint64_t u(uint64_t n) { return n ? rng() % n : 0; }
	bool p(double x) { return std::uniform_real_distribution<double>(0, 1)(rng) < x; }

	Bench(uint64_t seed) : rng(seed) { top = new Vtb_top; }

	void fail(const char *fmt, ...)
	{
		va_list ap;
		va_start(ap, fmt);
		printf("MISMATCH sample %" PRIu64 " clk %" PRIu64 ": ", samples, clks);
		vprintf(fmt, ap);
		printf("\n");
		va_end(ap);
		mism++;
		if (stop1 || mism > 20) { printf("stopping\n"); report(); exit(1); }
	}

	static int sx(uint64_t v, int bits) { int s = 64 - bits; return int(int64_t(v << s) >> s); }

	// ---------------------------------------------------------------- power-on
	void power_on()
	{
		static const uint32_t clocks[3] = { 3579545, 4000000, 3000000 };
		clock_hz = clocks[u(3)];
		rst = 1; cs_n = 1; we_n = 1; rd_n = 1; ic_n = 1; ce = 0; ic_hold = 0; ic_low_left = 0;
		for (int k = 0; k < 3 + int(u(3)); k++) clock();
		rst = 0;
		if (ref) ym_ref_destroy(ref);
		ref = ym_ref_create(clock_hz);
		snaps.clear();
		for (int c = 0; c < 8; c++) { last_fb1[c] = 0; r20[c] = 0xc0; r28[c] = 0; r38[c] = 0; }
		for (int i = 0; i < 256; i++) written[i] = false;
		have_prev = false;
		have_pb = false;
		reset_pending = false;
		pending_addr = false;
		fin_cx = false;
		nce = 0;
		cov.por++;
		next_ce = clks + 1;
		wq.clear(); drv = 0; stb_left = 0; gap_left = 0;
	}

	// ---------------------------------------------------------------- one clock
	void clock()
	{
		top->rst = rst; top->ce = ce; top->cs_n = cs_n; top->we_n = we_n; top->rd_n = rd_n; top->a0 = a0; top->din = din;
		top->ic_n = ic_n;
		top->clk = 0;
		top->eval();
		int stb_now = (!cs_n && !we_n) ? 1 : 0;
		// MLAB no_rw_check: a read in the clk of a write to the same address returns undefined data
		if (U(op_we) && U(op_wa) == U(op_ra) && U(st) != 9) cov.rw_op++;   // (S_CLR: the read is not used)
		if (U(ch_we)) cov.rw_ch += 0;   // chmem is written at ch_ra by construction: the read there is never used
		if (U(bk_we) && U(st) != 0) cov.rw_bank_used++;
		int st_now = U(st);
		if (st_now == 8) fin_cx = U(cx_after);   // S_FIN
		if (rst)
		{
			stb_prev = 0; ic_prev = 1; cecnt = 0; a0_h = 0; d_h = 0;
			snaps.clear();
			in_proc = false;
		}
		else
		{
			int64_t tc = 2 * nce + 1;
			ym_ref_advance(ref, tc);
			bus_compare(tc);
			int rise = (!ic_prev && ic_n) ? 1 : 0;
			int fall = (ic_prev && !ic_n) ? 1 : 0;
			int wr = (stb_prev && !stb_now) ? 1 : 0;
			int tk = (ce && cecnt == 63) ? 1 : 0;
			int ex = (ce && U(ra) && U(ca) == 1 && !rise) ? 1 : 0;   // (coverage only: RTL timer A expiry in this clk)
			if (fall) ym_ref_ic(ref, 0);
			if (rise)
			{
				if (U(ra) || U(rb)) cov.reset_running++;
				ym_ref_ic(ref, 1);
				reset_pending = true;
				for (int c = 0; c < 8; c++) { r20[c] = 0xc0; r28[c] = 0; r38[c] = 0; }
				cov.resets++;
			}
			if (wr)
			{
				if (!ic_n) cov.ic_writes++;
				ym_ref_write(ref, a0_h, d_h);
				if (ic_n)
				{
					if (a0_h == 0) { if (pending_addr) cov.wr_addronly++; pending_addr = true; }
					else
					{
						ym_ref_bus_state b;
						ym_ref_get_bus(ref, &b);
						cov.wr_addr[b.address]++; cov.wr_data++;
						if (!pending_addr) cov.wr_dataonly++;
						pending_addr = false;
						if (ex) cov.exp_and_write++;
						if (b.busy_end > tc + 128 - 2) {}
					}
				}
			}
			if (rise || (wr && a0_h && ic_n))
			{
				if (tk) cov.ev_same_tick++;
				if (rise && wr) cov.ev_rs_wr++;
				if (clks == last_tick_clk + 1) cov.ev_tick_p1++;
				if (U(st) != 0) cov.ev_busy++;
				last_ev_clk = clks;
			}
			if (ex && tk) cov.exp_and_tick++;
			if (U(pop) && ((U(qhead) >> 16) & 1))
			{
				if ((U(qhead) >> 17) & 1) cov.csm_after++; else cov.csm_queue++;
			}
			if (ce)
			{
				nce++;
				if (tk)
				{
					if (last_ev_clk + 1 == clks) cov.ev_tick_m1++;
					last_tick_clk = clks;
					ticks++;
					ym_ref_advance(ref, 2 * nce);
					Snap sn;
					ym_ref_sample(ref, sn.out, &sn.mx, sn.f);
					ym_ref_get_state(ref, &sn.s);
					sn.clk = clks;
					sn.rs_before = reset_pending;
					reset_pending = false;
					snaps.push_back(sn);
				}
				cecnt = (cecnt + 1) & 63;
			}
			if (stb_now) { a0_h = a0; d_h = din; }
			stb_prev = stb_now; ic_prev = ic_n;
		}
		top->clk = 1;
		top->eval();
		clks++;
		if (top->ovf) { printf("BENCH: event queue overflow (stimulus outside the README contract)\n"); report(); exit(3); }
		uint64_t qc = U(qcnt);
		if (qc > cov.max_q) cov.max_q = qc;
		int st = U(st);
		if (st == 1 && !in_proc) { in_proc = true; proc_start = clks; }
		if (top->sample_ce)
		{
			if (in_proc) { uint64_t d = clks - proc_start; if (d > cov.max_proc) cov.max_proc = d; in_proc = false; }
			on_sample();
		}
		if (dbg_sample >= 0 && int64_t(samples) == dbg_sample && st == 4)
			printf("DBG op %2d step %06x ph %05x lfo_pm %d kc %02x kf %02x pms %d dt1 %d dt2 %d mul %d | eff %d blk %d pa %d sh %d\n", int(U(opn)), U(pg_step), U(w_ph), sx(U(lfo_pm), 8),
			       U(q28), U(q30), U(q38) >> 5, (U(q40) >> 4) & 7, (U(qc0) >> 5) & 3, U(q40) & 15, sx(P(eff), 13), P(blk), P(pa), P(sh));
		// phase table coverage (operator stage 1)
		if (st == 3)
		{
			int eff = sx(P(eff), 13), blk = P(blk);
			if (eff < 0) { if (blk == 0) cov.pg_under0++; else cov.pg_under++; }
			else if (eff >= 768) { int e1 = eff - 768; int b4 = blk + (e1 >= 768 ? 1 : 0); if (b4 >= 7) cov.pg_overmax++; else if (e1 >= 768) cov.pg_over2++; else cov.pg_over1++; }
			else cov.pg_norm++;
		}
	}

	// ---------------------------------------------------------------- bus side, every clk
	void bus_compare(int64_t tc)
	{
		ym_ref_bus_state b;
		ym_ref_get_bus(ref, &b);
		uint8_t exp_d = ym_ref_read(ref, a0);
		if (top->dout != exp_d) fail("dout (A0 %d) %02x vs %02x", a0, top->dout, exp_d);
		if (a0 == 1) { cov.status_seen[exp_d]++; if (exp_d & 0x80) cov.busy_seen++; } else cov.dout_a0++;
		if ((top->irq_n ? 0 : 1) != b.irq_line || b.irq_line != b.irq_state) fail("irq_n %d vs line %d state %d", top->irq_n, b.irq_line, b.irq_state);
		if (U(r10) != b.r10 || U(r11) != (b.r11 & 3) || U(r12) != b.r12 || U(r14) != b.r14)
			fail("timer regs %02x %02x %02x %02x vs %02x %02x %02x %02x", U(r10), U(r11), U(r12), U(r14), b.r10, b.r11 & 3, b.r12, b.r14);
		if (U(addr) != b.address) fail("address %02x vs %02x", U(addr), b.address);
		if (U(tclk) != (b.total_clocks & 15)) fail("sample count %d vs %d", U(tclk), b.total_clocks & 15);
		if (U(fa) != (b.status & 1) || U(fb) != ((b.status >> 1) & 1) || (b.status & 0xfc)) fail("flags A %d B %d vs status %02x", U(fa), U(fb), b.status);
		int64_t bl = (b.busy_end > tc) ? (b.busy_end - tc) : 0;
		if ((bl & 1) || int64_t(U(bcnt)) != bl / 2) fail("busy chip clocks left %d vs %" PRId64, U(bcnt), bl / 2);
		if ((top->ct1 | (top->ct2 << 1)) != b.port) fail("CT pins %d%d vs port %d", top->ct2, top->ct1, b.port);
		if (U(ic_q) != b.reset_state && !rst) fail("reset state %d vs %d", U(ic_q), b.reset_state);
		for (int t = 0; t < 2; t++)
		{
			int run = t ? U(rb) : U(ra);
			if (run != b.timer_running[t] || b.tmr_en[t] != b.timer_running[t]) fail("timer %c running %d vs %d (armed %d)", 'A' + t, run, b.timer_running[t], b.tmr_en[t]);
			if (run && b.timer_running[t])
			{
				int64_t left = (b.tmr_exp[t] - tc) / 2;
				int64_t cnt = t ? U(cb) : U(ca);
				if (((b.tmr_exp[t] - tc) & 1) || cnt != left) fail("timer %c chip clocks left %" PRId64 " vs %" PRId64, 'A' + t, cnt, left);
			}
		}
		if (have_pb)
		{
			if (pb.timer_running[0] && b.timer_running[0] && b.tmr_exp[0] > pb.tmr_exp[0] && pb.tmr_exp[0] <= tc)
			{
				cov.a_exp++;
				if (!(b.r14 & 4)) cov.exp_noflag++;
			}
			if (pb.timer_running[1] && b.timer_running[1] && b.tmr_exp[1] > pb.tmr_exp[1] && pb.tmr_exp[1] <= tc) cov.b_exp++;
			if (!pb.timer_running[0] && b.timer_running[0]) cov.a_load++;
			if (!pb.timer_running[1] && b.timer_running[1]) cov.b_load_ph[pb.total_clocks & 15]++;
			if (pb.timer_running[0] && !b.timer_running[0]) cov.a_stop++;
			if (pb.timer_running[1] && !b.timer_running[1]) cov.b_stop++;
			if ((pb.status & 1) && !(b.status & 1) && b.reset_state && pb.reset_state) cov.flag_reset_a++;
			if ((pb.status & 2) && !(b.status & 2) && b.reset_state && pb.reset_state) cov.flag_reset_b++;
			if (!pb.irq_state && b.irq_state) cov.irq_rise++;
			if (pb.irq_state && !b.irq_state) cov.irq_fall++;
			if (pb.port != b.port) cov.ct_change++;
			if (b.busy_end > pb.busy_end) cov.busy_write++;
		}
		pb = b;
		have_pb = true;
	}

	// ---------------------------------------------------------------- synthesizer side, per sample
	void on_sample()
	{
		if (snaps.empty()) { fail("sample_ce without a pending tick"); return; }
		Snap sn = snaps.front();
		snaps.pop_front();
		samples++;
		compare(sn);
	}

	void compare(Snap &sn)
	{
		ym_ref_state &s = sn.s;
		bool cx = fin_cx;
		fin_cx = false;
		if (sn.rs_before) for (int c = 0; c < 8; c++) last_fb1[c] = 0;
		int16_t ol = int16_t(top->left), orr = int16_t(top->right);
		if (ol != sn.out[0] || orr != sn.out[1]) fail("output %d %d vs %d %d", ol, orr, sn.out[0], sn.out[1]);
		if (sn.mx != 32768) fail("stream divisor %d", sn.mx);
		if (sn.f[0] != float(double(ol) / 32768.0) || sn.f[1] != float(double(orr) / 32768.0)) fail("stream float");
		if (ol == 32767) cov.out_clamp_hi++;
		if (ol == -32768) cov.out_clamp_lo++;
		// global registers
		const uint8_t *R = s.regs;
		if (U(lfo_rst) != ((R[0x01] >> 1) & 1)) fail("reg 01 bit 1 %d vs %02x", U(lfo_rst), R[0x01]);
		if (U(nen) != (R[0x0f] >> 7) || U(nfrq) != (R[0x0f] & 0x1f)) fail("reg 0F");
		if (U(r18) != R[0x18]) fail("reg 18 %02x vs %02x", U(r18), R[0x18]);
		if (U(amd) != (R[0x19] & 0x7f) || U(pmd) != (R[0x1a] & 0x7f)) fail("AMD / PMD %02x %02x vs %02x %02x", U(amd), U(pmd), R[0x19], R[0x1a]);
		if (U(wv) != (R[0x1b] & 3)) fail("LFO waveform");
		for (int c = 0; c < 8; c++)
		{
			uint32_t rc = U(regc)[c];
			int v20 = rc & 0xff, v28 = (rc >> 8) & 0xff, v30 = (rc >> 16) & 0xff, v38 = (rc >> 24) & 0xff;
			if (v20 != R[0x20 + c] || v28 != (R[0x28 + c] & 0x7f) || v30 != (R[0x30 + c] >> 2) || v38 != (((R[0x38 + c] >> 4) & 7) << 2 | (R[0x38 + c] & 3)))
				fail("channel %d registers %02x %02x %02x %02x vs %02x %02x %02x %02x", c, v20, v28, v30, v38, R[0x20 + c], R[0x28 + c], R[0x30 + c], R[0x38 + c]);
		}
		for (int o = 0; o < 32; o++)
		{
			uint32_t ra = U(rega)[o], rb = U(regb)[o];
			int v40 = ra & 0xff, v60 = (ra >> 8) & 0xff, v80 = (ra >> 16) & 0xff, va0 = (ra >> 24) & 0xff, vc0 = rb & 0xff, ve0 = (rb >> 8) & 0xff;
			int e40 = R[0x40 + o] & 0x7f, e60 = R[0x60 + o] & 0x7f, e80 = ((R[0x80 + o] >> 6) << 5) | (R[0x80 + o] & 0x1f);
			int ea0 = ((R[0xa0 + o] >> 7) << 5) | (R[0xa0 + o] & 0x1f), ec0 = ((R[0xc0 + o] >> 6) << 5) | (R[0xc0 + o] & 0x1f), ee0 = R[0xe0 + o];
			if (v40 != e40 || v60 != e60 || v80 != e80 || va0 != ea0 || vc0 != ec0 || ve0 != ee0)
				fail("operator %d registers %02x %02x %02x %02x %02x %02x vs %02x %02x %02x %02x %02x %02x", o, v40, v60, v80, va0, vc0, ve0, e40, e60, e80, ea0, ec0, ee0);
			// key-on sources: normal (register 08), CSM (one flag; the CSM expiry applied at the end of the sample)
			int kn = (U(kon) >> o) & 1;
			int csm = U(csm_pend);
			int exp_live = s.live[o] | (cx ? 4 : 0);
			if (kn != (exp_live & 1) || csm != ((exp_live >> 2) & 1) || (exp_live & 2)) fail("operator %d key sources %d%d vs %x", o, csm, kn, exp_live);
			// operator state
			uint64_t m = U(opmem)[o];
			uint32_t ph = uint32_t(m >> 13) & 0xfffff;
			int att = int(m >> 3) & 0x3ff;
			int egs = int(m >> 1) & 3;
			int key = int(m & 1);
			if (ph != (s.phase[o] & 0xfffff)) fail("op %d phase %05x vs %08x", o, ph, s.phase[o]);
			if (att != s.att[o]) fail("op %d attenuation %03x vs %03x", o, att, s.att[o]);
			if (egs + 1 != s.egst[o]) fail("op %d envelope state %s vs %s", o, EGN[egs + 1], EGN[s.egst[o] < 5 ? s.egst[o] : 0]);
			if (key != s.key[o]) fail("op %d key %d vs %d", o, key, s.key[o]);
		}
		for (int c = 0; c < 8; c++)
		{
			uint32_t m = U(chmem)[c];
			int f1 = sx(m >> 14, 14), fin = sx(m & 0x3fff, 14);
			if (f1 != s.fb1[c] || fin != s.fbin[c] || last_fb1[c] != s.fb0[c])
				fail("channel %d feedback %d %d %d vs %d %d %d", c, last_fb1[c], f1, fin, s.fb0[c], s.fb1[c], s.fbin[c]);
			last_fb1[c] = f1;
		}
		// engine
		bool mod = U(modified);
		if ((s.env_counter & 0xffff) != U(egcnt)) fail("envelope counter %04x vs %08x", U(egcnt), s.env_counter);
		if (s.prepare_count != U(pcount)) fail("prepare count %d vs %d", U(pcount), s.prepare_count);
		if (s.active != U(active)) fail("active %02x vs %02x", U(active), s.active);
		if (mod != (cx || s.modified != 0)) fail("modified %d vs %x (CSM after %d)", mod, s.modified, cx);
		// LFO / noise
		if ((s.lfo_counter & 0x3fffffff) != L(lc)) fail("LFO counter %08x vs %08x", L(lc), s.lfo_counter);
		if ((s.noise_lfsr & 0x1ffffff) != L(lfsr)) fail("noise LFSR %07x vs %08x", L(lfsr), s.noise_lfsr);
		if (s.noise_counter != L(ncnt) || (s.noise_state & 1) != L(nst) || s.noise_state > 1) fail("noise counter %d %d vs %d %d", L(ncnt), L(nst), s.noise_counter, s.noise_state);
		if (s.lfo_am != L(am)) fail("LFO AM %d vs %d", L(am), s.lfo_am);
		int lidx = (s.lfo_counter >> 22) & 0xff;
		written[(lidx + 1) & 0xff] = true;
		if (L(z0) != written[0]) fail("noise waveform entry 0 written %d vs %d", L(z0), written[0]);
		for (int i = 0; i < 256; i++)
			if (written[i] && (L(nw)[i] != s.nwave[i] || (s.nwave_full[i] >> 8) != s.nwave[i])) fail("noise waveform [%d] %02x vs %04x", i, L(nw)[i], s.nwave_full[i]);
		if (dbg_sample >= 0 && int64_t(samples) == dbg_sample + 1 && have_prev)
			for (int o = 0; o < 32; o++) printf("REF op %2d step %06x (cache %x) ph %08x lfo_counter %08x pmd %d wave %d\n", o, s.phase[o] - prev.phase[o], s.c_phase_step[o], s.phase[o], s.lfo_counter, s.regs[0x1a] & 0x7f, s.regs[0x1b] & 3);
		coverage(s);
		prev = s;
		have_prev = true;
	}

	void coverage(const ym_ref_state &s)
	{
		const uint8_t *R = s.regs;
		bool prep = U(prep);
		if (prep) { cov.prep_count++; if (have_prev && prev.modified == 0) cov.prep_4097++; }
		int wv = R[0x1b] & 3;
		if ((R[0x19] & 0x7f) && s.lfo_am) cov.wave_am[wv]++;
		if (R[0x1a] & 0x7f) cov.wave_pm[wv]++;
		if (wv == 3 && ((R[0x19] & 0x7f) || (R[0x1a] & 0x7f))) cov.nwave_used++;
		if (R[0x01] & 2) cov.lfo_rst++;
		if ((R[0x18] >> 4) >= 12) cov.lfo_rate_hi++;
		if ((R[0x0f] & 0x80) && ((s.active >> 7) & 1)) { cov.noise_on++; cov.noise_frq[R[0x0f] & 0x1f]++; }
		for (int c = 0; c < 8; c++)
		{
			bool act = (s.active >> c) & 1;
			if (!act) { if (have_prev && prev.fbin[c] == s.fbin[c]) cov.inactive_frozen_fb++; continue; }
			int r20 = R[0x20 + c];
			if (!(r20 & 0xc0)) cov.chan_out_off++;
			cov.rl[r20 >> 6]++;
			cov.alg[r20 & 7]++;
			cov.fb[(r20 >> 3) & 7]++;
			cov.blk[(R[0x28 + c] >> 4) & 7]++;
			cov.note[R[0x28 + c] & 15]++;
			int pms = (R[0x38 + c] >> 4) & 7, ams = R[0x38 + c] & 3;
			if (R[0x1a] & 0x7f) cov.pms[pms]++;
			if ((R[0x19] & 0x7f) && s.lfo_am) { cov.ams[ams]++; }
			for (int k = 0; k < 4; k++)
			{
				int o = c + ((k & 1) << 4) + ((k >> 1) << 3);
				if (s.egst[o] == 4 && s.att[o] >= 0x380) continue;
				cov.dt1[(R[0x40 + o] >> 4) & 7]++;
				cov.mul[R[0x40 + o] & 15]++;
				cov.dt2[R[0xc0 + o] >> 6]++;
				cov.ks[R[0x80 + o] >> 6]++;
				if ((R[0xa0 + o] & 0x80) && ams && s.lfo_am) cov.amen++;
			}
		}
		for (int o = 0; o < 32; o++)
		{
			cov.egst[s.egst[o] < 5 ? s.egst[o] : 0]++;
			if (have_prev)
			{
				int a = prev.egst[o], b = s.egst[o];
				if (a < 5 && b < 5) cov.trans[a][b]++;
				if (b == 1 && a != 1) { cov.keyon_at++; if (s.att[o] == 0) cov.keyon_instant++; cov.rate_at[s.c_eg_rate[o][1]]++; }
				if (b == 4 && a != 4) cov.keyoff++;
				if (a == 1 && b == 2) cov.at_to_dc++;
				if (a != 3 && b == 3) cov.to_su++;
				if (b < 5 && s.att[o] != prev.att[o]) cov.rate_ev[s.c_eg_rate[o][b]]++;
			}
		}
	}

	// ---------------------------------------------------------------- bus driver
	void bus_write(int a, int d) { wq.push_back({ 0, a, 0 }); wq.push_back({ 1, d, 0 }); }
	void bus_data(int d) { wq.push_back({ 1, d, 0 }); }
	void bus_reset() { wq.push_back({ 0, 0, 1 }); }
	void bus_ic_hold() { wq.push_back({ 0, 0, 2 }); }      // /IC low until bus_ic_release
	void bus_ic_release() { wq.push_back({ 0, 0, 3 }); }

	void tick_ce()
	{
		ce = 0;
		if (clks >= next_ce)
		{
			ce = 1;
			next_ce = clks + ce_period + u(ce_jitter + 1);
		}
	}

	int gap() { return (short_ok ? 0 : 8) + 1 + int(u(gap_max)); }

	void drive()
	{
		tick_ce();
		if (ic_low_left > 0) { if (--ic_low_left == 0) ic_n = 1; return; }
		if (drv == 1)
		{
			if (--stb_left == 0)
			{
				if (style == 1) we_n = 1; else { cs_n = 1; we_n = 1; }
				drv = 0;
				// README contract: >= 9 clk between bus events (data writes, /IC); address writes keep the same spacing.
				// Only the tick-landing modes use short gaps, for a few events
				gap_left = burst ? 8 : gap();
			}
			else if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
			else if (glitch && p(0.3)) { a0 = u(2); din = u(256); }
			return;
		}
		// idle bus: wiggle A0 (dout is compared for whatever A0 is), pulse /RD now and then (no side effects)
		if (p(0.2)) a0 = u(2);
		if (style != 1) { if (rd_n == 0 ? p(0.5) : p(0.05)) rd_n ^= 1; if (!rd_n) cs_n = 0; else cs_n = 1; }
		if (gap_left > 0) { gap_left--; return; }
		if (wq.empty()) return;
		if (!rd_n) { rd_n = 1; if (style != 1) cs_n = 1; return; }
		cur = wq.front();
		wq.pop_front();
		if (cur.rs == 1) { ic_n = 0; ic_low_left = 1 + u(6); gap_left = gap(); return; }
		if (cur.rs == 2) { ic_n = 0; gap_left = 1 + u(4); return; }
		if (cur.rs == 3) { ic_n = 1; gap_left = gap(); return; }
		stb_left = burst ? 1 : 1 + u(stb_len_max);
		if (glitch && stb_left > 1 && p(0.5)) { a0 = u(2); din = u(256); }
		else { a0 = cur.a0; din = cur.d; }
		cs_n = 0; we_n = 0;
		drv = 1;
		if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
	}

	void run_samples(uint64_t n) { uint64_t target = samples + n; while (samples < target) { drive(); clock(); } }
	void drain() { while (!wq.empty() || drv || gap_left || ic_low_left || !rd_n) { drive(); clock(); } }
	void drive_hold(int n) { for (int k = 0; k < n; k++) { tick_ce(); clock(); } }
	// a one-clk strobe whose end (the write) is captured by the clock() call with clks == at (bus idle)
	void land_write(int64_t at, int wa0, int wd)
	{
		while (int64_t(clks) < at - 1) drive_hold(1);
		cs_n = 0; we_n = 0; a0 = wa0; din = wd;
		tick_ce(); clock();
		cs_n = 1; we_n = 1;
	}

	// ---------------------------------------------------------------- stimulus helpers
	int rnd_op() { return int(u(32)); }
	void op_setup(int o, bool loud)
	{
		bus_write(0x40 + o, u(128));
		bus_write(0x60 + o, loud ? (p(0.6) ? u(24) : u(64)) : u(128));
		bus_write(0x80 + o, (u(4) << 6) | (p(0.2) ? 31 - u(3) : u(32)));
		bus_write(0xa0 + o, (p(0.3) ? 0x80 : 0) | u(32));
		bus_write(0xc0 + o, (u(4) << 6) | (p(0.3) ? 0 : u(32)));
		bus_write(0xe0 + o, u(256));
	}
	void chan_setup(int c, bool loud)
	{
		r20[c] = uint8_t((p(0.8) ? (1 + u(3)) << 6 : 0) | (u(8) << 3) | u(8));
		bus_write(0x20 + c, r20[c]);
		r28[c] = uint8_t(u(128));
		bus_write(0x28 + c, r28[c]);
		bus_write(0x30 + c, u(256));
		r38[c] = uint8_t((u(8) << 4) | u(4));
		bus_write(0x38 + c, r38[c]);
		for (int k = 0; k < 4; k++) op_setup(c + 8 * k, loud);
	}
	void note_on(int c) { bus_write(0x08, c | (p(0.7) ? 0x78 : int(u(16)) << 3)); }
	void note_off(int c) { bus_write(0x08, c); }
	void lfo_write()
	{
		int k = u(8);
		if (k == 0) bus_write(0x18, u(256));
		else if (k == 1) bus_write(0x19, u(128));
		else if (k == 2) bus_write(0x19, 0x80 | u(128));
		else if (k == 3) bus_write(0x1b, (u(4) << 6) | u(4));
		else if (k == 4) bus_write(0x0f, (p(0.5) ? 0x80 : 0) | u(32));
		else if (k == 5) bus_write(0x01, p(0.8) ? 0 : 2);
		else { int c = u(8); r38[c] = uint8_t((u(8) << 4) | u(4)); bus_write(0x38 + c, r38[c]); }
	}
	void chaos_write()
	{
		int a = u(256);
		if (a == 0x14 && p(0.7)) a = 0x15;
		bus_write(a, u(256));
	}
	void timer_event()
	{
		int k = u(6);
		if (k == 0) bus_write(0x10, 0xf0 + u(16));
		else if (k == 1) bus_write(0x11, u(4));
		else if (k == 2) bus_write(0x12, 0xf8 + u(8));
		else bus_write(0x14, u(256));
	}

	enum { M_MUSIC, M_CHAOS, M_QUIET, M_BURST, M_TICK, M_ENV, M_LFO, M_TIMER, M_TLAND, M_RESET };

	void segment(uint64_t max_samples)
	{
		int mode;
		uint32_t w = u(100);
		if (w < 22) mode = M_MUSIC;
		else if (w < 32) mode = M_CHAOS;
		else if (w < 37) mode = M_QUIET;
		else if (w < 44) mode = M_BURST;
		else if (w < 51) mode = M_TICK;
		else if (w < 61) mode = M_ENV;
		else if (w < 74) mode = M_LFO;
		else if (w < 86) mode = M_TIMER;
		else if (w < 95) mode = M_TLAND;
		else mode = M_RESET;
		if (!fixed && p(0.3))
		{
			static const int pers[] = { 2, 2, 3, 3, 4, 7, 10, 12, 14, 16 };
			ce_period = pers[u(10)];
			ce_jitter = p(0.3) ? u(2 * ce_period) : 0;
		}
		style = u(3);
		burst = 0;
		short_ok = (mode == M_TICK || mode == M_TLAND);
		glitch = p(0.1);
		stb_len_max = 1 + u(4);
		gap_max = 1 + u(8);
		if (style == 1) cs_n = 0;
		uint64_t len = (mode == M_QUIET) ? 4000 + u(6000) : (mode == M_RESET ? 1 : 200 + u(3000));
		len = std::min<uint64_t>(len, max_samples);
		uint64_t end = samples + len;
		if (mode == M_RESET)
		{
			int k = u(10);
			if (k == 0) { drain(); power_on(); }
			else if (k < 4)
			{
				// /IC held low with writes that must be ignored (registers, busy, CT pins, address latch), then released
				bus_ic_hold();
				for (int n = 0; n < 1 + int(u(4)); n++) chaos_write();
				if (p(0.5)) bus_write(0x1b, u(256));
				bus_ic_release();
			}
			else bus_reset();
			drain();
			return;
		}
		if (mode == M_TIMER || mode == M_TLAND)
		{
			bus_write(0x10, 0xfc + u(4));
			bus_write(0x11, u(4));
			bus_write(0x12, 0xfe + u(2));
			bus_write(0x14, (p(0.3) ? 0x80 : 0) | (u(4) << 2) | 3);
		}
		if (mode == M_MUSIC || mode == M_ENV || mode == M_LFO)
			for (int c = 0; c < 8; c++) if (p(0.5)) { chan_setup(c, true); note_on(c); }
		if (mode == M_LFO)
		{
			bus_write(0x18, p(0.3) ? 0xc0 + u(64) : u(256));
			bus_write(0x19, u(128));
			bus_write(0x19, 0x80 | u(128));
			bus_write(0x1b, u(4));
		}
		while (samples < end)
		{
			uint64_t wait;
			switch (mode)
			{
				case M_MUSIC:
				{
					int k = u(100);
					if (k < 30) note_on(u(8));
					else if (k < 50) note_off(u(8));
					else if (k < 60) { int c = u(8); r28[c] = uint8_t(u(128)); bus_write(0x28 + c, r28[c]); }
					else if (k < 66) { int c = u(8); bus_write(0x30 + c, u(256)); }
					else if (k < 74) op_setup(rnd_op(), true);
					else if (k < 80) chan_setup(u(8), true);
					else if (k < 88) lfo_write();
					else if (k < 94) { int c = u(8); r20[c] = uint8_t(u(256)); bus_write(0x20 + c, r20[c]); }
					else if (k < 97) { int c = u(8); note_off(c); note_on(c); }
					else timer_event();
					wait = p(0.5) ? u(40) : u(1500);
					break;
				}
				case M_CHAOS: chaos_write(); wait = p(0.3) ? 0 : u(200); break;
				case M_QUIET: wait = end - samples; break;
				case M_BURST:
				{
					int n = 2 + u(12);
					if (p(0.5))
					{
						// data-only writes back to back at the contract limit (one address write, then data)
						int a = u(256);
						if (a == 0x14) a = 0x15;
						bus_write(a, u(256));
						for (int k = 0; k < n; k++) bus_data(u(256));
					}
					else
						for (int k = 0; k < n; k++) chaos_write();
					burst = 1;
					wait = u(100);
					break;
				}
				case M_TICK:
				{
					// writes landing at every clk offset around a sample tick
					drain();
					burst = 0;
					while (samples < end && !(cecnt == 63)) { drive(); clock(); }
					int64_t base = int64_t(clks) + int64_t(u(2 * ce_period + 3)) - 2;
					if (base > int64_t(clks) + 1) land_write(base, 1, u(256));
					else chaos_write();
					wait = u(30);
					break;
				}
				case M_ENV:
				{
					int k = u(100);
					int o = rnd_op();
					if (k < 25) bus_write(0x80 + o, (u(4) << 6) | u(32));
					else if (k < 40) bus_write(0xa0 + o, (p(0.3) ? 0x80 : 0) | u(32));
					else if (k < 55) bus_write(0xc0 + o, (u(4) << 6) | u(32));
					else if (k < 70) bus_write(0xe0 + o, u(256));
					else if (k < 85) note_on(u(8));
					else note_off(u(8));
					wait = p(0.5) ? u(20) : u(800);
					break;
				}
				case M_LFO:
				{
					int k = u(100);
					if (k < 50) lfo_write();
					else if (k < 70) { int c = u(8); r28[c] = uint8_t(u(128)); bus_write(0x28 + c, r28[c]); bus_write(0x30 + c, u(256)); }
					else if (k < 80) { int o = rnd_op(); bus_write(0xc0 + o, (u(4) << 6) | u(32)); bus_write(0x40 + o, u(128)); }
					else if (k < 90) note_on(u(8));
					else note_off(u(8));
					wait = p(0.5) ? u(20) : u(600);
					break;
				}
				case M_TIMER:
				{
					int k = u(100);
					if (k < 50) timer_event();
					else if (k < 70) bus_write(0x14, 0x30 | (u(4) << 2) | u(4) | (p(0.3) ? 0x80 : 0));
					else if (k < 80) note_on(u(8));
					else chaos_write();
					wait = u(60);
					break;
				}
				case M_TLAND:
				{
					// writes at clk offsets -2..+2 around a timer A expiry
					drain();
					uint64_t guard = 0;
					while (samples < end && !(U(ra) && U(ca) <= 3) && guard++ < 200000) { drive(); clock(); }
					if (U(ra) && U(ca) <= 3)
					{
						int64_t eclk = int64_t(clks) + 1;   // rough; the offset is random anyway
						int64_t at = eclk + int64_t(u(5 * ce_period + 1)) - 2;
						int kind = u(3);
						int a = kind == 0 ? 0x14 : (kind == 1 ? 0x10 : 0x08);
						if (at > int64_t(clks) + 1)
						{
							land_write(at, 0, a);
							drive_hold(8);
							land_write(int64_t(clks) + 1 + u(3 * ce_period + 1), 1, a == 0x14 ? (0x30 | (u(4) << 2) | 3 | (p(0.5) ? 0x80 : 0)) : int(u(256)));
						}
					}
					wait = u(10);
					break;
				}
				default: wait = 1; break;
			}
			uint64_t t = std::min<uint64_t>(samples + wait, end);
			while (samples < t) { drive(); clock(); }
		}
		drain();
	}

	// ---------------------------------------------------------------- directed
	void wait_samples(uint64_t n) { drain(); run_samples(n); }

	void directed()
	{
		power_on();
		ce_period = 4; ce_jitter = 0; style = 0; glitch = 0; burst = 0; short_ok = 0; gap_max = 3; stb_len_max = 2;
		// every algorithm with every operator audible; every feedback value
		for (int a = 0; a < 8; a++)
		{
			for (int c = 0; c < 8; c++)
			{
				bus_write(0x20 + c, 0xc0 | (((a + c) & 7) << 3) | a);
				bus_write(0x28 + c, 0x20 + 0x10 * (c & 3) + u(12));
				bus_write(0x30 + c, u(64) << 2);
				for (int k = 0; k < 4; k++) { int o = c + 8 * k; bus_write(0x40 + o, (k << 4) | (1 + u(15))); bus_write(0x60 + o, u(20)); bus_write(0x80 + o, 0x1f); bus_write(0xa0 + o, 0); bus_write(0xc0 + o, k << 6); bus_write(0xe0 + o, 0x0f); }
				bus_write(0x08, 0x78 | c);
			}
			wait_samples(300);
			for (int c = 0; c < 8; c++) note_off(c);
			wait_samples(50);
		}
		// key codes 0..127 (including the invalid 3 / 7 / B / F), key fractions, MUL / DT1 / DT2 sweeps
		for (int kc = 0; kc < 128; kc++)
		{
			bus_write(0x28, kc); bus_write(0x30, (u(64)) << 2);
			int o = 8 * u(4);
			bus_write(0x40 + o, ((kc & 7) << 4) | (kc & 15)); bus_write(0xc0 + o, (kc & 3) << 6);
			wait_samples(3);
		}
		// LFO: every waveform, rates, depths, every PMS / AMS, LFO reset, noise waveform
		bus_write(0x19, 0x7f); bus_write(0x19, 0xff);
		for (int wvf = 0; wvf < 4; wvf++)
		{
			bus_write(0x1b, wvf);
			// channels 0 / 1: lowest note of blocks 0 / 1 with PMS 7 (the octave underflow, and the lowest step)
			for (int c = 0; c < 8; c++)
			{
				bus_write(0x38 + c, ((c < 2 ? 7 : c) << 4) | (c & 3));
				bus_write(0x28 + c, (c == 0) ? 0x00 : (c == 1 ? 0x10 : (c == 7 ? 0x7e : 0x40 + c)));
				bus_write(0x30 + c, c < 2 ? 0x00 : 0xfc);
			}
			for (int o = 0; o < 32; o++) bus_write(0xa0 + o, 0x80);
			for (int c = 0; c < 8; c++) { bus_write(0x08, 0x78 | c); }
			bus_write(0xc0, 0xc0); bus_write(0xc7, 0xc0);
			for (int r = 0; r < 4; r++) { bus_write(0x18, 0xf0 + 4 * r + wvf); wait_samples(400); }
			bus_write(0x01, 0x02); wait_samples(30); bus_write(0x01, 0x00);
		}
		// noise on channel 7 at every frequency
		bus_write(0x20 + 7, 0xc7);
		for (int f = 0; f < 32; f++) { bus_write(0x0f, 0x80 | f); bus_write(0x08, 0x7f); wait_samples(60); }
		bus_write(0x0f, 0x00);
		// envelope: instant attack (rates 62 / 63), KS, every D1L, release
		for (int r = 0; r < 32; r++)
		{
			int o = r;
			bus_write(0x80 + o, ((r & 3) << 6) | (r == 0 ? 0 : 31 - (r & 3)));
			bus_write(0xe0 + o, ((r & 15) << 4) | (r & 15));
			bus_write(0xa0 + o, r & 31); bus_write(0xc0 + o, r & 31);
		}
		for (int c = 0; c < 8; c++) note_on(c);
		wait_samples(2000);
		for (int c = 0; c < 8; c++) note_off(c);
		wait_samples(3000);
		// timers, CSM, flags, IRQ, busy reads, CT pins
		bus_write(0x10, 0xff); bus_write(0x11, 0x03); bus_write(0x12, 0xff);
		bus_write(0x14, 0x8f); wait_samples(200);
		bus_write(0x14, 0x3f); wait_samples(100);
		bus_write(0x14, 0x0c); wait_samples(100);
		bus_write(0x14, 0x30); wait_samples(10);
		bus_write(0x1b, 0x40); bus_write(0x1b, 0x80); bus_write(0x1b, 0xc0); bus_write(0x1b, 0x00);
		// timer B loaded in a clk right after a tick's chip clock (no chip clock in between): its expiries then share a
		// tick's clk, where the re-arm must use the plain period (the x16 phase only applies to the load)
		bus_write(0x12, 0xff);
		for (int rep = 0; rep < 4; rep++)
		{
			bus_write(0x14, 0x00);
			wq.push_back({ 0, 0x14, 0 });
			drain();
			while (!(cecnt == 0 && last_tick_clk + 1 >= clks - 1 && next_ce >= clks + 2)) drive_hold(1);
			land_write(int64_t(clks) + 1, 1, 0x0a);
			wait_samples(40);
		}
		bus_write(0x14, 0x30);
		// /IC with timers running; writes while /IC is low
		bus_write(0x14, 0x0f); wait_samples(5);
		bus_reset(); wait_samples(20);
		bus_write(0x14, 0x0f); wait_samples(3);
		bus_ic_hold(); bus_write(0x20, 0x07); bus_write(0x1b, 0xc0); bus_write(0x14, 0x00); bus_ic_release(); wait_samples(20);
		// long quiet stretch: the 4097-sample prepare
		wait_samples(9000);
		// power-on again without rebuilding the model: the noise waveform RAM keeps its old entries, so LFO index 0 must
		// read 0 until entry 0 is written again (the LFO ran through every index above, so entry 0 is stale)
		drain();
		power_on();
		ce_period = 4; ce_jitter = 0;
		bus_write(0x1b, 0x03); bus_write(0x19, 0x7f); bus_write(0x19, 0xff); bus_write(0x18, 0x00);
		bus_write(0x20, 0xc7); bus_write(0x28, 0x4a); bus_write(0x38, 0x73);
		for (int k = 0; k < 4; k++) { int o = 8 * k; bus_write(0x40 + o, 0x01); bus_write(0x60 + o, 0x00); bus_write(0x80 + o, 0x1f); bus_write(0xa0 + o, 0x80); }
		bus_write(0x08, 0x78);
		wait_samples(500);
		// random tail
		uint64_t end = samples + 60000;
		while (samples < end) segment(end - samples);
	}

	// ---------------------------------------------------------------- report
	std::vector<std::string> holes()
	{
		std::vector<std::string> h;
		auto need = [&](bool ok, const std::string &n) { if (!ok) h.push_back(n); };
		for (int i = 0; i < 8; i++) need(cov.alg[i] > 0, "alg" + std::to_string(i));
		for (int i = 0; i < 8; i++) need(cov.fb[i] > 0, "fb" + std::to_string(i));
		for (int i = 0; i < 8; i++) need(cov.dt1[i] > 0, "dt1_" + std::to_string(i));
		for (int i = 0; i < 4; i++) need(cov.dt2[i] > 0, "dt2_" + std::to_string(i));
		for (int i = 0; i < 16; i++) need(cov.mul[i] > 0, "mul" + std::to_string(i));
		for (int i = 0; i < 4; i++) need(cov.ks[i] > 0, "ks" + std::to_string(i));
		for (int i = 0; i < 8; i++) need(cov.blk[i] > 0, "blk" + std::to_string(i));
		for (int i = 0; i < 16; i++) need(cov.note[i] > 0, "note" + std::to_string(i));
		for (int i = 0; i < 4; i++) need(cov.wave_am[i] > 0, "wave_am" + std::to_string(i));
		for (int i = 0; i < 4; i++) need(cov.wave_pm[i] > 0, "wave_pm" + std::to_string(i));
		for (int i = 1; i < 8; i++) need(cov.pms[i] > 0, "pms" + std::to_string(i));
		for (int i = 1; i < 4; i++) need(cov.ams[i] > 0, "ams" + std::to_string(i));
		for (int i = 0; i < 4; i++) need(cov.rl[i] > 0, "rl" + std::to_string(i));
		for (int i = 0; i < 32; i++) need(cov.noise_frq[i] > 0, "noise_frq" + std::to_string(i));
		need(cov.amen > 0, "am_enable");
		need(cov.noise_on > 0, "noise_on");
		need(cov.nwave_used > 0, "noise_lfo_wave");
		need(cov.lfo_rst > 0, "lfo_reset");
		need(cov.lfo_rate_hi > 0, "lfo_rate_hi");
		need(cov.pg_under > 0, "pg_under");
		need(cov.pg_under0 > 0, "pg_under_block0");
		need(cov.pg_over1 > 0, "pg_over1");
		need(cov.pg_over2 > 0, "pg_over2");
		need(cov.pg_overmax > 0, "pg_overmax");
		need(cov.keyon_at > 0, "keyon_attack");
		need(cov.keyon_instant > 0, "keyon_instant");
		need(cov.keyoff > 0, "keyoff");
		need(cov.at_to_dc > 0, "attack_to_decay");
		need(cov.to_su > 0, "to_sustain");
		need(cov.prep_4097 > 0, "prepare_4097");
		need(cov.inactive_frozen_fb > 0, "inactive_frozen_fb");
		need(cov.chan_out_off > 0, "channel_output_off");
		need(cov.out_clamp_hi > 0, "out_clamp_hi");
		need(cov.out_clamp_lo > 0, "out_clamp_lo");
		need(cov.resets > 0, "ic_reset");
		need(cov.ic_writes > 0, "writes_while_ic_low");
		need(cov.reset_running > 0, "reset_timers_running");
		need(cov.ev_same_tick > 0, "event_in_tick_clk");
		need(cov.ev_tick_m1 > 0, "event_clk_before_tick");
		need(cov.ev_tick_p1 > 0, "event_clk_after_tick");
		need(cov.ev_busy > 0, "event_while_computing");
		need(cov.a_exp > 0, "timer_a_expiry");
		need(cov.b_exp > 0, "timer_b_expiry");
		need(cov.exp_noflag > 0, "expiry_without_enable");
		need(cov.flag_reset_a > 0, "flag_reset_a");
		need(cov.flag_reset_b > 0, "flag_reset_b");
		need(cov.irq_rise > 0 && cov.irq_fall > 0, "irq_edges");
		need(cov.csm_queue > 0, "csm_between_samples");
		need(cov.csm_after > 0, "csm_in_tick_clk");
		need(cov.exp_and_write > 0, "expiry_and_write");
		need(cov.a_stop > 0 && cov.b_stop > 0, "timer_stops");
		for (int i = 0; i < 16; i++) need(cov.b_load_ph[i] > 0, "timer_b_load_phase" + std::to_string(i));
		need(cov.busy_seen > 0, "busy_read");
		need(cov.ct_change > 0, "ct_pins");
		for (int a = 1; a < 5; a++) need(cov.egst[a] > 0, std::string("eg_") + EGN[a]);
		return h;
	}

	void report()
	{
		std::vector<std::string> h = holes();
		printf("RESULT %s: samples %" PRIu64 " clk %" PRIu64 " mismatches %" PRIu64 " | por %" PRIu64 " resets %" PRIu64 " data writes %" PRIu64
		       " | max queue %" PRIu64 " max sample computation %" PRIu64 " clk | rw_op %" PRIu64 " rw_bank_used %" PRIu64 "\n",
		       mism ? "FAIL" : "PASS", samples, clks, mism, cov.por, cov.resets, cov.wr_data, cov.max_q, cov.max_proc, cov.rw_op, cov.rw_bank_used);
		printf("COVER pg under %" PRIu64 " under0 %" PRIu64 " over1 %" PRIu64 " over2 %" PRIu64 " overmax %" PRIu64 " | timer A exp %" PRIu64 " B exp %" PRIu64
		       " csm queue %" PRIu64 " after %" PRIu64 " | keyon %" PRIu64 " instant %" PRIu64 " | noise %" PRIu64 " | prep %" PRIu64 " (4097: %" PRIu64 ")\n",
		       cov.pg_under, cov.pg_under0, cov.pg_over1, cov.pg_over2, cov.pg_overmax, cov.a_exp, cov.b_exp, cov.csm_queue, cov.csm_after,
		       cov.keyon_at, cov.keyon_instant, cov.noise_on, cov.prep_count, cov.prep_4097);
		printf("HOLES %zu:", h.size());
		for (auto &x : h) printf(" %s", x.c_str());
		printf("\n");
	}
};

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { printf("usage: %s rand <samples> <seed> [ce_period [jitter]] | directed <seed>\n", argv[0]); return 2; }
	std::string mode = argv[1];
	if (mode == "directed")
	{
		Bench b(strtoull(argv[2], nullptr, 0));
		b.directed();
		b.report();
		return b.mism ? 1 : 0;
	}
	uint64_t n = strtoull(argv[2], nullptr, 0);
	Bench b(argc > 3 ? strtoull(argv[3], nullptr, 0) : 1);
	b.power_on();
	if (argc > 4 && atoi(argv[4]) > 0) { b.fixed = 1; b.ce_period = atoi(argv[4]); b.ce_jitter = argc > 5 ? atoi(argv[5]) : 0; }
	while (b.samples < n) b.segment(n - b.samples);
	b.report();
	return b.mism ? 1 : 0;
}
