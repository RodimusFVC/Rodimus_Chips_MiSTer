// tb_ym3526.cpp -- lockstep bench: ym3526sv (Verilator model of tb_top, TYPE = TB_TYPE) against MAME's own
// ym3526_device (TB_CHIP 0) / ym3812_device (TB_CHIP 1) (verify/ref_api.*, MAME's ymopl.cpp + ymfm compiled
// unmodified). Adapted from ym2413sv/verify/tb_ym2413.cpp (ours).
// TB_CHIP (default TB_TYPE) picks the reference and the stimulus; TB_SEL is the value on the opl2 pin in the rst clks
// (the first rst clk of every reset carries !TB_SEL, so only a later rst clk can set the latch); outside rst the pin
// carries noise from its own generator (the stimulus is unchanged). TYPE 2: TB_SEL defaults to TB_CHIP (TB_SEL =
// !TB_CHIP is the control that must fail); TYPE 0 / 1: TB_SEL defaults to !TB_CHIP (the pin must be ignored).
//
//   Vtb_top rand <samples> <seed> [ce_period] [jitter]   random campaign (ce_period 0 = pick per segment)
//   Vtb_top directed <seed>                             directed sequences, then a random tail
//
// Time: the reference runs on the shim's exact clock (half chip clocks): chip clock (ce) k at time 2k, every bus event
// of a clk at 2 * (ce pulses before that clk) + 1, so events come before the ce of their own clk, and a MAME timer due
// at the same odd time fires before them (the RTL shows an expiry from the clk after its ce). Every clk the bench
// moves the reference to the clk's time, compares the bus side (dout for the current A0, /IRQ, timers with their
// remaining chip clocks, status flags, timer registers, address latch, sample count), then applies the clk's events
// (/IC, write) to the reference, then the sample tick (every 72nd ce): MAME generates the sample and the bench keeps a
// snapshot of its output and whole synthesizer state, which is compared when the RTL's sample_ce comes: output (and
// the stream divisor / float), registers, envelope counter, LFOs, noise, prepare counter, modified flag, active mask,
// CSM key-on source, every operator (phase, attenuation, state, key, key-on sources) and every channel (feedback
// pipe). Exit status 0 = no mismatch.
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

#ifndef TB_TYPE
#define TB_TYPE 0
#endif
#ifndef TB_CHIP
#define TB_CHIP TB_TYPE
#endif
#ifndef TB_SEL
#define TB_SEL ((TB_TYPE == 2) ? TB_CHIP : !TB_CHIP)
#endif
static const bool OPL2 = (TB_CHIP == 1);

#define U(n) (top->tb_top__DOT__u__DOT__##n)

static const char *EGN[5] = { "??", "AT", "DC", "SU", "RL" };
static int op_off(int op) { return op + 2 * (op / 6); }               // ymfm operator index -> register offset
static int ch_op(int c, int o) { return (c % 3) + 6 * (c / 3) + 3 * o; } // channel, 0 mod / 1 car -> operator index

struct Cov
{
	uint64_t egst[5] = {}, trans[5][5] = {}, rate[5][64] = {};
	uint64_t ws[2][4] = {}, alg[2] = {}, fb[8] = {}, ksl[2][4] = {}, am[2][2] = {}, pm[2][2] = {}, ksr[2][2] = {}, egt[2][2] = {};
	uint64_t mult[16] = {}, ar[16] = {}, dr[16] = {}, sl[16] = {}, rr[16] = {}, blk[8] = {}, tlq[8] = {}, nts[2] = {}, amd[2] = {}, pmd[2] = {};
	uint64_t rhy_samples = 0, rkey[5] = {}, rhy_act[3] = {}, rhy_alg1 = 0;
	uint64_t stale_active = 0, masked_nonquiet = 0, prep_count = 0, prep_mod = 0, prep_count_mask = 0, fb_frozen = 0;
	uint64_t keyon_at = 0, keyon_instant = 0, keyoff = 0, at_to_dc = 0, to_su = 0, prep_att[2] = {}, pm_wrap12 = 0;
	uint64_t am_wraps = 0, pm_wraps = 0;
	uint64_t wr_addr[256] = {}, wr_data = 0, wr_addronly = 0, wr_dataonly = 0, resets = 0, por = 0;
	uint64_t ev_same_tick = 0, ev_tick_m1 = 0, ev_tick_p1 = 0, ev_busy = 0, ev_rs_wr = 0, ev_rs_wr_tk = 0;
	// timers / status
	uint64_t a_exp = 0, b_exp = 0, a_load = 0, b_load_ph[16] = {}, a_stop = 0, b_stop = 0, load_running = 0;
	uint64_t flag_reset_a = 0, flag_reset_b = 0, mask_hides = 0, unmask_shows = 0, irq_reset = 0, irq_rise = 0, irq_fall = 0;
	uint64_t csm_queue = 0, csm_after = 0, csm_off_exp = 0, csm_keyon_ops = 0, exp_and_write = 0, exp_and_tick = 0;
	uint64_t reset_running = 0, status_seen[256] = {}, dout_a1 = 0, a_period_min = 0, a_period_max = 0;
	int32_t out_min = 0, out_max = 0;
	uint64_t clamp_hi = 0, clamp_lo = 0, fexp[2][8] = {}, b_period_max = 0;
	uint64_t max_q = 0, max_proc = 0;
	uint64_t rw_op = 0, rw_ch = 0, rw_bank_used = 0, rw_bank_idle = 0;   // same-address read + write in one clk
};

struct Snap
{
	int32_t out, mx;
	float f;
	uint64_t clk;
	uint64_t writes;
	bool rs_before;      // a /IC came between the previous tick and this one
	ym_ref_state s;
};

class Bench
{
public:
	Vtb_top *top;
	ym_ref *ref = nullptr;
	std::mt19937_64 rng;
	uint32_t clock_hz = 3000000;
	Cov cov;

	// pins
	int cs_n = 1, we_n = 1, rd_n = 1, a0 = 0, din = 0, ic_n = 1, ce = 0, rst = 0;
	// opl2 pin: own noise generator (never the stimulus rng), rst clk count of the current reset
	uint64_t sel_lfsr = 0x2545f4914f6cdd1dull, sel_noise_clks = 0, sel_resets = 0, sel_wse_on = 0, sel_wf_writes = 0;
	int sel_rst_clk = 0;
	// mirror of the RTL's capture registers
	int stb_prev = 0, ic_prev = 1, cecnt = 0, a0_h = 0, d_h = 0;
	int64_t nce = 0;
	uint64_t clks = 0, samples = 0, ticks = 0, mism = 0, last_tick_clk = 0, last_ev_clk = ~0ull;
	std::deque<Snap> snaps;
	int last_fb1[9] = {};
	ym_ref_state prev{};
	bool have_prev = false;
	uint64_t writes_since_sample = 0;
	bool reset_pending = false;
	bool pending_addr = false, last_was_data = false;
	int fixed = 0;
	bool stop1 = getenv("YM_STOP1") != nullptr;
	ym_ref_bus_state pb{};
	bool have_pb = false;

	// ce generator
	int ce_period = 3, ce_jitter = 0;
	uint64_t next_ce = 0;
	// bus driver
	struct W { int a0, d, rs; };
	std::deque<W> wq;
	int drv = 0, stb_left = 0, gap_left = 0, stb_len_max = 3, gap_max = 4, style = 0, glitch = 0, burst = 0, short_ok = 0;
	W cur{};
	uint64_t proc_start = 0;
	bool in_proc = false;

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

	// ---------------------------------------------------------------- power-on
	void power_on()
	{
		clock_hz = p(0.5) ? 3000000 : (p(0.5) ? 3579545 : 4000000);
		rst = 1; cs_n = 1; we_n = 1; rd_n = 1; ic_n = 1; ce = 0;
		for (int k = 0; k < 3 + int(u(3)); k++) clock();
		rst = 0;
		if (ref) ym_ref_destroy(ref);
		ref = ym_ref_create(TB_CHIP, clock_hz);
		snaps.clear();
		for (int c = 0; c < 9; c++) last_fb1[c] = 0;
		have_prev = false;
		have_pb = false;
		reset_pending = false;
		pending_addr = false;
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
		if (rst)
		{
			sel_rst_clk++;
			if (sel_rst_clk == 1) sel_resets++;
			top->opl2 = (sel_rst_clk == 1) ? !(TB_SEL) : (TB_SEL);
		}
		else
		{
			sel_rst_clk = 0;
			sel_lfsr ^= sel_lfsr << 13; sel_lfsr ^= sel_lfsr >> 7; sel_lfsr ^= sel_lfsr << 17;
			top->opl2 = sel_lfsr & 1;
			sel_noise_clks += sel_lfsr & 1;
		}
		top->clk = 0;
		top->eval();
		int stb_now = (!cs_n && !we_n) ? 1 : 0;
		// MLAB no_rw_check: a read in the clk of a write to the same address returns undefined data
		if (U(op_we) && U(op_wa) == U(op_ra)) cov.rw_op++;
		if (U(ch_we) && U(ch_wa) == U(ch_ra)) cov.rw_ch++;
		if (U(bk_we) && U(bk_a) == U(op_ra)) { if (U(st) == 0) cov.rw_bank_idle++; else cov.rw_bank_used++; }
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
			int rs = (ic_prev && !ic_n) ? 1 : 0;
			int wr = (stb_prev && !stb_now) ? 1 : 0;
			int tk = (ce && cecnt == 71) ? 1 : 0;
			int ex = 0;
			if (ce && U(ra) && U(ca) == 1 && !rs) ex = 1;   // (coverage only: the RTL's timer A expiry in this clk)
			if (rs)
			{
				if (U(ra) || U(rb)) cov.reset_running++;
				ym_ref_reset(ref);
				reset_pending = true;
				cov.resets++;
			}
			if (wr)
			{
				ym_ref_write(ref, a0_h, d_h);
				if (a0_h == 0) { if (pending_addr) cov.wr_addronly++; pending_addr = true; }
				else
				{
					ym_ref_bus_state b;
					ym_ref_get_bus(ref, &b);
					cov.wr_addr[b.address]++; cov.wr_data++;
					if (b.address == 0x01 && (d_h & 0x20)) sel_wse_on++;
					if (b.address >= 0xe0 && b.address <= 0xf5) sel_wf_writes++;
					if (!pending_addr) cov.wr_dataonly++;
					pending_addr = false;
					writes_since_sample++;
					if (ex) cov.exp_and_write++;
				}
			}
			if (rs || (wr && a0_h))
			{
				if (tk) cov.ev_same_tick++;
				if (rs && wr) { cov.ev_rs_wr++; if (tk) cov.ev_rs_wr_tk++; }
				if (clks == last_tick_clk + 1) cov.ev_tick_p1++;
				if (U(st) != 0) cov.ev_busy++;
				last_ev_clk = clks;
			}
			if (ex && tk) cov.exp_and_tick++;
			// queue entries with a timer A expiry: alone (CSM applied between samples) or with a tick (after the sample)
			if (U(pop) && ((U(qhead) >> 17) & 1))
			{
				int csm_on = U(r08) >> 1;
				if ((U(qhead) >> 16) & 1) { if (csm_on) cov.csm_after++; } else if (csm_on) cov.csm_queue++; else cov.csm_off_exp++;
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
					ym_ref_sample(ref, &sn.out, &sn.mx, &sn.f);
					ym_ref_get_state(ref, &sn.s);
					sn.clk = clks;
					sn.writes = writes_since_sample;
					sn.rs_before = reset_pending;
					writes_since_sample = 0;
					reset_pending = false;
					snaps.push_back(sn);
				}
				cecnt = (cecnt == 71) ? 0 : cecnt + 1;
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
		if (st == 11)   // S_FIN: the 16-bit clamp
		{
			int acc = sx(U(acc), 18);
			if (acc > 32767) cov.clamp_hi++;
			if (acc < -32768) cov.clamp_lo++;
		}
		if (st == 1 && !in_proc) { in_proc = true; proc_start = clks; }
		if (top->sample_ce)
		{
			if (in_proc) { uint64_t d = clks - proc_start; if (d > cov.max_proc) cov.max_proc = d; in_proc = false; }
			on_sample();
		}
	}

	// ---------------------------------------------------------------- bus side, every clk
	void bus_compare(int64_t tc)
	{
		ym_ref_bus_state b;
		ym_ref_get_bus(ref, &b);
		uint8_t exp_d = ym_ref_read(ref, a0);
		if (top->dout != exp_d) fail("dout (A0 %d) %02x vs %02x", a0, top->dout, exp_d);
		if (a0 == 0) cov.status_seen[exp_d]++; else cov.dout_a1++;
		if ((top->irq_n ? 0 : 1) != b.irq_line || b.irq_line != b.irq_state) fail("irq_n %d vs line %d state %d", top->irq_n, b.irq_line, b.irq_state);
		if (U(r02) != b.r02 || U(r03) != b.r03 || U(r04) != b.r04) fail("timer regs %02x %02x %02x vs %02x %02x %02x", U(r02), U(r03), U(r04), b.r02, b.r03, b.r04);
		if (U(addr) != b.address) fail("address %02x vs %02x", U(addr), b.address);
		if (U(tclk) != (b.total_clocks & 15)) fail("sample count %d vs %d", U(tclk), b.total_clocks & 15);
		if (U(fa) != ((b.status >> 6) & 1) || U(fb) != ((b.status >> 5) & 1) || ((b.status >> 7) & 1) != b.irq_state || (b.status & 0x1f))
			fail("flags A %d B %d vs status %02x", U(fa), U(fb), b.status);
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
			int pa = (pb.status >> 6) & 1, na = (b.status >> 6) & 1, pbf = (pb.status >> 5) & 1, nbf = (b.status >> 5) & 1;
			// expiries: the timer was re-armed (expiry time moved on while running)
			if (pb.timer_running[0] && b.timer_running[0] && b.tmr_exp[0] != pb.tmr_exp[0] && b.tmr_exp[0] > pb.tmr_exp[0] && pb.tmr_exp[0] <= tc)
			{
				cov.a_exp++;
				int64_t per = (b.tmr_exp[0] - pb.tmr_exp[0]) / 2;
				if (!cov.a_period_min || uint64_t(per) < cov.a_period_min) cov.a_period_min = per;
				if (uint64_t(per) > cov.a_period_max) cov.a_period_max = per;
				if (!(pb.r04 & 0x40) && (b.status & 0x40) == 0) {}
			}
			if (pb.timer_running[1] && b.timer_running[1] && b.tmr_exp[1] > pb.tmr_exp[1] && pb.tmr_exp[1] <= tc)
			{
				cov.b_exp++;
				uint64_t per = (b.tmr_exp[1] - pb.tmr_exp[1]) / 2;
				if (per > cov.b_period_max) cov.b_period_max = per;
			}
			if (!pb.timer_running[0] && b.timer_running[0]) cov.a_load++;
			if (!pb.timer_running[1] && b.timer_running[1]) cov.b_load_ph[pb.total_clocks & 15]++;
			if (pb.timer_running[0] && !b.timer_running[0] && b.r04 == pb.r04 + 0) {}
			if (pb.timer_running[0] && !b.timer_running[0]) cov.a_stop++;
			if (pb.timer_running[1] && !b.timer_running[1]) cov.b_stop++;
			if (pa && !na && !(b.r04 & 0x80)) cov.flag_reset_a++;
			if (pbf && !nbf && !(b.r04 & 0x80)) cov.flag_reset_b++;
			if ((pb.status & 0x60) && !(b.status & 0x60) && (b.r04 & 0x80) && !(pb.r04 & 0x80 && pb.r04 == b.r04)) cov.irq_reset++;
			if (!pb.irq_state && b.irq_state) cov.irq_rise++;
			if (pb.irq_state && !b.irq_state) cov.irq_fall++;
			int pvis = (pb.status & 0x60 & ~(pb.r04 & 0x60)), nvis = (b.status & 0x60 & ~(b.r04 & 0x60));
			// a flag set while its mask is on (stays hidden); a mask write cannot hide a set flag (it also resets it)
			if (!(pb.status & 0x40) && (b.status & 0x40) && (b.r04 & 0x40)) cov.mask_hides++;
			if (!(pb.status & 0x20) && (b.status & 0x20) && (b.r04 & 0x20)) cov.mask_hides++;
			if ((b.status & 0x60) == (pb.status & 0x60) && (pb.status & 0x60) && !pvis && nvis) cov.unmask_shows++;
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

	static int sx(uint32_t v, int bits) { int s = 32 - bits; return int32_t(v << s) >> s; }

	void compare(const Snap &sn)
	{
		const ym_ref_state &s = sn.s;
		if (sn.rs_before) for (int c = 0; c < 9; c++) last_fb1[c] = 0;
		int16_t o = int16_t(top->snd);
		if (o != sn.out) fail("output %d vs %d", o, sn.out);
		if (sn.mx != 32768) fail("stream divisor %d", sn.mx);
		if (sn.f != float(double(o) / 32768.0)) fail("stream float");
		// registers
		if (OPL2 && U(wse) != ((s.regs[1] >> 5) & 1)) fail("reg 01 WSE %d vs %02x", U(wse), s.regs[1]);
		if (U(r08) != (s.regs[8] >> 6)) fail("reg 08 %d vs %02x", U(r08), s.regs[8]);
		if (U(rbd) != s.regs[0xbd]) fail("reg bd %02x vs %02x", U(rbd), s.regs[0xbd]);
		for (int c = 0; c < 9; c++)
		{
			if (U(ra0)[c] != s.regs[0xa0 + c]) fail("reg %02x", 0xa0 + c);
			if (U(rb0)[c] != (s.regs[0xb0 + c] & 0x3f)) fail("reg %02x %02x vs %02x", 0xb0 + c, U(rb0)[c], s.regs[0xb0 + c]);
			if (U(rc0)[c] != (s.regs[0xc0 + c] & 0x0f)) fail("reg %02x %02x vs %02x", 0xc0 + c, U(rc0)[c], s.regs[0xc0 + c]);
		}
		for (int op = 0; op < 18; op++)
		{
			int of = op_off(op);
			int v20 = (U(f20) >> of) & 1 ? 0 : U(m20)[of];
			int v40 = (U(f40) >> of) & 1 ? 0 : U(m40)[of];
			int v60 = (U(f60) >> of) & 1 ? 0 : U(m60)[of];
			int v80 = (U(f80) >> of) & 1 ? 0 : U(m80)[of];
			if (v20 != s.regs[0x20 + of] || v40 != s.regs[0x40 + of] || v60 != s.regs[0x60 + of] || v80 != s.regs[0x80 + of])
				fail("op regs offset %02x: %02x %02x %02x %02x vs %02x %02x %02x %02x", of, v20, v40, v60, v80,
				     s.regs[0x20 + of], s.regs[0x40 + of], s.regs[0x60 + of], s.regs[0x80 + of]);
			if (OPL2)
			{
				int ve0 = (U(fe0) >> of) & 1 ? 0 : U(me0)[of];
				if (ve0 != (s.regs[0xe0 + of] & 3)) fail("reg %02x %d vs %02x", 0xe0 + of, ve0, s.regs[0xe0 + of]);
			}
		}
		// engine
		if ((s.env_counter & 3) != 0 || U(egcnt) != ((s.env_counter >> 2) & 0x3fff)) fail("env counter %x vs %x", U(egcnt), s.env_counter);
		if (U(lfsr) != (s.noise & 0xffffff)) fail("noise %06x vs %06x", U(lfsr), s.noise & 0xffffff);
		if (U(amc) != s.am_counter) fail("am counter %d vs %d", U(amc), s.am_counter);
		if (U(pmc) != (s.pm_counter & 0x1fff)) fail("pm counter");
		if (U(lfo_am) != s.lfo_am) fail("lfo am %d vs %d", U(lfo_am), s.lfo_am);
		if (U(modified) != (s.modified ? 1 : 0) || (s.modified != 0 && s.modified != 0x1ff)) fail("modified %d vs %x", U(modified), s.modified);
		if (U(pcount) != s.prepare_count) fail("prepare count %d vs %d", U(pcount), s.prepare_count);
		if (U(active) != s.active) fail("active %03x vs %03x", U(active), s.active);
		if (s.clock_prescale != 4 || s.irq_mask != 0x60) fail("prescale / irq mask");
		int csm = (s.live[0] >> 2) & 1;
		if (U(csm_pend) != csm) fail("CSM source %d vs %d", U(csm_pend), csm);
		// operators
		uint32_t opflag = U(opflag);
		int rhy = (s.regs[0xbd] >> 5) & 1;
		for (int op = 0; op < 18; op++)
		{
			int of = op_off(op);
			uint64_t w = U(opmem)[of];
			bool fl = (opflag >> of) & 1;
			uint32_t ph = fl ? 0 : uint32_t(w >> 13) & 0xfffff;
			uint32_t att = fl ? 0x3ff : uint32_t(w >> 3) & 0x3ff;
			uint32_t eg = fl ? 4 : (uint32_t(w >> 1) & 3) + 1;
			uint32_t key = fl ? 0 : uint32_t(w) & 1;
			if (ph != (s.phase[op] & 0xfffff) || att != s.att[op] || eg != s.egst[op] || key != s.key[op])
				fail("op %d: phase %05x att %03x st %s key %d vs %05x %03x %s %d", op, ph, att, EGN[eg % 5], key,
				     s.phase[op] & 0xfffff, s.att[op], EGN[s.egst[op] % 5], s.key[op]);
			int ch = (op % 3) + 3 * (op / 6);
			int nk = (s.regs[0xb0 + ch] >> 5) & 1;
			int rk = 0;
			if (s.regs[0xbd] & 0x20)
			{
				switch (op)
				{
					case 12: case 15: rk = (s.regs[0xbd] >> 4) & 1; break;
					case 13: rk = s.regs[0xbd] & 1; break;
					case 16: rk = (s.regs[0xbd] >> 3) & 1; break;
					case 14: rk = (s.regs[0xbd] >> 2) & 1; break;
					case 17: rk = (s.regs[0xbd] >> 1) & 1; break;
				}
			}
			if (s.live[op] != (nk | (rk << 1) | (csm << 2))) fail("op %d key-on sources %x vs registers %x", op, s.live[op], nk | (rk << 1) | (csm << 2));
			if (s.ssginv[op]) fail("ssg inverted");
		}
		// channels
		uint32_t chflag = U(chflag);
		for (int c = 0; c < 9; c++)
		{
			uint32_t w = U(chmem)[c];
			int fb1 = (chflag >> c) & 1 ? 0 : sx(w >> 14, 14);
			int fbin = (chflag >> c) & 1 ? 0 : sx(w & 0x3fff, 14);
			if (fb1 != s.fb1[c] || fbin != s.fbin[c] || last_fb1[c] != s.fb0[c])
				fail("ch %d feedback %d %d %d vs %d %d %d", c, last_fb1[c], fb1, fbin, s.fb0[c], s.fb1[c], s.fbin[c]);
			last_fb1[c] = fb1;
		}
		coverage(s, rhy, o, sn.writes);
		prev = s;
		have_prev = true;
	}

	// ---------------------------------------------------------------- coverage (from the reference state)
	void coverage(const ym_ref_state &s, int rhy, int o, uint64_t writes)
	{
		cov.out_min = std::min(cov.out_min, o); cov.out_max = std::max(cov.out_max, o);
		{
			// YM3014 exponent class of the output (MAME roundtrip_fp): 1..7 by the top magnitude bit
			int sc = (o < 0) ? ~o : o, e = 1;
			for (int b = 14; b >= 9; b--) if ((sc >> b) & 1) { e = b - 7; break; }
			cov.fexp[o < 0][e]++;
		}
		if (rhy) cov.rhy_samples++;
		if (rhy && (s.regs[0xc6] & 1)) cov.rhy_alg1++;
		cov.nts[(s.regs[8] >> 6) & 1]++;
		cov.amd[s.regs[0xbd] >> 7]++;
		cov.pmd[(s.regs[0xbd] >> 6) & 1]++;
		if (have_prev)
		{
			if (s.am_counter < prev.am_counter) cov.am_wraps++;
			if ((s.pm_counter & 0x1fff) < (prev.pm_counter & 0x1fff)) cov.pm_wraps++;
			if (s.prepare_count == 0 && prev.modified == 0 && writes == 0) cov.prep_count++;
			if (s.prepare_count == 0 && prev.modified == 0 && writes == 0 && s.active != prev.active) cov.prep_count_mask++;
			if (s.prepare_count == 0 && writes) cov.prep_mod++;
			// CSM key-on processed in this sample's prepare: key on with no normal / rhythm source
			for (int op = 0; op < 18; op++) if (!prev.key[op] && s.key[op] && (s.live[op] & 3) == 0) cov.csm_keyon_ops++;
		}
		for (int c = 0; c < 9; c++)
		{
			int o0 = ch_op(c, 0), o1 = ch_op(c, 1);
			bool quiet = s.egst[o0] == 4 && s.egst[o1] == 4 && s.att[o0] >= 0x380 && s.att[o1] >= 0x380;
			bool act = (s.active >> c) & 1;
			if (act && quiet) cov.stale_active++;
			if (have_prev && s.prepare_count == 0 && prev.egst[o0] == 4 && prev.egst[o1] == 4 && prev.key[o0] == 0 && prev.key[o1] == 0 &&
			    std::max(prev.att[o0], prev.att[o1]) == 0x37f) cov.prep_att[0]++;
			if (have_prev && s.prepare_count == 0 && prev.egst[o0] == 4 && prev.egst[o1] == 4 && prev.key[o0] == 0 && prev.key[o1] == 0 &&
			    std::min(prev.att[o0], prev.att[o1]) == 0x380) cov.prep_att[1]++;
			if (!act && !quiet) cov.masked_nonquiet++;
			if (!act && s.fbin[c] != 0) cov.fb_frozen++;
			if (rhy && c >= 6 && act) cov.rhy_act[c - 6]++;
			if (s.key[o0] || s.key[o1])
			{
				cov.alg[s.regs[0xc0 + c] & 1]++;
				cov.fb[(s.regs[0xc0 + c] >> 1) & 7]++;
				cov.blk[(s.regs[0xb0 + c] >> 2) & 7]++;
				// PM: fnum + delta wraps above 12 bits
				int fnum = s.regs[0xa0 + c] | ((s.regs[0xb0 + c] & 3) << 8);
				if (fnum >= 0x3f2 && (s.regs[0x20 + op_off(o0)] & 0x40) && (s.regs[0xbd] & 0x40)) cov.pm_wrap12++;
			}
		}
		for (int op = 0; op < 18; op++)
		{
			int of = op_off(op), sl = (op / 3) & 1;   // slot: 0 modulator, 1 carrier
			int st = s.egst[op] % 5;
			cov.egst[st]++;
			if (have_prev)
			{
				int ps = prev.egst[op] % 5;
				cov.trans[ps][st]++;
				if (ps == 4 && st == 1) cov.keyon_at++;
				if (ps == 4 && (st == 2 || st == 3) && !prev.key[op] && s.key[op]) cov.keyon_instant++;
				if (ps == 1 && st == 2) cov.at_to_dc++;
				if ((ps == 1 || ps == 2) && st == 3) cov.to_su++;
				if (ps != 4 && st == 4) cov.keyoff++;
				if (rhy && op >= 12 && !prev.key[op] && s.key[op] && (s.live[op] & 2))
				{
					static const int map[18] = { 0,0,0,0,0,0,0,0,0,0,0,0, 0,4,2,0,1,3 };   // BD, SD, TOM, TC, HH
					cov.rkey[map[op]]++;
				}
			}
			if (!(st == 4 && s.att[op] == 0x3ff)) cov.rate[st][s.c_eg_rate[op][st]]++;
			if (!s.key[op]) continue;
			int r20 = s.regs[0x20 + of], r40 = s.regs[0x40 + of], r60 = s.regs[0x60 + of], r80 = s.regs[0x80 + of];
			cov.ws[sl][s.c_waveform[op] & 3]++;
			cov.am[sl][r20 >> 7]++;
			cov.pm[sl][(r20 >> 6) & 1]++;
			cov.egt[sl][(r20 >> 5) & 1]++;
			cov.ksr[sl][(r20 >> 4) & 1]++;
			cov.mult[r20 & 15]++;
			cov.ksl[sl][r40 >> 6]++;
			cov.tlq[(r40 & 63) >> 3]++;
			cov.ar[r60 >> 4]++;
			cov.dr[r60 & 15]++;
			cov.sl[r80 >> 4]++;
			cov.rr[r80 & 15]++;
		}
	}

	// ---------------------------------------------------------------- drivers
	void bus_write(int a, int d) { wq.push_back({ 0, a, 0 }); wq.push_back({ 1, d, 0 }); }
	void bus_addr(int a) { wq.push_back({ 0, a, 0 }); }
	void bus_data(int d) { wq.push_back({ 1, d, 0 }); }
	void bus_reset() { wq.push_back({ 0, 0, 1 }); }

	void tick_ce()
	{
		ce = 0;
		if (clks >= next_ce)
		{
			ce = 1;
			next_ce = clks + ce_period + u(ce_jitter + 1);
		}
	}

	void drive()
	{
		tick_ce();
		if (ic_n == 0) { if (p(0.5)) ic_n = 1; return; }
		if (drv == 1)
		{
			if (--stb_left == 0)
			{
				if (style == 1) we_n = 1; else { cs_n = 1; we_n = 1; }
				drv = 0;
				// README contract: >= 9 clk between bus events (data writes, /IC); at clk / ce <= 3 the computation leaves
				// few idle clk per sample, so the sustained rate is kept lower there. Address writes do not enter the queue
				// but keep the same spacing here. Only the tick-landing mode uses short gaps, for a few events
				gap_left = burst ? 8 : ((ce_period <= 3) ? 20 : (short_ok ? 0 : 7)) + 1 + u(gap_max);
			}
			else if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
			else if (glitch && p(0.3)) { a0 = u(2); din = u(256); }
			return;
		}
		// idle bus: wiggle A0 (dout is compared for whatever A0 is), pulse /RD now and then (no side effects)
		if (p(0.2)) a0 = u(2);
		if (style != 1) { if (rd_n == 0 ? p(0.5) : p(0.05)) rd_n ^= 1; if (!rd_n) cs_n = 0; else if (style != 1) cs_n = 1; }
		if (gap_left > 0) { gap_left--; return; }
		if (wq.empty()) return;
		if (!rd_n) { rd_n = 1; if (style != 1) cs_n = 1; return; }
		cur = wq.front();
		wq.pop_front();
		if (cur.rs) { ic_n = 0; gap_left = ((ce_period <= 3) ? 20 : (short_ok ? 0 : 7)) + 1 + u(gap_max); return; }
		stb_left = burst ? 1 : 1 + u(stb_len_max);
		if (glitch && stb_left > 1 && p(0.5)) { a0 = u(2); din = u(256); }
		else { a0 = cur.a0; din = cur.d; }
		cs_n = 0; we_n = 0;
		drv = 1;
		if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
	}

	void run_samples(uint64_t n) { uint64_t target = samples + n; while (samples < target) { drive(); clock(); } }
	void drain() { while (!wq.empty() || drv || gap_left || !rd_n) { drive(); clock(); } }
	void drive_hold(int n) { for (int k = 0; k < n; k++) { tick_ce(); clock(); } }
	// a one-clk strobe whose end (the write) is captured by the clock() call with clks == at (bus idle)
	void land_write(int64_t at, int wa0, int wd)
	{
		while (int64_t(clks) < at - 1) drive_hold(1);
		cs_n = 0; we_n = 0; a0 = wa0; din = wd;
		drive_hold(1);
		cs_n = 1; we_n = 1;
		drive_hold(1);
	}

	// ---------------------------------------------------------------- stimulus
	uint8_t rb0[9] = {}, rbd = 0;

	void op_setup(int op, bool loud)
	{
		int of = op_off(op);
		bus_write(0x20 + of, u(256));
		bus_write(0x40 + of, loud ? (u(4) << 6 | u(24)) : u(256));
		bus_write(0x60 + of, (p(0.15) ? 0xf0 : (u(16) << 4)) | u(16));
		bus_write(0x80 + of, u(256));
		if (OPL2 || p(0.2)) bus_write(0xe0 + of, u(256));
	}
	void chan_setup(int c, bool loud)
	{
		op_setup(ch_op(c, 0), loud && p(0.5));
		op_setup(ch_op(c, 1), loud);
		bus_write(0xc0 + c, u(256));
	}
	void note_on(int c)
	{
		if (p(0.4)) chan_setup(c, p(0.7));
		bus_write(0xa0 + c, u(256));
		rb0[c] = 0x20 | u(32);
		bus_write(0xb0 + c, rb0[c] | (p(0.1) ? 0xc0 : 0));
	}
	void note_off(int c) { rb0[c] &= ~0x20; bus_write(0xb0 + c, rb0[c]); }
	void glob_write()
	{
		int k = u(6);
		if (k == 0) bus_write(0x08, u(256));
		else if (k == 1) { rbd = (rbd & 0x3f) | (u(4) << 6); bus_write(0xbd, rbd); }
		else if (k == 2 && OPL2) bus_write(0x01, p(0.7) ? 0x20 : u(256));
		else if (k == 3) bus_write(0x01, u(256));
		else bus_write(0xbd, rbd = u(256));
	}
	void rhythm_event()
	{
		int k = u(6);
		if (k == 0) { rbd = (rbd & 0xc0) | (p(0.8) ? (0x20 | u(32)) : u(32)); bus_write(0xbd, rbd); }
		else if (k == 1) { rbd = (rbd & 0xc0) | 0x20 | ((rbd & 0x1f) ^ (1 << u(5))); bus_write(0xbd, rbd); }
		else if (k == 2) { int c = 6 + u(3); chan_setup(c, true); }
		else if (k == 3) { int c = 6 + u(3); bus_write(0xa0 + c, u(256)); bus_write(0xb0 + c, u(32)); }
		else if (k == 4) { rbd = (rbd & 0xc0) | 0x20; bus_write(0xbd, rbd); rbd |= u(32); bus_write(0xbd, rbd); }
		else { rbd = (rbd & 0xc0) | 0x20 | u(32); bus_write(0xbd, rbd); }
	}
	void chaos_write()
	{
		int k = u(100);
		if (k < 80) bus_write(u(256), u(256));
		else if (k < 85) bus_write(0x20 + u(0xe0), u(256));
		else if (k < 92) bus_addr(u(256));
		else bus_data(u(256));
	}
	void timer_event()
	{
		int k = u(100);
		if (k < 15) bus_write(0x02, p(0.6) ? 0xf0 + u(16) : u(256));
		else if (k < 30) bus_write(0x03, p(0.6) ? 0xf8 + u(8) : u(256));
		else if (k < 80)
		{
			int v;
			int m = u(10);
			if (m < 4) v = u(4);                                  // loads only
			else if (m < 6) v = (u(4) << 5) | u(4);              // resets / masks + loads
			else if (m < 7) v = 0x80 | u(128);                    // IRQ reset
			else v = u(256);
			bus_write(0x04, v);
		}
		else if (k < 90) bus_write(0x08, (p(0.5) ? 0x80 : 0) | (p(0.5) ? 0x40 : 0) | u(64));
		else bus_addr(0x04);
	}
	void env_event()
	{
		int c = u(9);
		if (p(0.5))
		{
			for (int o = 0; o < 2; o++)
			{
				int of = op_off(ch_op(c, o));
				int ar = p(0.2) ? 15 : (p(0.1) ? 0 : u(16));
				bus_write(0x20 + of, (p(0.5) ? 0x20 : 0) | (p(0.5) ? 0x10 : 0) | u(16) | (p(0.2) ? 0x80 : 0) | (p(0.2) ? 0x40 : 0));
				bus_write(0x40 + of, u(256));
				bus_write(0x60 + of, ar << 4 | u(16));
				bus_write(0x80 + of, (p(0.3) ? 15 : u(16)) << 4 | u(16));
			}
			bus_write(0xc0 + c, u(16));
		}
		if (rb0[c] & 0x20) note_off(c); else note_on(c);
	}

	enum { M_MUSIC, M_CHAOS, M_QUIET, M_BURST, M_TICK, M_ENV, M_RHY, M_TIMER, M_TLAND, M_RESET };

	void segment(uint64_t max_samples)
	{
		int mode;
		uint32_t w = u(100);
		if (w < 24) mode = M_MUSIC;
		else if (w < 36) mode = M_CHAOS;
		else if (w < 42) mode = M_QUIET;
		else if (w < 50) mode = M_BURST;
		else if (w < 58) mode = M_TICK;
		else if (w < 68) mode = M_ENV;
		else if (w < 78) mode = M_RHY;
		else if (w < 89) mode = M_TIMER;
		else if (w < 97) mode = M_TLAND;
		else mode = M_RESET;
		if (!fixed && p(0.3))
		{
			static const int pers[] = { 2, 2, 3, 3, 4, 7, 10, 12, 16 };
			ce_period = pers[u(9)];
			ce_jitter = p(0.3) ? u(3 * ce_period) : 0;
		}
		style = u(3);
		burst = 0;
		short_ok = (mode == M_TICK || mode == M_TLAND);
		glitch = p(0.1);
		stb_len_max = 1 + u(4);
		gap_max = 1 + u(8);
		if (style == 1) cs_n = 0;
		uint64_t len = 0, end;
		switch (mode)
		{
			case M_QUIET: len = 4000 + u(16000); break;
			case M_RESET: len = 1; break;
			default: len = 200 + u(4000); break;
		}
		len = std::min<uint64_t>(len, max_samples);
		end = samples + len;
		if (mode == M_RESET)
		{
			if (p(0.15)) { drain(); power_on(); }
			else { bus_reset(); for (int c = 0; c < 9; c++) rb0[c] = 0; rbd = 0; }
			drain();
			return;
		}
		if (mode == M_TIMER || mode == M_TLAND)
		{
			// keep the timers short and running for this segment
			bus_write(0x02, 0xf8 + u(8));
			bus_write(0x03, 0xfc + u(4));
			bus_write(0x04, p(0.3) ? (u(4) << 5) | 3 : 3);
			if (p(0.4)) bus_write(0x08, 0x80 | (u(2) << 6));
		}
		while (samples < end)
		{
			uint64_t wait;
			switch (mode)
			{
				case M_MUSIC:
				{
					int k = u(100);
					if (k < 35) note_on(u(9));
					else if (k < 60) note_off(u(9));
					else if (k < 68) { int c = u(9); bus_write(0xa0 + c, u(256)); }
					else if (k < 76) op_setup(u(18), true);
					else if (k < 84) rhythm_event();
					else if (k < 89) glob_write();
					else if (k < 94) { int c = u(9); bus_write(0xc0 + c, u(256)); }
					else if (k < 97) { int c = u(9); note_off(c); note_on(c); }
					else timer_event();
					wait = p(0.5) ? u(40) : u(1500);
					break;
				}
				case M_CHAOS: chaos_write(); wait = p(0.3) ? 0 : u(200); break;
				case M_QUIET: wait = end - samples; break;
				case M_BURST:
				{
					int n = (ce_period <= 3) ? 1 + u(2) : 2 + u(7);
					if (ce_period > 3 && p(0.5))
					{
						drain();
						while (samples < end && !(cecnt == 71 && next_ce >= clks && next_ce - clks <= 1)) { drive(); clock(); }
					}
					for (int k = 0; k < n; k++) chaos_write();
					burst = 1;
					wait = (ce_period <= 3) ? 2 + u(100) : u(100);
					break;
				}
				case M_TICK:
				{
					drain();
					stb_len_max = 1;
					gap_max = 1;
					uint64_t dd = u(6);
					while (samples < end)
					{
						if (cecnt == 71 && next_ce >= clks && next_ce - clks <= dd) break;
						drive(); clock();
					}
					if (p(0.5)) note_on(u(9)); else if (p(0.5)) timer_event(); else chaos_write();
					wait = u(20);
					break;
				}
				case M_TIMER:
				{
					int k = u(100);
					if (k < 50) timer_event();
					else if (k < 65) note_on(u(9));
					else if (k < 75) note_off(u(9));
					else if (k < 85) bus_write(0x08, p(0.6) ? 0x80 : u(256));
					else rhythm_event();
					wait = p(0.5) ? u(20) : u(300);
					break;
				}
				case M_TLAND:
				{
					// a write landing on (or around) the clk of a timer expiry
					drain();
					stb_len_max = 1;
					gap_max = 1;
					int tsel = u(2);
					int off = int(u(5)) - 2;
					bool found = false;
					uint64_t lim = clks + 300000;
					while (samples < end && clks < lim)
					{
						int run = tsel ? U(rb) : U(ra);
						uint32_t cnt = tsel ? U(cb) : U(ca);
						if (run && cnt == 2 && ce_jitter == 0 && clks + 1 < next_ce) { found = true; break; }
						drive(); clock();
					}
					if (found)
					{
						// the expiry ce is the 2nd ce from now: at next_ce + ce_period
						int64_t at = int64_t(next_ce) + ce_period + off;
						int kk = u(4);
						int a = kk == 0 ? 0x02 : kk == 1 ? 0x03 : kk == 2 ? 0x04 : 0x08;
						int d = a == 0x04 ? int(u(256)) : a == 0x08 ? int(0x80 | u(128)) : int(0xf8 + u(8));
						if (int64_t(clks) < at - 4)
						{
							land_write(at - 3, 0, a);
							land_write(at, 1, d);
						}
					}
					wait = u(10);
					break;
				}
				case M_RHY:
				{
					if (!(rbd & 0x20) || p(0.05))
						for (int c = 6; c < 9; c++)
						{
							chan_setup(c, true);
							bus_write(0xa0 + c, u(256));
							bus_write(0xb0 + c, u(32) | (p(0.1) ? 0x20 : 0));
						}
					int k = u(10);
					if (k < 5) { rbd = (rbd & 0xc0) | 0x20 | u(32); bus_write(0xbd, rbd); }
					else if (k < 8) { rbd = (rbd & 0xc0) | 0x20 | ((rbd & 0x1f) ^ (1 << u(5))); bus_write(0xbd, rbd); }
					else if (k < 9) { int c = 6 + u(3); bus_write(0xc0 + c, u(256)); }
					else { rbd = u(256); bus_write(0xbd, rbd); }
					if (p(0.1)) op_setup(12 + u(6), true);
					if (p(0.2)) note_on(u(6));
					wait = p(0.5) ? u(30) : u(600);
					break;
				}
				default: env_event(); wait = p(0.4) ? u(8) : (p(0.5) ? u(100) : u(3000)); break;
			}
			uint64_t t = std::min<uint64_t>(samples + wait, end);
			while (samples < t || (!wq.empty() && samples < end + 50)) { drive(); clock(); }
		}
		drain();
		if (mode == M_TIMER || mode == M_TLAND) { if (p(0.5)) bus_write(0x04, 0x80 | u(4)); if (p(0.5)) bus_write(0x04, 0x60); if (p(0.5)) bus_write(0x08, 0); drain(); }
	}

	// ---------------------------------------------------------------- directed
	void wait_tick_phase()
	{
		drain();
		while (cecnt > 40) { drive(); clock(); }
		while (cecnt < 50) { drive(); clock(); }
	}

	void directed()
	{
		power_on();
		ce_period = 3; ce_jitter = 0; style = 0; glitch = 0; stb_len_max = 1; gap_max = 1;
		run_samples(3);
		// every channel: both connections, a few blocks, key on / hold / key off / release; on OPL2 every waveform
		for (int pass = 0; pass < 4; pass++)
			for (int c = 0; c < 9; c++)
			{
				if (OPL2) bus_write(0x01, 0x20);
				for (int o = 0; o < 2; o++)
				{
					int of = op_off(ch_op(c, o));
					bus_write(0x20 + of, u(256));
					bus_write(0x40 + of, (u(4) << 6) | (o ? u(16) : u(48)));
					bus_write(0x60 + of, u(256) | 0x80);
					bus_write(0x80 + of, u(256));
					bus_write(0xe0 + of, pass);
				}
				bus_write(0xc0 + c, (u(8) << 1) | (pass & 1));
				bus_write(0xa0 + c, u(256));
				bus_write(0xb0 + c, 0x20 | ((pass * 2 + (c & 1)) << 2) | u(4));
				run_samples(60 + u(200));
				bus_write(0xb0 + c, u(32));
				run_samples(20 + u(300));
			}
		// rhythm: all 32 key combinations, both channel 6 connections, then on / off toggles
		for (int c = 6; c < 9; c++)
		{
			for (int o = 0; o < 2; o++)
			{
				int of = op_off(ch_op(c, o));
				bus_write(0x20 + of, u(256)); bus_write(0x40 + of, u(4) << 6 | u(16));
				bus_write(0x60 + of, 0xc0 | u(64)); bus_write(0x80 + of, u(256));
			}
			bus_write(0xa0 + c, u(256)); bus_write(0xb0 + c, u(32)); bus_write(0xc0 + c, u(16));
		}
		for (int k = 0; k < 64; k++)
		{
			bus_write(0xc6, (k >> 5) | (u(8) << 1));
			bus_write(0xbd, 0x20 | (k & 31) | (u(4) << 6));
			run_samples(150 + u(300));
			bus_write(0xbd, 0x20);
			run_samples(50 + u(200));
		}
		bus_write(0xbd, 0x00);
		run_samples(500);
		// envelope sweep: AR 0..15 x KSR x note select x two blocks, key on, key off, re-key in release
		for (int ar = 0; ar < 16; ar++)
			for (int ksr = 0; ksr < 2; ksr++)
				for (int bk = 0; bk < 2; bk++)
				{
					bus_write(0x08, (ar & 1) << 6);
					bus_write(0x20, 0x20 | ksr << 4 | 1); bus_write(0x23, 0x20 | ksr << 4 | 1);
					bus_write(0x40, 0x10); bus_write(0x43, 0x00);
					bus_write(0x60, ar << 4 | 4); bus_write(0x63, ar << 4 | 4);
					bus_write(0x80, 0x44); bus_write(0x83, 0x44);
					bus_write(0xc0, 0x00);
					bus_write(0xa0, 0x80);
					bus_write(0xb0, 0x20 | (bk ? 7 : 1) << 2 | 2);
					run_samples(1 + u(30));
					bus_write(0xb0, 0x00);
					run_samples(1 + u(30));
					bus_write(0xb0, 0x20 | (bk ? 7 : 1) << 2 | 2);
					run_samples(200 + u(200));
					bus_write(0xb0, 0x00);
					run_samples(100);
				}
		// a key-on write landing at each clk offset -12 .. +12 from a tick (ce every 3 clks, no jitter)
		for (int off = -12; off <= 12; off++)
		{
			wait_tick_phase();
			int64_t tick = int64_t(next_ce) + int64_t(71 - cecnt) * ce_period;
			land_write(tick + off - 6, 0, 0xb0 + (off & 7));
			land_write(tick + off, 1, 0x20 | (off & 7) << 2);
			run_samples(3);
		}
		// prepare while both operators release at exactly 0x37f / 0x380 (active-mask boundary)
		for (int t = 0; t < 2; t++)
		{
			static const int tgt[2] = { 0x37f, 0x380 };
			int c = t;
			int m = op_off(ch_op(c, 0)), k = op_off(ch_op(c, 1));
			bus_write(0x20 + m, 0x20); bus_write(0x20 + k, 0x20);      // EG type 1 (sustain holds)
			bus_write(0x40 + m, 0x00); bus_write(0x40 + k, 0x00);
			bus_write(0x60 + m, 0xf0); bus_write(0x60 + k, 0xf0);      // AR 15
			bus_write(0x80 + m, 0x0b); bus_write(0x80 + k, 0x0b);      // SL 0, RR 11
			bus_write(0xa0 + c, 0x00);
			bus_write(0xb0 + c, 0x00);
			run_samples(3);
			bus_write(0xb0 + c, 0x20);
			drain();
			run_samples(4);
			bus_write(0xb0 + c, 0x00);                                  // release at rate 44
			drain();
			uint64_t lim = samples + 5000;
			while (samples < lim && !(have_prev && prev.att[ch_op(c, 1)] == tgt[t] && prev.att[ch_op(c, 0)] == tgt[t])) { drive(); clock(); }
			if (getenv("YM_DBG")) printf("boundary %x: samples %" PRIu64 " att %x %x\n", tgt[t], samples, prev.att[ch_op(c, 0)], prev.att[ch_op(c, 1)]);
			bus_write(0xa9, u(256));                                    // any write: prepare at the boundary
			run_samples(3000);
		}
		// /IC falling edge and a write strobe ending in the same clk (order: reset, then write), offsets -2 .. +2 from a tick
		for (int off = -2; off <= 2; off++)
		{
			note_on(u(9));
			run_samples(30);
			drain();
			bus_addr(0xb0 + u(9));
			wait_tick_phase();
			int64_t tick = int64_t(next_ce) + int64_t(71 - cecnt) * ce_period;
			while (int64_t(clks) < tick + off - 1) drive_hold(1);
			cs_n = 0; we_n = 0; a0 = 1; din = 0x20 | u(32);
			drive_hold(1);
			cs_n = 1; we_n = 1; ic_n = 0;
			drive_hold(1);
			ic_n = 1;
			drive_hold(1);
			run_samples(50);
		}
		// timers: A with 0xff / 0xfe / 0x80 / 0x00; B with the load at every sample-count phase 0..15
		for (int v : { 0xff, 0xfe, 0x80, 0x00 })
		{
			bus_write(0x02, v);
			bus_write(0x04, 0x01);
			run_samples(v == 0 ? 1100 : (v == 0x80 ? 520 : 12));
			bus_write(0x04, 0x40);   // stop + reset flag
		}
		for (int ph = 0; ph < 16; ph++)
		{
			drain();
			while (U(tclk) != ph) { drive(); clock(); }
			bus_write(0x03, 0xff - (ph & 1));
			bus_write(0x04, 0x02);
			run_samples(40 + u(20));
			bus_write(0x04, 0x20);
		}
		// load while running (no restart), flags under masks, unmask, IRQ reset (sticky bit 7), stop
		bus_write(0x02, 0xfe); bus_write(0x03, 0xff);
		bus_write(0x04, 0x03);
		run_samples(5);
		bus_write(0x04, 0x03);
		run_samples(20);
		bus_write(0x04, 0x63);   // masks + reset both
		run_samples(20);
		bus_write(0x04, 0x03);   // unmask: flags show again
		run_samples(3);
		bus_write(0x04, 0x80);
		run_samples(3);
		bus_write(0x04, 0x83);   // bit 7 set again: still reset only (register keeps its low bits)
		run_samples(20);
		bus_write(0x04, 0x00);
		run_samples(5);
		// CSM: timer A in CSM mode keys every operator on; with and without notes; expiry landing on a tick and between
		for (int k = 0; k < 2; k++) chan_setup(u(9), true);
		bus_write(0x08, 0x80);
		bus_write(0x02, 0xff);
		bus_write(0x04, 0x01);
		run_samples(200);
		bus_write(0x02, 0xfd);
		run_samples(200);
		bus_write(0x08, 0x00);
		run_samples(50);
		bus_write(0x04, 0x00);
		// timer A loaded in the clk right after a tick (so it expires in a tick's clk: CSM after that sample), and in the
		// tick's own clk; CSM on
		for (int k = 0; k < 4; k++)
		{
			bus_write(0x08, 0x80);
			bus_write(0x02, 0xfe + (k & 1));
			bus_addr(0x04);
			wait_tick_phase();
			int64_t tick = int64_t(next_ce) + int64_t(71 - cecnt) * ce_period;
			land_write(tick + (k < 2 ? 1 : 0), 1, 0x01);
			run_samples(30);
			bus_write(0x04, 0x40);
			bus_write(0x08, 0x00);
		}
		// writes landing at the expiry clk of timer A / B (offsets -2 .. +2): timer value, mode (stop / reset / IRQ reset),
		// CSM bit
		for (int t = 0; t < 2; t++)
			for (int off = -2; off <= 2; off++)
				for (int what = 0; what < 4; what++)
				{
					bus_write(0x02, 0xfe); bus_write(0x03, 0xff); bus_write(0x08, 0x80);
					bus_write(0x04, 0x03);
					drain();
					uint64_t lim = clks + 100000;
					while (clks < lim && !((t ? U(rb) : U(ra)) && (t ? U(cb) : U(ca)) == 3 && clks + 1 < next_ce)) { drive(); clock(); }
					// expiry ce: the 3rd ce from now
					int64_t at = int64_t(next_ce) + 2 * ce_period + off;
					static const int A[4] = { 0x02, 0x04, 0x04, 0x08 };
					int a = (what == 0 && t) ? 0x03 : A[what];
					int d = what == 0 ? 0xfc : what == 1 ? (t ? 0x01 : 0x02) : what == 2 ? (0x80 | u(4)) : 0x00;
					land_write(at - 3, 0, a);
					land_write(at, 1, d);
					run_samples(10);
					bus_write(0x04, 0x60);
					run_samples(2);
				}
		bus_write(0x08, 0x00);
		// device reset in each envelope state and with timers running, then keep playing
		for (int k = 0; k < 40; k++)
		{
			note_on(u(9));
			if (k & 1) { bus_write(0x02, 0xf0 + u(16)); bus_write(0x03, 0xf0 + u(16)); bus_write(0x04, 3); }
			run_samples(u(100));
			bus_reset();
			drain();
			run_samples(2 + u(50));
		}
		// PM above 12 bits (fnum near 0x3ff, vibrato depth 1)
		bus_write(0xbd, 0x40);
		bus_write(0x20, 0x41); bus_write(0x23, 0x41); bus_write(0x60, 0xf0); bus_write(0x63, 0xf0); bus_write(0x40, 0x3f); bus_write(0x43, 0);
		bus_write(0xa0, 0xff); bus_write(0xb0, 0x23 | (7 << 2));
		run_samples(9000);
		bus_write(0xb0, 0x00);
		bus_write(0xbd, 0x00);
		// output clamp: all 9 channels the same additive voice, keyed on between two ticks (phases equal), full level
		for (int c = 0; c < 9; c++)
		{
			for (int o = 0; o < 2; o++)
			{
				int of = op_off(ch_op(c, o));
				bus_write(0x20 + of, 0x21); bus_write(0x40 + of, 0x00); bus_write(0x60 + of, 0xf0); bus_write(0x80 + of, 0x00);
				bus_write(0xe0 + of, 0);
			}
			bus_write(0xc0 + c, 0x01);
			bus_write(0xa0 + c, 0x41);
			bus_write(0xb0 + c, 0x00);
		}
		drain();
		run_samples(2);
		{
			int sp = ce_period; ce_period = 16;            // room for 9 writes inside one sample
			drain();
			while (cecnt != 1) { drive(); clock(); }
			for (int c = 0; c < 9; c++) { land_write(int64_t(clks) + 3, 0, 0xb0 + c); land_write(int64_t(clks) + 3, 1, 0x20 | 4 << 2); }
			run_samples(400);
			for (int c = 0; c < 9; c++) bus_write(0xb0 + c, 0x00);
			drain();
			ce_period = sp;
		}
		// timer B at its longest period (0x00: 4096 samples)
		bus_write(0x03, 0x00);
		bus_write(0x04, 0x02);
		run_samples(4200);
		bus_write(0x04, 0x20);
		// a channel goes quiet in a write-free stretch: its active bit stays set until the periodic prepare
		{
			int m = op_off(0), k = op_off(3);
			bus_write(0x20 + m, 0x20); bus_write(0x20 + k, 0x20); bus_write(0x40 + m, 0); bus_write(0x40 + k, 0);
			bus_write(0x60 + m, 0xf0); bus_write(0x60 + k, 0xf0); bus_write(0x80 + m, 0x0b); bus_write(0x80 + k, 0x0b);
			bus_write(0xa0, 0x80);
			bus_write(0xb0, 0x20 | 4 << 2);
			run_samples(50);
			bus_write(0xb0, 4 << 2);
		}
		run_samples(3 * 4097 + 11);
	}

	// ---------------------------------------------------------------- report
	void report()
	{
		printf("RESULT samples=%" PRIu64 " clks=%" PRIu64 " mismatches=%" PRIu64 "\n", samples, clks, mism);
		printf("COV egst"); for (int k = 1; k < 5; k++) printf(" %s=%" PRIu64, EGN[k], cov.egst[k]); printf("\n");
		printf("COV trans"); for (int a = 1; a < 5; a++) for (int b = 1; b < 5; b++) printf(" %s>%s=%" PRIu64, EGN[a], EGN[b], cov.trans[a][b]); printf("\n");
		for (int st = 1; st < 5; st++) { printf("COV rate_%s", EGN[st]); for (int r = 0; r < 64; r++) printf(" %d=%" PRIu64, r, cov.rate[st][r]); printf("\n"); }
		printf("COV ws"); for (int o = 0; o < 2; o++) for (int k = 0; k < 4; k++) printf(" %c%d=%" PRIu64, o ? 'c' : 'm', k, cov.ws[o][k]); printf("\n");
		printf("COV alg 0=%" PRIu64 " 1=%" PRIu64 "\n", cov.alg[0], cov.alg[1]);
		printf("COV fb"); for (int k = 0; k < 8; k++) printf(" %d=%" PRIu64, k, cov.fb[k]); printf("\n");
		const char *nm2[5] = { "am", "pm", "egt", "ksr", "ksl" };
		uint64_t (*a2[4])[2] = { cov.am, cov.pm, cov.egt, cov.ksr };
		for (int g = 0; g < 4; g++) printf("COV %s m0=%" PRIu64 " m1=%" PRIu64 " c0=%" PRIu64 " c1=%" PRIu64 "\n", nm2[g], a2[g][0][0], a2[g][0][1], a2[g][1][0], a2[g][1][1]);
		printf("COV ksl"); for (int o = 0; o < 2; o++) for (int k = 0; k < 4; k++) printf(" %c%d=%" PRIu64, o ? 'c' : 'm', k, cov.ksl[o][k]); printf("\n");
		const char *nm[5] = { "mult", "ar", "dr", "sl", "rr" };
		uint64_t *arr[5] = { cov.mult, cov.ar, cov.dr, cov.sl, cov.rr };
		for (int t = 0; t < 5; t++) { printf("COV %s", nm[t]); for (int k = 0; k < 16; k++) printf(" %d=%" PRIu64, k, arr[t][k]); printf("\n"); }
		printf("COV blk"); for (int k = 0; k < 8; k++) printf(" %d=%" PRIu64, k, cov.blk[k]); printf("\n");
		printf("COV tl8"); for (int k = 0; k < 8; k++) printf(" %d=%" PRIu64, k, cov.tlq[k]); printf("\n");
		printf("COV glob nts0=%" PRIu64 " nts1=%" PRIu64 " amd0=%" PRIu64 " amd1=%" PRIu64 " pmd0=%" PRIu64 " pmd1=%" PRIu64 " pm_wrap12=%" PRIu64 "\n",
		       cov.nts[0], cov.nts[1], cov.amd[0], cov.amd[1], cov.pmd[0], cov.pmd[1], cov.pm_wrap12);
		printf("COV rhythm samples=%" PRIu64 " BD=%" PRIu64 " SD=%" PRIu64 " TOM=%" PRIu64 " TC=%" PRIu64 " HH=%" PRIu64 " act6=%" PRIu64 " act7=%" PRIu64 " act8=%" PRIu64 " bd_alg1=%" PRIu64 "\n",
		       cov.rhy_samples, cov.rkey[0], cov.rkey[1], cov.rkey[2], cov.rkey[3], cov.rkey[4], cov.rhy_act[0], cov.rhy_act[1], cov.rhy_act[2], cov.rhy_alg1);
		printf("COV events keyon_at=%" PRIu64 " keyon_instant=%" PRIu64 " at_to_dc=%" PRIu64 " to_su=%" PRIu64 " keyoff=%" PRIu64 "\n",
		       cov.keyon_at, cov.keyon_instant, cov.at_to_dc, cov.to_su, cov.keyoff);
		printf("COV boundary prep_37f=%" PRIu64 " prep_380=%" PRIu64 "\n", cov.prep_att[0], cov.prep_att[1]);
		printf("COV engine stale_active=%" PRIu64 " masked_nonquiet=%" PRIu64 " frozen_fb=%" PRIu64 " prep_by_count=%" PRIu64 " prep_by_write=%" PRIu64 " am_wraps=%" PRIu64 " pm_wraps=%" PRIu64 " prep_count_mask=%" PRIu64 "\n",
		       cov.stale_active, cov.masked_nonquiet, cov.fb_frozen, cov.prep_count, cov.prep_mod, cov.am_wraps, cov.pm_wraps, cov.prep_count_mask);
		printf("COV timer a_exp=%" PRIu64 " b_exp=%" PRIu64 " a_load=%" PRIu64 " a_stop=%" PRIu64 " b_stop=%" PRIu64 " flag_reset_a=%" PRIu64 " flag_reset_b=%" PRIu64
		       " mask_hides=%" PRIu64 " unmask_shows=%" PRIu64 " irq_reset=%" PRIu64 " irq_rise=%" PRIu64 " irq_fall=%" PRIu64 " reset_running=%" PRIu64 "\n",
		       cov.a_exp, cov.b_exp, cov.a_load, cov.a_stop, cov.b_stop, cov.flag_reset_a, cov.flag_reset_b, cov.mask_hides, cov.unmask_shows,
		       cov.irq_reset, cov.irq_rise, cov.irq_fall, cov.reset_running);
		printf("COV bload"); for (int k = 0; k < 16; k++) printf(" %d=%" PRIu64, k, cov.b_load_ph[k]); printf("\n");
		printf("COV csm keyon_ops=%" PRIu64 " exp_and_write=%" PRIu64 " exp_and_tick=%" PRIu64 " queue=%" PRIu64 " after_tick=%" PRIu64 " exp_csm_off=%" PRIu64 "\n",
		       cov.csm_keyon_ops, cov.exp_and_write, cov.exp_and_tick, cov.csm_queue, cov.csm_after, cov.csm_off_exp);
		printf("COV status"); for (int v : { 0x06, 0xa6, 0xc6, 0xe6 }) printf(" s%02x=%" PRIu64, v, cov.status_seen[v]); printf(" a1=%" PRIu64 "\n", cov.dout_a1);
		uint64_t odd = 0; for (int v = 0; v < 256; v++) if (v != 0x06 && v != 0xa6 && v != 0xc6 && v != 0xe6) odd += cov.status_seen[v];
		printf("COV statx other=%" PRIu64 "\n", odd);
		printf("COV bus resets=%" PRIu64 " poweron=%" PRIu64 " same_clk_tick=%" PRIu64 " clk_before_tick=%" PRIu64 " clk_after_tick=%" PRIu64 " during_sample=%" PRIu64
		       " addronly=%" PRIu64 " dataonly=%" PRIu64 "\n",
		       cov.resets, cov.por, cov.ev_same_tick, cov.ev_tick_m1, cov.ev_tick_p1, cov.ev_busy, cov.wr_addronly, cov.wr_dataonly);
		printf("COV bus2 reset_and_write=%" PRIu64 " reset_write_tick=%" PRIu64 "\n", cov.ev_rs_wr, cov.ev_rs_wr_tk);
		printf("COV out snd=%d..%d\n", cov.out_min, cov.out_max);
		printf("COV clamp hi=%" PRIu64 " lo=%" PRIu64 "\n", cov.clamp_hi, cov.clamp_lo);
		printf("COV fexp"); for (int sg = 0; sg < 2; sg++) for (int e = 1; e < 8; e++) printf(" %c%d=%" PRIu64, sg ? 'n' : 'p', e, cov.fexp[sg][e]); printf("\n");
		printf("COV rwcheck op=%" PRIu64 " ch=%" PRIu64 " bank_used=%" PRIu64 " bank_idle=%" PRIu64 "\n", cov.rw_op, cov.rw_ch, cov.rw_bank_used, cov.rw_bank_idle);
		printf("COV timing max_queue=%" PRIu64 " max_proc_clks=%" PRIu64 " max_a_period=%" PRIu64 " max_b_period=%" PRIu64 "\n", cov.max_q, cov.max_proc, cov.a_period_max, cov.b_period_max);
		if (TB_TYPE == 2)   // TYPE 0 / 1 print exactly what they printed before TYPE 2 existed
			printf("COV opl2 resets=%" PRIu64 " noise_high_clks=%" PRIu64 " wse_on_writes=%" PRIu64 " e0_f5_writes=%" PRIu64 "\n",
			       sel_resets, sel_noise_clks, sel_wse_on, sel_wf_writes);
	}
};

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { printf("usage: %s rand <samples> <seed> [ce_period] [jitter] | directed <seed>\n", argv[0]); return 2; }
	std::string mode = argv[1];
	uint64_t seed = strtoull(mode == "rand" ? argv[3] : argv[2], nullptr, 0);
	Bench b(seed * 0x9e3779b97f4a7c15ull + 12345 + TB_CHIP);
	if (mode == "directed")
	{
		b.directed();
		b.drain();
		b.run_samples(2);
		b.report();
		return b.mism ? 1 : 0;
	}
	uint64_t n = strtoull(argv[2], nullptr, 0);
	int fixed_p = argc > 4 ? atoi(argv[4]) : 0;
	int fixed_j = argc > 5 ? atoi(argv[5]) : 0;
	b.power_on();
	if (fixed_p) { b.ce_period = fixed_p; b.ce_jitter = fixed_j; b.fixed = 1; }
	while (b.samples < n)
		b.segment(n - b.samples);
	b.drain();
	b.run_samples(2);
	b.report();
	return b.mism ? 1 : 0;
}
