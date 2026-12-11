// tb_ym2413.cpp -- lockstep bench: ym2413sv (Verilator model of tb_top) against MAME's own ym2413_device
// (verify/ref_api.*, MAME's ymopl.cpp + ymfm compiled unmodified).
//
//   Vtb_top rand <samples> <seed> [ce_period] [jitter]   random campaign (ce_period 0 = pick per segment)
//   Vtb_top directed <seed>                             directed sequences, then a random tail
//
// Every pin event the RTL captures (write = end of a /CS+/WE strobe with A0 / D of its last clk, /IC falling edge,
// sample tick = every 72nd ce) is mirrored here independently and queued in capture order; on each sample_ce the
// reference consumes the queue up to that sample's tick (reset, write, then sample), and the whole state is
// compared: outputs (and the stream divisor / float), registers, address latch, envelope counter, LFOs, noise,
// prepare counter, modified flag, active mask, every operator (phase, attenuation, state, key, key-on sources) and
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

static const char *EGN[5] = { "DP", "AT", "DC", "SU", "RL" };

struct Cov
{
	uint64_t egst[5] = {}, trans[5][5] = {}, rate[5][64] = {};
	uint64_t inst[19] = {}, fb[8] = {}, ws[2][2] = {}, am[2][2] = {}, pm[2][2] = {}, ksr[2][2] = {}, ksl[2][4] = {};
	uint64_t mult[16] = {}, egt[2] = {}, ar[16] = {}, dr[16] = {}, sl[16] = {}, rr[16] = {}, blk[8] = {}, vol[16] = {}, sus[2] = {};
	uint64_t rhy_samples = 0, rkey[5] = {}, rhy_voice_active[3] = {};
	uint64_t stale_active = 0, masked_nonquiet = 0, prep_count = 0, prep_mod = 0, prep_count_mask = 0;
	uint64_t keyon_dp = 0, keyon_at = 0, keyon_inst62 = 0, keyoff = 0, dp_to_at = 0, att_to_dc = 0, dc_to_su = 0;
	uint64_t wr_addr[256] = {}, wr_data = 0, wr_addronly = 0, resets = 0, por = 0;
	uint64_t ev_same_tick = 0, ev_tick_m1 = 0, ev_tick_p1 = 0, ev_busy = 0, ev_rs_wr = 0, ev_rs_wr_tk = 0;
	uint64_t clamp_hits = 0, am_wraps = 0, pm_wraps = 0;
	int32_t mo_min = 0, mo_max = 0, ro_min = 0, ro_max = 0;
	uint64_t max_q = 0, max_proc = 0;
	uint64_t fb_nonzero_frozen = 0, keyon_att[4] = {}, prep_att[2] = {};
};

class Bench
{
public:
	Vtb_top *top;
	ym_ref *ref = nullptr;
	std::mt19937_64 rng;
	uint8_t inst[144];
	uint32_t clock_hz = 5000000;
	Cov cov;

	// pins
	int cs_n = 1, we_n = 1, a0 = 0, din = 0, ic_n = 1, ce = 0, rst = 0;
	// mirror of the RTL's capture registers
	int stb_prev = 0, ic_prev = 1, cecnt = 0, a0_h = 0, d_h = 0;
	struct HEv { uint8_t rs, wr, a0, d, tk; uint64_t clk; };
	std::deque<HEv> hq;
	uint64_t clks = 0, samples = 0, ticks = 0, mism = 0, last_tick_clk = 0;
	int last_fb1[9] = {};
	ym_ref_state prev{};
	bool have_prev = false;
	uint64_t writes_since_sample = 0;
	int baddr = 0;
	bool pending_addr = false;
	int fixed = 0;
	bool stop1 = getenv("YM_STOP1") != nullptr;

	// ce generator
	int ce_period = 3, ce_jitter = 0;
	uint64_t next_ce = 0;
	// bus driver
	struct W { int a0, d, rs; };
	std::deque<W> wq;
	int drv = 0, stb_left = 0, gap_left = 0, stb_len_max = 3, gap_max = 4, style = 0, glitch = 0, burst = 0, short_ok = 0;
	W cur{};
	// processing timing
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
	void power_on(bool random_table)
	{
		if (random_table)
		{
			int kind = u(3);
			for (int i = 0; i < 144; i++)
				inst[i] = (kind == 0) ? u(256) : (kind == 1 ? (u(2) ? 0xff : 0x00) ^ u(256) : u(256));
		}
		else
			memcpy(inst, ym_ref_ymfm_default_instruments(), 144);
		clock_hz = p(0.5) ? 5000000 : 3579545;
		// hold rst, load the table through inst_wr
		rst = 1; cs_n = 1; we_n = 1; ic_n = 1; ce = 0;
		for (int k = 0; k < 3; k++) clock();
		for (int i = 0; i < 144; i++)
		{
			top->inst_wr = 1; top->inst_a = i; top->inst_d = inst[i];
			clock();
		}
		top->inst_wr = 1; top->inst_a = 144 + u(112); top->inst_d = u(256);   // out of range: ignored
		clock();
		top->inst_wr = 0;
		clock();
		rst = 0;
		if (ref) ym_ref_destroy(ref);
		ref = ym_ref_create(clock_hz, inst);
		hq.clear();
		for (int c = 0; c < 9; c++) last_fb1[c] = 0;
		have_prev = false;
		baddr = 0;
		pending_addr = false;
		cov.por++;
		for (int i = 0; i < 144; i++)
			if (U(imem)[i] != inst[i]) fail("instrument RAM byte %d %02x vs %02x", i, U(imem)[i], inst[i]);
		next_ce = clks + 1;
		wq.clear(); drv = 0; stb_left = 0; gap_left = 0;
	}

	// ---------------------------------------------------------------- one clock
	void clock()
	{
		top->rst = rst; top->ce = ce; top->cs_n = cs_n; top->we_n = we_n; top->a0 = a0; top->din = din; top->ic_n = ic_n;
		top->clk = 0;
		top->eval();
		int stb_now = (!cs_n && !we_n) ? 1 : 0;
		if (rst)
		{
			stb_prev = 0; ic_prev = 1; cecnt = 0; a0_h = 0; d_h = 0;
			hq.clear();
			in_proc = false;
		}
		else
		{
			HEv e{};
			e.rs = (ic_prev && !ic_n) ? 1 : 0;
			e.wr = (stb_prev && !stb_now) ? 1 : 0;
			e.a0 = a0_h; e.d = d_h;
			e.tk = (ce && cecnt == 71) ? 1 : 0;
			if (e.rs || e.wr || e.tk)
			{
				e.clk = clks;
				hq.push_back(e);
				if ((e.rs || e.wr))
				{
					if (e.tk) cov.ev_same_tick++;
					if (e.rs && e.wr) { cov.ev_rs_wr++; if (e.tk) cov.ev_rs_wr_tk++; }
					if (clks == last_tick_clk + 1) cov.ev_tick_p1++;
					if (U(st) != 0) cov.ev_busy++;
				}
				if (e.tk)
				{
					// an event in the clk just before this tick
					if (hq.size() >= 2)
					{
						const HEv &q = hq[hq.size() - 2];
						if ((q.rs || q.wr) && q.clk + 1 == clks) cov.ev_tick_m1++;
					}
					last_tick_clk = clks;
					ticks++;
				}
			}
			if (stb_now) { a0_h = a0; d_h = din; }
			stb_prev = stb_now; ic_prev = ic_n;
			if (ce) cecnt = (cecnt == 71) ? 0 : cecnt + 1;
		}
		top->clk = 1;
		top->eval();
		clks++;
		if (top->ovf) { printf("BENCH: event queue overflow (stimulus outside the README contract)\n"); report(); exit(3); }
		uint64_t qc = U(qcnt);
		if (qc > cov.max_q) cov.max_q = qc;
		int st = U(st);
		if (st == 1 && !in_proc) { in_proc = true; proc_start = clks; }
		// rhythm clamp hits (S_O4, rhythm voice pair)
		if (st == 10 && U(md_r))
		{
			int ts = U(tsum);
			if (ts & 0x200) ts -= 0x400;
			if (ts < -257 || ts > 256) cov.clamp_hits++;
		}
		if (top->sample_ce)
		{
			if (in_proc) { uint64_t d = clks - proc_start; if (d > cov.max_proc) cov.max_proc = d; in_proc = false; }
			on_sample();
		}
	}

	// ---------------------------------------------------------------- reference side
	void on_sample()
	{
		while (!hq.empty())
		{
			HEv e = hq.front();
			hq.pop_front();
			if (e.rs)
			{
				ym_ref_reset(ref);
				for (int c = 0; c < 9; c++) last_fb1[c] = 0;
				cov.resets++;
			}
			if (e.wr)
			{
				ym_ref_write(ref, e.a0, e.d);
				writes_since_sample++;
				if (e.a0 == 0) { if (pending_addr) cov.wr_addronly++; baddr = e.d; pending_addr = true; }
				else { cov.wr_addr[baddr]++; cov.wr_data++; pending_addr = false; }
			}
			if (e.tk)
			{
				int32_t out[2], mx[2];
				float f[2];
				ym_ref_sample(ref, out, mx, f);
				samples++;
				compare(out, mx, f);
				return;
			}
		}
		fail("sample_ce without a pending tick");
	}

	static int sx(uint32_t v, int bits) { int s = 32 - bits; return int32_t(v << s) >> s; }

	void compare(int32_t out[2], int32_t mx[2], float f[2])
	{
		ym_ref_state s;
		ym_ref_get_state(ref, &s);
		int16_t mo = int16_t(top->mo), ro = int16_t(top->ro);
		if (mo != out[0] || ro != out[1]) fail("outputs mo %d ro %d vs %d %d", mo, ro, out[0], out[1]);
		if (mx[0] != 32768 || mx[1] != 32768) fail("stream divisor %d %d", mx[0], mx[1]);
		if (f[0] != float(double(mo) / 32768.0) || f[1] != float(double(ro) / 32768.0)) fail("stream float");
		// registers
		for (int i = 0; i < 8; i++)
			if (U(cust)[i] != s.regs[i]) fail("reg %02x %02x vs %02x", i, U(cust)[i], s.regs[i]);
		if (U(r0e) != (s.regs[0x0e] & 0x3f)) fail("reg 0e %02x vs %02x", U(r0e), s.regs[0x0e]);
		for (int c = 0; c < 9; c++)
		{
			if (U(r10)[c] != s.regs[0x10 + c]) fail("reg %02x", 0x10 + c);
			if (U(r20)[c] != (s.regs[0x20 + c] & 0x3f)) fail("reg %02x %02x vs %02x", 0x20 + c, U(r20)[c], s.regs[0x20 + c]);
			if (U(r30)[c] != s.regs[0x30 + c]) fail("reg %02x", 0x30 + c);
		}
		if (U(addr) != s.address) fail("address %02x vs %02x", U(addr), s.address);
		// engine
		if ((s.env_counter & 3) != 0 || U(egcnt) != ((s.env_counter >> 2) & 0x3fff)) fail("env counter %x vs %x", U(egcnt), s.env_counter);
		if (U(lfsr) != (s.noise & 0xffffff)) fail("noise %06x vs %06x", U(lfsr), s.noise & 0xffffff);
		if (U(amc) != s.am_counter) fail("am counter %d vs %d", U(amc), s.am_counter);
		if (U(pmc) != (s.pm_counter & 0x1fff)) fail("pm counter");
		if (U(lfo_am) != s.lfo_am) fail("lfo am %d vs %d", U(lfo_am), s.lfo_am);
		if (U(modified) != (s.modified ? 1 : 0) || (s.modified != 0 && s.modified != 0x1ff)) fail("modified %d vs %x", U(modified), s.modified);
		if (U(pcount) != s.prepare_count) fail("prepare count %d vs %d", U(pcount), s.prepare_count);
		if (U(active) != s.active) fail("active %03x vs %03x", U(active), s.active);
		if (s.status != 0 || s.clock_prescale != 4) fail("status / prescale");
		// operators
		uint32_t opflag = U(opflag);
		int rhy = (s.regs[0x0e] >> 5) & 1;
		for (int op = 0; op < 18; op++)
		{
			uint64_t w = U(opmem)[op];
			uint32_t ph = (opflag >> op) & 1 ? 0 : uint32_t(w >> 14) & 0xfffff;
			uint32_t att = (opflag >> op) & 1 ? 0x3ff : uint32_t(w >> 4) & 0x3ff;
			uint32_t eg = (opflag >> op) & 1 ? 4 : uint32_t(w >> 1) & 7;
			uint32_t key = (opflag >> op) & 1 ? 0 : uint32_t(w) & 1;
			if (ph != (s.phase[op] & 0xfffff) || att != s.att[op] || eg != s.egst[op] || key != s.key[op])
				fail("op %d: phase %05x att %03x st %s key %d vs %05x %03x %s %d", op, ph, att, EGN[eg % 5], key,
				     s.phase[op] & 0xfffff, s.att[op], EGN[s.egst[op] % 5], s.key[op]);
			int ch = op >> 1;
			int nk = (s.regs[0x20 + ch] >> 4) & 1;
			int rk = 0;
			if (s.regs[0x0e] & 0x20)
			{
				switch (op)
				{
					case 12: case 13: rk = (s.regs[0x0e] >> 4) & 1; break;
					case 14: rk = s.regs[0x0e] & 1; break;
					case 15: rk = (s.regs[0x0e] >> 3) & 1; break;
					case 16: rk = (s.regs[0x0e] >> 2) & 1; break;
					case 17: rk = (s.regs[0x0e] >> 1) & 1; break;
				}
			}
			if (s.live[op] != (nk | (rk << 1))) fail("op %d key-on sources %x vs registers %x", op, s.live[op], nk | (rk << 1));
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
		coverage(s, rhy, mo, ro);
		prev = s;
		have_prev = true;
		writes_since_sample = 0;
	}

	// ---------------------------------------------------------------- coverage (from the reference state)
	void coverage(const ym_ref_state &s, int rhy, int mo, int ro)
	{
		cov.mo_min = std::min(cov.mo_min, mo); cov.mo_max = std::max(cov.mo_max, mo);
		cov.ro_min = std::min(cov.ro_min, ro); cov.ro_max = std::max(cov.ro_max, ro);
		if (rhy) cov.rhy_samples++;
		if (have_prev)
		{
			if (s.am_counter < prev.am_counter) cov.am_wraps++;
			if ((s.pm_counter & 0x1fff) < (prev.pm_counter & 0x1fff)) cov.pm_wraps++;
			if (s.prepare_count == 0 && prev.modified == 0 && writes_since_sample == 0) cov.prep_count++;
			// a periodic prepare (no write) that changes the active mask: a channel went quiet since the last prepare
			if (s.prepare_count == 0 && prev.modified == 0 && writes_since_sample == 0 && s.active != prev.active) cov.prep_count_mask++;
			if (s.prepare_count == 0 && writes_since_sample) cov.prep_mod++;
		}
		for (int c = 0; c < 9; c++)
		{
			int o0 = 2 * c, o1 = 2 * c + 1;
			bool quiet = s.egst[o0] == 4 && s.egst[o1] == 4 && s.att[o0] >= 0x380 && s.att[o1] >= 0x380;
			bool act = (s.active >> c) & 1;
			if (act && quiet) cov.stale_active++;
			// a prepare with both operators releasing exactly at the active-mask boundary (att < 0x380 -> active)
			if (s.prepare_count == 0 && prev.egst[o0] == 4 && prev.egst[o1] == 4 && prev.key[o0] == 0 && prev.key[o1] == 0 &&
			    std::max(prev.att[o0], prev.att[o1]) == 0x37f) cov.prep_att[0]++;
			if (s.prepare_count == 0 && prev.egst[o0] == 4 && prev.egst[o1] == 4 && prev.key[o0] == 0 && prev.key[o1] == 0 &&
			    std::min(prev.att[o0], prev.att[o1]) == 0x380) cov.prep_att[1]++;
			if (!act && !quiet) cov.masked_nonquiet++;
			if (!act && s.fbin[c] != 0) cov.fb_nonzero_frozen++;
			if (rhy && c >= 6 && act) cov.rhy_voice_active[c - 6]++;
		}
		for (int op = 0; op < 18; op++)
		{
			int c = op >> 1, o = op & 1;
			int st = s.egst[op] % 5;
			cov.egst[st]++;
			if (have_prev)
			{
				int ps = prev.egst[op] % 5;
				cov.trans[ps][st]++;
				if (ps != 0 && st == 0) cov.keyon_dp++;
				if (ps == 4 && st == 1) cov.keyon_at++;
				if ((ps == 4 || ps == 0) && (st == 2 || st == 3) && !prev.key[op] && s.key[op]) cov.keyon_inst62++;
				if (!prev.key[op] && s.key[op])
				{
					// key-on exactly at the depress boundary (att < 0x200 -> depress)
					if (prev.att[op] == 0x1fe) cov.keyon_att[0]++;
					if (prev.att[op] == 0x1ff) cov.keyon_att[1]++;
					if (prev.att[op] == 0x200) cov.keyon_att[2]++;
					if (prev.att[op] == 0x201) cov.keyon_att[3]++;
				}
				if (ps == 0 && st == 1) cov.dp_to_at++;
				if (ps == 1 && st == 2) cov.att_to_dc++;
				if ((ps == 1 || ps == 2) && st == 3) cov.dc_to_su++;
				if (ps != 4 && st == 4) cov.keyoff++;
				if (rhy && op >= 12 && !prev.key[op] && s.key[op] && (s.live[op] & 2))
				{
					static const int map[18] = { 0,0,0,0,0,0,0,0,0,0,0,0, 0,0,4,1,2,3 };
					cov.rkey[map[op]]++;
				}
			}
			if (!(st == 4 && s.att[op] == 0x3ff)) cov.rate[st][s.c_eg_rate[op][st]]++;
			if (!s.key[op]) continue;   // instrument settings: counted while the operator is keyed
			int instn = (rhy && c >= 6) ? 15 + (c - 6) + 1 : (s.regs[0x30 + c] >> 4);
			const uint8_t *d = (instn == 0) ? s.regs : &s.instdata[8 * (instn - 1)];
			if (o == 0) cov.inst[instn]++;
			if (o == 0) cov.fb[d[3] & 7]++;
			cov.ws[o][(d[3] >> (3 + o)) & 1]++;
			cov.am[o][d[o] >> 7]++;
			cov.pm[o][(d[o] >> 6) & 1]++;
			cov.egt[(d[o] >> 5) & 1]++;
			cov.ksr[o][(d[o] >> 4) & 1]++;
			cov.mult[d[o] & 15]++;
			cov.ksl[o][d[2 + o] >> 6]++;
			cov.ar[d[4 + o] >> 4]++;
			cov.dr[d[4 + o] & 15]++;
			cov.sl[d[6 + o] >> 4]++;
			cov.rr[d[6 + o] & 15]++;
			cov.blk[(s.regs[0x20 + c] >> 1) & 7]++;
			cov.sus[(s.regs[0x20 + c] >> 5) & 1]++;
			cov.vol[o ? (s.regs[0x30 + c] & 15) : (s.regs[0x30 + c] >> 4)]++;
		}
	}

	// ---------------------------------------------------------------- drivers
	void bus_write(int a, int d) { wq.push_back({ 0, a, 0 }); wq.push_back({ 1, d, 0 }); }
	void bus_addr(int a) { wq.push_back({ 0, a, 0 }); }
	void bus_data(int d) { wq.push_back({ 1, d, 0 }); }
	void bus_reset() { wq.push_back({ 0, 0, 1 }); }

	void drive()
	{
		// ce
		ce = 0;
		if (clks >= next_ce)
		{
			ce = 1;
			next_ce = clks + ce_period + u(ce_jitter + 1);
		}
		// /IC pulse in progress
		if (ic_n == 0) { if (p(0.5)) ic_n = 1; return; }
		if (drv == 1)
		{
			if (--stb_left == 0)
			{
				if (style == 1) we_n = 1; else { cs_n = 1; we_n = 1; }
				drv = 0;
				// README contract: at most 15 bus events while one sample is computed (131 clk), here >= 9 clk between
				// events (strobe >= 1 + gap >= 8); with clk / ce < 4 the computation leaves only 13+ idle clk per
				// sample, so the sustained rate is kept below that (>= 21 clk per event). Only the tick-landing mode
				// uses short gaps, for at most 6 events
				gap_left = burst ? 8 : ((ce_period <= 3) ? 20 : (short_ok ? 0 : 7)) + 1 + u(gap_max);
			}
			else if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
			else if (glitch && p(0.3)) { a0 = u(2); din = u(256); }
			return;
		}
		if (gap_left > 0) { gap_left--; return; }
		if (wq.empty()) return;
		cur = wq.front();
		wq.pop_front();
		if (cur.rs) { ic_n = 0; gap_left = ((ce_period <= 3) ? 20 : (short_ok ? 0 : 7)) + 1 + u(gap_max); return; }
		stb_left = burst ? 1 : 1 + u(stb_len_max);
		if (glitch && stb_left > 1 && p(0.5)) { a0 = u(2); din = u(256); }
		else { a0 = cur.a0; din = cur.d; }
		if (style == 1) { cs_n = 0; we_n = 0; }
		else if (style == 2) { we_n = 0; cs_n = 0; }
		else { cs_n = 0; we_n = 0; }
		drv = 1;
		if (stb_left == 1) { a0 = cur.a0; din = cur.d; }
	}

	void run_clocks(uint64_t n) { for (uint64_t k = 0; k < n; k++) { drive(); clock(); } }
	uint64_t sample_clks() const { return uint64_t(72) * (ce_period * 2 + ce_jitter) / 2; }
	void run_samples(uint64_t n) { uint64_t target = samples + n; while (samples < target) { drive(); clock(); } }
	void drain() { while (!wq.empty() || drv || gap_left) { drive(); clock(); } }

	// ---------------------------------------------------------------- stimulus
	uint8_t r20[9] = {}, r30[9] = {}, r0e = 0;

	void note_on(int c)
	{
		if (p(0.7)) { r30[c] = (p(0.15) ? 0 : 1 + u(15)) << 4 | u(16); bus_write(0x30 + c, r30[c]); }
		bus_write(0x10 + c, u(256));
		r20[c] = 0x10 | (p(0.3) ? 0x20 : 0) | (u(8) << 1) | u(2);
		bus_write(0x20 + c, r20[c]);
	}
	void note_off(int c) { r20[c] &= ~0x10; if (p(0.2)) r20[c] ^= 0x20; bus_write(0x20 + c, r20[c]); }
	void custom_tweak() { int r = u(8); bus_write(r, u(256)); }
	void custom_all() { for (int r = 0; r < 8; r++) bus_write(r, u(256)); }
	void rhythm_event()
	{
		int k = u(6);
		if (k == 0) { r0e = p(0.8) ? (0x20 | u(32)) : u(32); bus_write(0x0e, r0e); }
		else if (k == 1) { r0e = 0x20 | (r0e & 0x1f) ^ (1 << u(5)); bus_write(0x0e, r0e); }
		else if (k == 2) { int c = 6 + u(3); bus_write(0x30 + c, u(256)); }
		else if (k == 3) { int c = 6 + u(3); bus_write(0x10 + c, u(256)); bus_write(0x20 + c, u(64)); }
		else if (k == 4) { r0e = 0x20; bus_write(0x0e, r0e); r0e = 0x20 | u(32); bus_write(0x0e, r0e); }
		else { r0e = 0x20 | u(32); bus_write(0x0e, r0e); }
	}
	void chaos_write()
	{
		int k = u(100);
		if (k < 85) bus_write(u(0x40), u(256));
		else if (k < 90) bus_write(0x40 + u(0xc0), u(256));
		else if (k < 95) bus_addr(u(256));
		else bus_data(u(256));
	}
	void env_event()
	{
		int c = u(9);
		if (p(0.5))
		{
			// custom instrument with chosen envelope
			int ar = p(0.2) ? 15 : (p(0.1) ? 0 : u(16));
			int mod = (p(0.5) ? 0x20 : 0) | (p(0.5) ? 0x10 : 0) | u(16) | (p(0.2) ? 0x80 : 0) | (p(0.2) ? 0x40 : 0);
			int car = (p(0.5) ? 0x20 : 0) | (p(0.5) ? 0x10 : 0) | u(16) | (p(0.2) ? 0x80 : 0) | (p(0.2) ? 0x40 : 0);
			bus_write(0, mod); bus_write(1, car);
			bus_write(2, u(256)); bus_write(3, u(256));
			bus_write(4, ar << 4 | u(16)); bus_write(5, (p(0.3) ? 15 : u(16)) << 4 | u(16));
			bus_write(6, u(256)); bus_write(7, u(256));
			r30[c] = u(16); bus_write(0x30 + c, r30[c]);
		}
		if (r20[c] & 0x10) note_off(c); else note_on(c);
	}

	enum { M_MUSIC, M_CHAOS, M_QUIET, M_BURST, M_TICK, M_ENV, M_RHY, M_RESET, M_NMODES };

	void segment(uint64_t max_samples)
	{
		int mode;
		uint32_t w = u(100);
		if (w < 30) mode = M_MUSIC;
		else if (w < 45) mode = M_CHAOS;
		else if (w < 53) mode = M_QUIET;
		else if (w < 63) mode = M_BURST;
		else if (w < 73) mode = M_TICK;
		else if (w < 87) mode = M_ENV;
		else if (w < 97) mode = M_RHY;
		else mode = M_RESET;
		if (!fixed && p(0.3))
		{
			static const int pers[] = { 2, 2, 3, 3, 4, 7, 10, 14 };
			ce_period = pers[u(8)];
			ce_jitter = p(0.3) ? u(3 * ce_period) : 0;
		}
		style = u(3);
		burst = 0;
		short_ok = (mode == M_TICK);
		glitch = p(0.1);
		stb_len_max = 1 + u(4);
		gap_max = 1 + u(8);
		if (style == 1) { cs_n = 0; }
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
			if (p(0.15)) { drain(); power_on(p(0.5)); }
			else { bus_reset(); for (int c = 0; c < 9; c++) { r20[c] = 0; r30[c] = 0; } r0e = 0; }
			drain();
			return;
		}
		while (samples < end)
		{
			uint64_t wait;   // samples until the next action
			switch (mode)
			{
				case M_MUSIC:
				{
					int k = u(100);
					if (k < 35) note_on(u(9));
					else if (k < 60) note_off(u(9));
					else if (k < 70) { int c = u(9); bus_write(0x10 + c, u(256)); }
					else if (k < 78) custom_tweak();
					else if (k < 88) rhythm_event();
					else if (k < 93) { int c = u(9); r30[c] = u(256); bus_write(0x30 + c, r30[c]); }
					else if (k < 97) { int c = u(9); note_off(c); note_on(c); }
					else custom_all();
					wait = p(0.5) ? u(40) : u(1500);
					break;
				}
				case M_CHAOS: chaos_write(); wait = p(0.3) ? 0 : u(200); break;
				case M_QUIET: wait = end - samples; break;
				case M_BURST:
				{
					// back-to-back writes at the contract's limit: one bus event per 9 clk (strobe 1 + gap 8)
					int n = (ce_period <= 3) ? 1 + u(2) : 2 + u(7);
					if (ce_period > 3 && p(0.5))
					{
						// start the burst at a sample tick, so it queues up behind the whole computation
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
					// one write strobe ending within a couple of clks of a tick
					drain();
					stb_len_max = 1;
					gap_max = 1;
					uint64_t dd = u(6);
					while (samples < end)
					{
						if (cecnt == 71 && next_ce >= clks && next_ce - clks <= dd) break;
						drive(); clock();
					}
					if (p(0.5)) { int c = u(9); note_on(c); } else chaos_write();
					wait = u(20);
					break;
				}
				case M_RHY:
				{
					if (!(r0e & 0x20) || p(0.05))
					{
						for (int c = 6; c < 9; c++)
						{
							bus_write(0x10 + c, u(256));
							r20[c] = (u(8) << 1) | u(2) | (p(0.2) ? 0x20 : 0) | (p(0.1) ? 0x10 : 0);
							bus_write(0x20 + c, r20[c]);
							r30[c] = p(0.5) ? (u(4) << 4 | u(4)) : u(256);   // often loud
							bus_write(0x30 + c, r30[c]);
						}
					}
					int k = u(10);
					if (k < 5) { r0e = 0x20 | u(32); bus_write(0x0e, r0e); }
					else if (k < 8) { r0e = 0x20 | ((r0e & 0x1f) ^ (1 << u(5))); bus_write(0x0e, r0e); }
					else if (k < 9) { int c = 6 + u(3); r30[c] = u(256); bus_write(0x30 + c, r30[c]); }
					else { r0e = u(32); bus_write(0x0e, r0e); }
					if (p(0.1)) custom_tweak();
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
	}

	// ---------------------------------------------------------------- directed
	void directed()
	{
		power_on(false);
		ce_period = 3; ce_jitter = 0; style = 0; glitch = 0; stb_len_max = 1; gap_max = 1;
		run_samples(3);
		// every instrument on every channel, both sustain settings, a few blocks, key on / hold / key off / release
		for (int instn = 0; instn < 16; instn++)
			for (int c = 0; c < 9; c++)
			{
				if (instn == 0) custom_all();
				bus_write(0x30 + c, instn << 4 | u(16));
				bus_write(0x10 + c, u(256));
				bus_write(0x20 + c, 0x10 | (c & 1) << 5 | (instn & 7) << 1 | u(2));
				run_samples(60 + u(200));
				bus_write(0x20 + c, (c & 1) << 5);
				run_samples(20 + u(300));
			}
		// rhythm: all 32 key combinations, then on / off toggles
		for (int c = 6; c < 9; c++) { bus_write(0x10 + c, u(256)); bus_write(0x20 + c, u(8) << 1 | u(2)); bus_write(0x30 + c, u(64)); }
		for (int k = 0; k < 32; k++) { bus_write(0x0e, 0x20 | k); run_samples(150 + u(300)); bus_write(0x0e, 0x20); run_samples(50 + u(200)); }
		bus_write(0x0e, 0x00);
		run_samples(500);
		// envelope sweep: AR 0..15 x KSR x two blocks, key on, key off in attack / decay / sustain, re-key in release
		for (int ar = 0; ar < 16; ar++)
			for (int ksr = 0; ksr < 2; ksr++)
				for (int bk = 0; bk < 2; bk++)
				{
					bus_write(0, 0x20 | ksr << 4 | 1); bus_write(1, 0x20 | ksr << 4 | 1);
					bus_write(2, 0x10); bus_write(3, 0x00);
					bus_write(4, ar << 4 | 4); bus_write(5, ar << 4 | 4);
					bus_write(6, 0x44); bus_write(7, 0x44);
					bus_write(0x30, 0x00);
					bus_write(0x10, 0x80);
					bus_write(0x20, 0x10 | (bk ? 7 : 1) << 1);
					run_samples(1 + u(30));
					bus_write(0x20, 0x00);
					run_samples(1 + u(30));
					bus_write(0x20, 0x10 | (bk ? 7 : 1) << 1);   // re-key: depress if att < 0x200
					run_samples(200 + u(200));
					bus_write(0x20, 0x00);
					run_samples(100);
				}
		// a key-on write landing at each clk offset -12 .. +12 from a tick (ce every 3 clks, no jitter)
		for (int off = -12; off <= 12; off++)
		{
			drain();
			while (cecnt > 40) { drive(); clock(); }
			while (cecnt < 50) { drive(); clock(); }
			int64_t tick = int64_t(next_ce) + int64_t(71 - cecnt) * ce_period;
			land_write(tick + off - 6, 0, 0x20 + (off & 7));
			land_write(tick + off, 1, 0x10 | (off & 7) << 1);
			run_samples(3);
		}
		// reactive boundary tests: key on when the carrier's attenuation is exactly 0x1fe / 0x1ff / 0x200 / 0x201, and a
		// prepare while both operators release at exactly 0x37f / 0x380 (the bench watches the reference state)
		bus_write(0x0e, 0x00);
		for (int t = 0; t < 6; t++)
		{
			static const int tgt[6] = { 0x1fe, 0x1ff, 0x200, 0x201, 0x37f, 0x380 };
			int c = t % 6;
			int instb[8] = { 0x20, 0x20, 0x00, 0x00, 0xf0, 0xf0, 0x0b, 0x0b };   // EG type 1, AR 15, SL 0, RR 11
			for (int r = 0; r < 8; r++) bus_write(r, instb[r]);
			bus_write(0x30 + c, 0x00);
			bus_write(0x10 + c, 0x00);
			bus_write(0x20 + c, 0x00);                                          // make sure the key-on is an edge
			run_samples(3);
			bus_write(0x20 + c, 0x10);
			drain();
			uint64_t lim0 = samples + 2000;                                     // (may depress first) until att = 0
			while (samples < lim0 && !(have_prev && prev.att[2 * c + 1] == 0 && prev.att[2 * c] == 0)) { drive(); clock(); }
			bus_write(0x20 + c, 0x00);                                          // release at rate 44: +1 every 2 samples
			drain();
			uint64_t lim = samples + 5000;
			while (samples < lim && !(have_prev && prev.att[2 * c + 1] == tgt[t] && prev.att[2 * c] == tgt[t])) { drive(); clock(); }
			if (getenv("YM_DBG")) printf("boundary %x: samples %" PRIu64 " att %x %x st %d %d\n", tgt[t], samples, prev.att[2 * c], prev.att[2 * c + 1], prev.egst[2 * c], prev.egst[2 * c + 1]);
			if (t < 4) bus_write(0x20 + c, 0x10);                               // key on at the boundary
			else bus_write(0x19, u(256));                                       // any write: prepare at the boundary
			run_samples(40);
			bus_write(0x20 + c, 0x00);
			run_samples(3000);
		}
		// /IC falling edge and a write strobe ending in the same clk (order: reset, then write), at offsets -2 .. +2
		// from a tick (offset 0: reset, write and tick in one clk)
		for (int off = -2; off <= 2; off++)
		{
			note_on(u(9));
			run_samples(30);
			drain();
			bus_addr(0x20 + u(9));
			drain();
			while (cecnt > 40) { drive(); clock(); }
			while (cecnt < 50) { drive(); clock(); }
			int64_t tick = int64_t(next_ce) + int64_t(71 - cecnt) * ce_period;
			while (int64_t(clks) < tick + off - 1) drive_hold(1);
			cs_n = 0; we_n = 0; a0 = 1; din = 0x10 | u(16);
			drive_hold(1);
			cs_n = 1; we_n = 1; ic_n = 0;                                       // both captured in this clk
			drive_hold(1);
			ic_n = 1;
			drive_hold(1);
			run_samples(50);
		}
		// device reset in each envelope state, then keep playing
		for (int k = 0; k < 40; k++)
		{
			note_on(u(9));
			run_samples(u(100));
			bus_reset();
			drain();
			run_samples(2 + u(50));
		}
		// a channel goes quiet in a write-free stretch: its active bit stays set (stale) until the periodic prepare
		// 4097 samples after the key-off write, which clears it
		{
			int instb[8] = { 0x20, 0x20, 0x00, 0x00, 0xf0, 0xf0, 0x0b, 0x0b };   // EG type 1, AR 15, SL 0, RR 11
			for (int r = 0; r < 8; r++) bus_write(r, instb[r]);
			bus_write(0x30, 0x00);
			bus_write(0x10, 0x80);
			bus_write(0x20, 0x10 | 4 << 1);
			run_samples(50);
			bus_write(0x20, 4 << 1);                                            // key off: quiet (>= 0x380) after ~1200 samples
		}
		// quiet stretch past several periodic prepares
		run_samples(3 * 4097 + 11);
	}
	void drive_hold(int n) { for (int k = 0; k < n; k++) { ce = 0; if (clks >= next_ce) { ce = 1; next_ce = clks + ce_period + u(ce_jitter + 1); } clock(); } }
	// a one-clk strobe whose end (the write) is captured by the clock() call with clks == at (bus idle)
	void land_write(int64_t at, int wa0, int wd)
	{
		while (int64_t(clks) < at - 1) drive_hold(1);
		cs_n = 0; we_n = 0; a0 = wa0; din = wd;
		drive_hold(1);
		cs_n = 1; we_n = 1;
		drive_hold(1);
	}

	// ---------------------------------------------------------------- report
	void report()
	{
		printf("RESULT samples=%" PRIu64 " clks=%" PRIu64 " mismatches=%" PRIu64 "\n", samples, clks, mism);
		printf("COV egst"); for (int k = 0; k < 5; k++) printf(" %s=%" PRIu64, EGN[k], cov.egst[k]); printf("\n");
		printf("COV trans"); for (int a = 0; a < 5; a++) for (int b = 0; b < 5; b++) printf(" %s>%s=%" PRIu64, EGN[a], EGN[b], cov.trans[a][b]); printf("\n");
		for (int st = 0; st < 5; st++) { printf("COV rate_%s", EGN[st]); for (int r = 0; r < 64; r++) printf(" %d=%" PRIu64, r, cov.rate[st][r]); printf("\n"); }
		printf("COV inst"); for (int k = 0; k < 19; k++) printf(" %d=%" PRIu64, k, cov.inst[k]); printf("\n");
		printf("COV fb"); for (int k = 0; k < 8; k++) printf(" %d=%" PRIu64, k, cov.fb[k]); printf("\n");
		printf("COV ws m0=%" PRIu64 " m1=%" PRIu64 " c0=%" PRIu64 " c1=%" PRIu64 "\n", cov.ws[0][0], cov.ws[0][1], cov.ws[1][0], cov.ws[1][1]);
		printf("COV am m0=%" PRIu64 " m1=%" PRIu64 " c0=%" PRIu64 " c1=%" PRIu64 "\n", cov.am[0][0], cov.am[0][1], cov.am[1][0], cov.am[1][1]);
		printf("COV pm m0=%" PRIu64 " m1=%" PRIu64 " c0=%" PRIu64 " c1=%" PRIu64 "\n", cov.pm[0][0], cov.pm[0][1], cov.pm[1][0], cov.pm[1][1]);
		printf("COV ksr m0=%" PRIu64 " m1=%" PRIu64 " c0=%" PRIu64 " c1=%" PRIu64 "\n", cov.ksr[0][0], cov.ksr[0][1], cov.ksr[1][0], cov.ksr[1][1]);
		printf("COV ksl"); for (int o = 0; o < 2; o++) for (int k = 0; k < 4; k++) printf(" %c%d=%" PRIu64, o ? 'c' : 'm', k, cov.ksl[o][k]); printf("\n");
		printf("COV egt 0=%" PRIu64 " 1=%" PRIu64 "\n", cov.egt[0], cov.egt[1]);
		printf("COV sus 0=%" PRIu64 " 1=%" PRIu64 "\n", cov.sus[0], cov.sus[1]);
		const char *nm[6] = { "mult", "ar", "dr", "sl", "rr", "vol" };
		uint64_t *arr[6] = { cov.mult, cov.ar, cov.dr, cov.sl, cov.rr, cov.vol };
		for (int t = 0; t < 6; t++) { printf("COV %s", nm[t]); for (int k = 0; k < 16; k++) printf(" %d=%" PRIu64, k, arr[t][k]); printf("\n"); }
		printf("COV blk"); for (int k = 0; k < 8; k++) printf(" %d=%" PRIu64, k, cov.blk[k]); printf("\n");
		printf("COV rhythm samples=%" PRIu64 " BD=%" PRIu64 " SD=%" PRIu64 " TOM=%" PRIu64 " TC=%" PRIu64 " HH=%" PRIu64 " act6=%" PRIu64 " act7=%" PRIu64 " act8=%" PRIu64 " clamp=%" PRIu64 "\n",
		       cov.rhy_samples, cov.rkey[0], cov.rkey[1], cov.rkey[2], cov.rkey[3], cov.rkey[4], cov.rhy_voice_active[0], cov.rhy_voice_active[1], cov.rhy_voice_active[2], cov.clamp_hits);
		printf("COV events keyon_dp=%" PRIu64 " keyon_at=%" PRIu64 " keyon_instant=%" PRIu64 " dp_to_at=%" PRIu64 " at_to_dc=%" PRIu64 " to_su=%" PRIu64 " keyoff=%" PRIu64 "\n",
		       cov.keyon_dp, cov.keyon_at, cov.keyon_inst62, cov.dp_to_at, cov.att_to_dc, cov.dc_to_su, cov.keyoff);
		printf("COV boundary keyon_1fe=%" PRIu64 " keyon_1ff=%" PRIu64 " keyon_200=%" PRIu64 " keyon_201=%" PRIu64 " prep_37f=%" PRIu64 " prep_380=%" PRIu64 "\n",
		       cov.keyon_att[0], cov.keyon_att[1], cov.keyon_att[2], cov.keyon_att[3], cov.prep_att[0], cov.prep_att[1]);
		printf("COV engine stale_active=%" PRIu64 " masked_nonquiet=%" PRIu64 " frozen_fb=%" PRIu64 " prep_by_count=%" PRIu64 " prep_by_write=%" PRIu64 " am_wraps=%" PRIu64 " pm_wraps=%" PRIu64
		       " prep_count_mask=%" PRIu64 "\n",
		       cov.stale_active, cov.masked_nonquiet, cov.fb_nonzero_frozen, cov.prep_count, cov.prep_mod, cov.am_wraps, cov.pm_wraps,
		       cov.prep_count_mask);
		uint64_t wa_reg = 0, wa_hi = 0, wa_used = 0;
		for (int a = 0; a < 256; a++) { if (a < 0x40) wa_reg += cov.wr_addr[a]; else wa_hi += cov.wr_addr[a]; }
		for (int a = 0; a < 0x40; a++) if (cov.wr_addr[a]) wa_used++;
		printf("COV bus resets=%" PRIu64 " poweron=%" PRIu64 " same_clk_tick=%" PRIu64 " clk_before_tick=%" PRIu64 " clk_after_tick=%" PRIu64 " during_sample=%" PRIu64 "\n",
		       cov.resets, cov.por, cov.ev_same_tick, cov.ev_tick_m1, cov.ev_tick_p1, cov.ev_busy);
		printf("COV bus2 reset_and_write=%" PRIu64 " reset_write_tick=%" PRIu64 "\n", cov.ev_rs_wr, cov.ev_rs_wr_tk);
		printf("COV out mo=%d..%d ro=%d..%d\n", cov.mo_min, cov.mo_max, cov.ro_min, cov.ro_max);
		printf("COV timing max_queue=%" PRIu64 " max_proc_clks=%" PRIu64 "\n", cov.max_q, cov.max_proc);
	}
};

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { printf("usage: %s rand <samples> <seed> [ce_period] [jitter] | directed <seed>\n", argv[0]); return 2; }
	std::string mode = argv[1];
	uint64_t seed = strtoull(mode == "rand" ? argv[3] : argv[2], nullptr, 0);
	Bench b(seed * 0x9e3779b97f4a7c15ull + 12345);
	if (mode == "directed")
	{
		b.directed();
		b.report();
		return b.mism ? 1 : 0;
	}
	uint64_t n = strtoull(argv[2], nullptr, 0);
	int fixed_p = argc > 4 ? atoi(argv[4]) : 0;
	int fixed_j = argc > 5 ? atoi(argv[5]) : 0;
	b.power_on(b.p(0.5));
	if (fixed_p) { b.ce_period = fixed_p; b.ce_jitter = fixed_j; b.fixed = 1; }
	while (b.samples < n)
		b.segment(n - b.samples);
	b.drain();
	b.run_samples(2);
	b.report();
	return b.mism ? 1 : 0;
}
