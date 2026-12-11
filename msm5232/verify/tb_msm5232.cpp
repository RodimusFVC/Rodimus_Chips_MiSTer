// tb_msm5232.cpp -- lockstep bench: msm5232 (Verilator) against MAME's own msm5232_device (ref_msm5232.h: msm5232.cpp
// compiled unmodified behind verify/shim/). Build defines: CLK_HZ and CAPS (the board the RTL parameters were made for).
//
// Time: the bench mirrors the chip's bus contract (README "Timing contract"): a write is the end of a cs_n / wr_n
// strobe (a / din of its last clk), a soft reset the rising edge of sreset, a sample tick every 16th ce after rst.
// Within one clk MAME sees: device_reset, write, then (if the clk has a tick) one sample generated. After each tick
// the bench keeps MAME's outputs and whole state; at the RTL's next sample_ce it compares them with the RTL's outputs
// and whole state (voice RAM, group registers, noise generator). The GATE pin is compared every clk.
// Exit 1 on the first mismatch.
//   music <samples> <seed>   key on / off on every voice (all pitches incl. 0x57, noise mode), rates, controls
//   chaos <samples> <seed>   any offset 0-15 with any data, short gaps, soft resets
//   env   <samples> <seed>   long holds: attack to full, decay / release to zero at every rate, ARM changes
//   edge  <samples> <seed>   writes / soft resets at every clk offset around the ticks, bursts at the queue limit
// Common options (after the seed): r<min>-<max> clk per ce (default 16-30), j = jitter (random ce spacing)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_msm5232.h"

#ifndef CLK_HZ
#define CLK_HZ 2000000
#endif
#ifndef CAPS
#define CAPS 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6
#endif

#define U(n) (top->tb_top__DOT__dut__DOT__##n)

static Vtb_top *top;
static msm5232_device *ref;
static const double caps[8] = { CAPS };
static unsigned long long n_clk = 0, n_samp = 0, n_wr = 0, n_sres = 0, n_cmp = 0, n_div = 0;
static unsigned max_busy = 0;

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); }
	unsigned r(unsigned n) { return next() % n; } };
static rng R;

// ---------------- MAME snapshot ----------------
struct vsnap { int mode, pitch, gf, tgcnt, tgcount, eg, counter, sect, egvol, arm, per, o16, o8, o4, o2; double ar, dr, rr; };
struct snap { int out[10]; float noise; vsnap v[8]; int ctl1, ctl2, en16[2], en8[2], en4[2], en2[2], ncnt, nrng, nclk; unsigned long long tick_clk; };
static std::deque<snap> pend;

static snap take()
{
	snap s;
	for (int i = 0; i < 10; i++) s.out[i] = ref->m_s.m_int[i];
	s.noise = ref->m_s.m_flt[10];
	for (int i = 0; i < 8; i++) {
		auto &x = ref->m_voi[i];
		s.v[i] = { x.mode, x.pitch, x.GF, x.TG_cnt, x.TG_count, x.eg, x.counter, x.eg_sect, x.egvol, x.eg_arm ? 1 : 0,
		           x.TG_count_period, x.TG_out16, x.TG_out8, x.TG_out4, x.TG_out2, x.ar_rate, x.dr_rate, x.rr_rate };
	}
	s.ctl1 = ref->m_control1; s.ctl2 = ref->m_control2;
	for (int g = 0; g < 2; g++) { s.en16[g] = ref->m_EN_out16[g]; s.en8[g] = ref->m_EN_out8[g]; s.en4[g] = ref->m_EN_out4[g]; s.en2[g] = ref->m_EN_out2[g]; }
	s.ncnt = ref->m_noise_cnt; s.nrng = ref->m_noise_rng; s.nclk = ref->m_noise_clocks & 15;
	s.tick_clk = n_clk;
	return s;
}

// ---------------- RTL state access ----------------
static const int CW = [] { int w = 0; while ((1 << w) < CLK_HZ / 16 + 1) w++; return w; }();
static unsigned long long vbits(int i, int lsb, int n)
{
	unsigned long long r = 0;
	for (int k = 0; k < n; k++) { const int b = lsb + k; r |= (unsigned long long)((U(vram)[i][b / 32] >> (b % 32)) & 1) << k; }
	return r;
}

static void fail(const char *what, long long rtl, long long mame, int idx = -1)
{
	printf("MISMATCH %s%s%d: rtl %lld mame %lld (clock %llu, sample %llu)\n", what, idx >= 0 ? " #" : "", idx, rtl, mame, n_clk, n_samp);
	exit(1);
}
#define CHK(what, r, m, i) do { n_cmp++; if ((long long)(r) != (long long)(m)) fail(what, (long long)(r), (long long)(m), i); } while (0)

static int duty_k(int i) { return (i & 4) ? (i & ~2) : i; }
static int sext14(int v) { return (v & 0x2000) ? v - 0x4000 : v; }

static void compare_sample(const snap &s)
{
	const int outs[10] = { sext14(top->g1_2), sext14(top->g1_4), sext14(top->g1_8), sext14(top->g1_16),
	                       sext14(top->g2_2), sext14(top->g2_4), sext14(top->g2_8), sext14(top->g2_16),
	                       sext14(top->solo8), sext14(top->solo16) };
	for (int i = 0; i < 10; i++) CHK("output", outs[i], s.out[i], i);
	CHK("noise output", top->noise, s.noise == 1.0f ? 1 : 0, -1);
	for (int i = 0; i < 8; i++) {
		const vsnap &m = s.v[i];
		const int g = i >> 2;
		const int B_CNT = 0, B_EG = CW, B_TGT = CW + 16, B_TGC = CW + 36, B_GF = CW + 44, B_SEC = CW + 45, B_MOD = CW + 47, B_PIT = CW + 48;
		CHK("voice counter", vbits(i, B_CNT, CW), m.counter, i);
		CHK("voice eg", vbits(i, B_EG, 16), m.eg, i);
		CHK("voice egvol", vbits(i, B_EG, 16) >> 4, m.egvol, i);
		CHK("voice TG_count", vbits(i, B_TGT, 20), m.tgcount, i);
		CHK("voice TG_cnt", vbits(i, B_TGC, 8), m.tgcnt, i);
		CHK("voice GF", vbits(i, B_GF, 1), m.gf, i);
		const int sec = (int)vbits(i, B_SEC, 2);
		CHK("voice eg_sect", sec == 3 ? -1 : sec, m.sect, i);
		CHK("voice mode", vbits(i, B_MOD, 1), m.mode, i);
		const int pit = (int)vbits(i, B_PIT, 7);
		CHK("voice pitch", pit, m.pitch, i);
		// MAME's derived tone fields are a function of the pitch (MSM5232_ROM): checks the RTL pitch -> ROM path
		const unsigned pg = MSM5232_ROM[pit];
		CHK("voice TG_count_period", (int)((pg & 0x1ff) * ref->m_UpdateStep / 2), m.per, i);
		int n = (pg >> 9) & 7;
		CHK("voice TG_out16", 1 << n, m.o16, i); n = n ? n - 1 : 0;
		CHK("voice TG_out8", 1 << n, m.o8, i);   n = n ? n - 1 : 0;
		CHK("voice TG_out4", 1 << n, m.o4, i);   n = n ? n - 1 : 0;
		CHK("voice TG_out2", 1 << n, m.o2, i);
		CHK("voice eg_arm", U(arm)[g], m.arm, i);
		n_cmp++;
		if (m.ar != ref->m_ar_tbl[U(ar_idx)[g]] * caps[i]) fail("voice ar_rate (rtl index)", U(ar_idx)[g], -1, i);
		if (m.dr != ref->m_dr_tbl[U(dr_idx)[g]] * caps[i]) fail("voice dr_rate (rtl index)", U(dr_idx)[g], -1, i);
		if (m.rr != ref->m_dr_tbl[0] * caps[i]) fail("voice rr_rate", 0, -1, i);
	}
	CHK("control1", U(ctl)[0], s.ctl1, -1);
	CHK("control2", U(ctl)[1], s.ctl2, -1);
	for (int g = 0; g < 2; g++) {
		CHK("EN_out16", (U(ctl)[g] & 1) ? -1 : 0, s.en16[g], g);
		CHK("EN_out8",  (U(ctl)[g] & 2) ? -1 : 0, s.en8[g], g);
		CHK("EN_out4",  (U(ctl)[g] & 4) ? -1 : 0, s.en4[g], g);
		CHK("EN_out2",  (U(ctl)[g] & 8) ? -1 : 0, s.en2[g], g);
	}
	CHK("noise_cnt", U(noise_cnt), s.ncnt, -1);
	CHK("noise_rng", U(noise_rng), s.nrng, -1);
	CHK("noise_clocks & 15", U(noise_clk), s.nclk, -1);
}

// ---------------- coverage (from MAME's side: what the reference did, so a hole = stimulus never reached it) ------
#include <map>
static std::map<std::string, unsigned long long> cov;
static int ar_w[2] = { 0, 0 }, dr_w[2] = { 0, 0 };     // last rate indices written (kept by device_reset)
static void cov_bins_init()
{
	char b[64];
	for (int i = 0; i < 8; i++) { snprintf(b, sizeof b, "attack_step_ar%d", i); cov[b]; }
	for (int i = 0; i < 16; i++) { snprintf(b, sizeof b, "decay_step_dr%d", i); cov[b]; }
	for (int i = 0; i < 4; i++) { snprintf(b, sizeof b, "tg_increments_%d", i); cov[b]; }
	for (int i = 0; i < 10; i++) { snprintf(b, sizeof b, "output%d_nonzero", i); cov[b]; }
	for (const char *n : { "release_step", "attack_to_decay", "decay_to_idle", "release_to_idle", "rearm_decay_to_attack",
	                       "keyon_from_idle", "keyon_from_attack", "keyon_from_decay", "keyon_from_release",
	                       "keyoff_arm0", "keyoff_arm1", "eg_reaches_32768", "eg_reaches_0", "attack_held_arm1",
	                       "noise_voice_sounding", "noise_level_change", "gate_toggle", "ignored_offset",
	                       "soft_reset_voice_active", "noise_output_1" })
		cov[n];
}
static void cov_write(int a, int d)
{
	if (a >= 14) { cov["ignored_offset"]++; return; }
	if (a == 8 || a == 9) ar_w[a & 1] = d & 7;
	if (a == 10 || a == 11) dr_w[a & 1] = d & 15;
	if (a == 12 || a == 13) {
		for (int i = 0; i < 4; i++) if ((d & 0x10) && ref->m_voi[(a & 1) * 4 + i].eg_sect == 1) cov["rearm_decay_to_attack"]++;
	}
	if (a < 8) {
		const int s = ref->m_voi[a].eg_sect;
		if (d & 0x80) cov[s == -1 ? "keyon_from_idle" : s == 0 ? "keyon_from_attack" : s == 1 ? "keyon_from_decay" : "keyon_from_release"]++;
		else cov[ref->m_voi[a].eg_arm ? "keyoff_arm1" : "keyoff_arm0"]++;
	}
}
struct vprev { int sect, eg, cnt, tgcnt, mode; };
static void cov_sample(const vprev *p)
{
	char b[64];
	for (int i = 0; i < 8; i++) {
		const auto &x = ref->m_voi[i];
		const int g = i >> 2;
		if (p[i].sect == 0 && x.eg > p[i].eg) { snprintf(b, sizeof b, "attack_step_ar%d", ar_w[g]); cov[b]++; }
		if (p[i].sect == 1 && x.eg < p[i].eg) { snprintf(b, sizeof b, "decay_step_dr%d", dr_w[g]); cov[b]++; }
		if (p[i].sect == 2 && x.eg < p[i].eg) cov["release_step"]++;
		if (p[i].sect == 0 && x.eg_sect == 1) cov["attack_to_decay"]++;
		if (p[i].sect == 1 && x.eg_sect == -1) cov["decay_to_idle"]++;
		if (p[i].sect == 2 && x.eg_sect == -1) cov["release_to_idle"]++;
		if (p[i].eg < 32768 && x.eg == 32768) cov["eg_reaches_32768"]++;
		if (p[i].eg > 0 && x.eg == 0) cov["eg_reaches_0"]++;
		if (p[i].sect == 0 && x.eg_sect == 0 && x.eg == 32768 && x.eg_arm) cov["attack_held_arm1"]++;
		if (x.mode == 0 && p[i].mode == 0) { snprintf(b, sizeof b, "tg_increments_%d", (x.TG_cnt - p[i].tgcnt) & 0xff); if ((x.TG_cnt - p[i].tgcnt & 0xff) < 4) cov[b]++; }
		if (x.mode == 1 && x.egvol > 0) cov["noise_voice_sounding"]++;
	}
	for (int i = 0; i < 10; i++) if (ref->m_s.m_int[i]) { snprintf(b, sizeof b, "output%d_nonzero", i); cov[b]++; }
	if (ref->m_s.m_flt[10] == 1.0f) cov["noise_output_1"]++;
}

// ---------------- clock / bus driver ----------------
static unsigned rmin = 16, rmax = 30;
static bool jitter = false;
static unsigned ce_gap = 0, ce_period = 24;
static bool ce_off = false;            // end of run: no more ticks, drain the RTL
// bus mirror (the chip's contract)
static int m_strobe_d = 0, m_sres_d = 0, m_a = 0, m_d = 0, m_tick = 0, gate_prev = 0;

static void step(int cs_n, int wr_n, int a, int d, int sres)
{
	// ce schedule
	int ce = 0;
	if (!ce_off) {
		if (ce_gap == 0) { ce = 1; ce_gap = jitter ? (rmin + R.r(rmax - rmin + 1)) : ce_period; }
		ce_gap--;
	}
	top->ce = ce; top->cs_n = cs_n; top->wr_n = wr_n; top->a = a; top->din = d; top->sreset = sres; top->rst = 0;
	top->clk = 0; top->eval();
	top->clk = 1; top->eval();
	n_clk++;
	// mirror: events of this clk in MAME order
	const int strobe = !cs_n && !wr_n;
	const int ev_w = m_strobe_d && !strobe, ev_s = sres && !m_sres_d;
	const int tick = ce && m_tick == 15;
	if (ev_s) {
		for (int i = 0; i < 8; i++) if (ref->m_voi[i].eg_sect != -1) { cov["soft_reset_voice_active"]++; break; }
		ref->device_reset(); n_sres++;
	}
	if (ev_w) { cov_write(m_a, m_d); ref->write(m_a, m_d); n_wr++; }
	if (tick) {
		vprev p[8];
		for (int i = 0; i < 8; i++) p[i] = { ref->m_voi[i].eg_sect, ref->m_voi[i].eg, ref->m_voi[i].counter, ref->m_voi[i].TG_cnt, ref->m_voi[i].mode };
		const int clk0 = ref->m_noise_clocks;
		ref_sample(*ref);
		cov_sample(p);
		if (ref->m_noise_clocks != clk0) cov["noise_level_change"]++;
		pend.push_back(take());
	}
	if (ref->m_gate != gate_prev) { cov["gate_toggle"]++; gate_prev = ref->m_gate; }
	if (strobe) { m_a = a; m_d = d; }
	m_strobe_d = strobe; m_sres_d = sres;
	if (ce) m_tick = (m_tick + 1) & 15;
	top->clk = 0; top->eval();
	n_cmp++;
	if (top->gate != ref->m_gate) fail("gate", top->gate, ref->m_gate);
	if (top->ovf) fail("ovf (event queue overflow)", 1, 0);
	if (top->sample_ce) {
		if (pend.empty()) fail("sample_ce without a MAME sample", 1, 0);
		const unsigned busy = (unsigned)(n_clk - pend.front().tick_clk);
		if (busy > max_busy) max_busy = busy;
		compare_sample(pend.front());
		pend.pop_front();
		n_samp++;
	}
	if (U(st) == 8 /* S_DIV */ && U(dv_i) == 0) n_div++;
}

static void idle(unsigned n) { for (unsigned i = 0; i < n; i++) step(1, 1, R.r(16), R.r(256), 0); }

// one write: strobe of 1-3 clks, a / din garbage before the last strobe clk
static void bus_write(int a, int d)
{
	const unsigned len = 1 + R.r(3);
	for (unsigned i = 0; i + 1 < len; i++) step(R.r(2) ? 0 : 0, 0, R.r(16), R.r(256), 0);
	step(0, 0, a, d, 0);
	// strobe end: one or both pins go high
	const unsigned k = R.r(3);
	step(k == 0 ? 1 : 0, k == 1 ? 0 : 1, R.r(16), R.r(256), 0);
	if (k == 1) step(1, 1, R.r(16), R.r(256), 0);   // (k == 1: cs_n low, wr_n high for one clk, then both high)
}
// a write followed by >= 32 clks: keeps any stream of writes within the contract (<= 7 events per computation)
static void wr(int a, int d) { bus_write(a, d); idle(32 + R.r(16)); }
static void soft_reset() { step(1, 1, 0, 0, 1); step(1, 1, 0, 0, 1); step(1, 1, 0, 0, 0); }

static void wait_samples(double n)
{
	const unsigned clks = (unsigned)(n * 16 * (jitter ? (rmin + rmax) / 2.0 : ce_period));
	idle(clks);
}

static int pitch_byte()
{
	const unsigned k = R.r(20);
	if (k == 0) return 0xd8 + R.r(40);           // noise mode
	if (k == 1) return 0x80 | 0x57;              // highest pitch (programmable counter 13)
	if (k == 2) return 0x80;                     // lowest
	return 0x80 | R.r(0x58);
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	if (argc < 4) { printf("usage: Vtb_top <mode> <samples> <seed> [r<min>-<max>] [j]\n"); return 2; }
	const std::string mode = argv[1];
	const unsigned long long nsamp = strtoull(argv[2], nullptr, 0);
	R.s = 0x9E3779B97F4A7C15ULL * (unsigned long long)(atoi(argv[3]) + 1);
	for (int i = 4; i < argc; i++) {
		if (argv[i][0] == 'r') sscanf(argv[i] + 1, "%u-%u", &rmin, &rmax);
		if (argv[i][0] == 'j') jitter = true;
	}
	ce_period = rmin + R.r(rmax - rmin + 1);
	ref = ref_create(CLK_HZ, caps);
	cov_bins_init();
	// power-on reset (several clks, as the fleet holds it)
	top->rst = 1; top->cs_n = 1; top->wr_n = 1; top->ce = 0; top->sreset = 0;
	for (int i = 0; i < 4; i++) { top->clk = 0; top->eval(); top->clk = 1; top->eval(); }
	top->rst = 0;

	auto done = [&] { return n_samp >= nsamp; };
	if (mode == "music") {
		while (!done()) {
			const unsigned k = R.r(100);
			if (k < 55) wr(R.r(8), pitch_byte());
			else if (k < 75) wr(R.r(8), R.r(0x80));                      // key off
			else if (k < 82) wr(8 + R.r(2), R.r(256));                   // attack rate
			else if (k < 89) wr(10 + R.r(2), R.r(256));                  // decay rate
			else if (k < 98) wr(12 + R.r(2), R.r(256));                  // control
			else if (k < 99) soft_reset();
			else wr(14 + R.r(2), R.r(256));                              // ignored offsets
			wait_samples(R.r(4) ? R.r(300) / 100.0 : R.r(4000) / 100.0);
		}
	} else if (mode == "chaos") {
		while (!done()) {
			if (R.r(400) == 0) soft_reset(); else bus_write(R.r(16), R.r(256));
			idle(R.r(4) ? 30 + R.r(200) : R.r(3000));
		}
	} else if (mode == "env") {
		// whole envelopes on every voice at once: per voice a little state machine driven by MAME's envelope state
		// (attack until full / VT, optional hold, ARM changes, key off, decay / release until idle, early re-keys)
		int phase[8] = { 0 }, wait[8] = { 0 };
		for (int g = 0; g < 2; g++) { wr(12 + g, 0x0f | (R.r(2) ? 0x10 : 0)); wr(8 + g, R.r(8)); wr(10 + g, R.r(16)); }
		while (!done()) {
			wait_samples(1 + R.r(20));
			for (int v = 0; v < 8 && !done(); v++) {
				const auto &x = ref->m_voi[v];
				const int g = v >> 2;
				if (wait[v] > 0) { wait[v]--; continue; }
				switch (phase[v]) {
				case 0:                                     // key on
					if (R.r(3) == 0) wr(8 + g, R.r(8));
					if (R.r(3) == 0) wr(10 + g, R.r(4) ? R.r(8) : R.r(16));   // R53 rates are very slow: fewer
					if (R.r(4) == 0) wr(12 + g, (R.r(256) & 0xe0) | 0x0f | (R.r(2) ? 0x10 : 0));
					wr(v, pitch_byte());
					phase[v] = 1;
					break;
				case 1:                                     // attack until full (ARM) or VT
					if (R.r(500) == 0) { phase[v] = 0; break; }               // early re-key
					if (x.eg_sect != 0 || x.eg == 32768) { phase[v] = 2; wait[v] = R.r(2) ? R.r(100) : 0; }
					break;
				case 2:                                     // optional ARM change, then key off
					if (R.r(3) == 0) wr(12 + g, (R.r(256) & 0xef) | (R.r(2) ? 0x10 : 0));
					wr(v, R.r(0x80));
					phase[v] = 3;
					break;
				case 3:                                     // decay / release until idle
					if (R.r(3000) == 0) { phase[v] = 0; break; }
					if (x.eg_sect == -1) phase[v] = 0;
					break;
				}
			}
		}
	} else if (mode == "edge") {
		while (!done()) {
			// wait for a tick, then act at an offset of -3..+3 clks from the next one
			const int off = (int)R.r(7) - 3;
			while (!(m_tick == 15 && ce_gap == 0)) idle(1);
			// next clk is a tick clk
			if (off < 0) { /* already past */ }
			idle((unsigned)(off + 3));
			if (R.r(10) == 0) soft_reset();
			else if (R.r(4) == 0) {
				const unsigned nb = 2 + R.r(6);                                 // burst: <= 7 events in one computation
				for (unsigned i = 0; i < nb; i++) { bus_write(R.r(14), R.r(256)); idle(R.r(8)); }
			} else bus_write(R.r(14), R.r(256));
			wait_samples(R.r(3) / 2.0);
		}
	} else {
		printf("unknown mode %s\n", mode.c_str());
		return 2;
	}
	ce_off = true;
	idle(4000);
	if (!pend.empty()) fail("MAME samples left without an RTL sample_ce", (long long)pend.size(), 0);
	printf("PASS %s clk %u: samples %llu, clocks %llu, writes %llu, soft resets %llu, divisions %llu, compares %llu, max busy %u clk, mismatches 0\n",
	       mode.c_str(), CLK_HZ, n_samp, n_clk, n_wr, n_sres, n_div, n_cmp, max_busy);
	printf("COV");
	for (auto &kv : cov) printf(" %s=%llu", kv.first.c_str(), kv.second);
	printf("\n");
	delete top;
	return 0;
}
