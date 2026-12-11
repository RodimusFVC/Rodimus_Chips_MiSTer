// tb_via.cpp — lockstep bench: rtl/via6522.sv (2 instances in tb_top.sv) vs via_ref.h (MAME transcription).
//
// Instance 0 gets ce every clock, instance 1 a random ce (phases of 15..100 %), with garbage on every bus / pin
// input during its non-ce clocks (the chip must sample only at ce). Each instance has its own reference.
// Compared:
//   every ce clock : dout (for the rs driven that clock, access or not) vs the reference's side-effect-free read
//                    after the cycle's timers (MAME read() with side_effects_disabled); on reads the reference's real
//                    read value must equal it too
//   every clock    : all chip outputs (pa_o / pa_oe / pb_o / pb_oe / ca2 / cb1 / cb2 and enables / irq_n) and the
//                    whole internal state (T1 / T2 / shift timers, T1 / T2 counts, SR state, registers, latches,
//                    pin trackers) vs the reference's MAME state mapped to the RTL's encoding
// First divergence: exit 1 with the last 16 VIA cycles. Coverage holes: exit 3. Reference sanity failures: exit 4.
//
// usage: Vtb_top [all|directed|random] [--seed S] [--seeds K] [--cycles N] [--ext-only]
//   --ext-only: compare only what the chip shows outside (dout, pins, enables, irq_n), not the internal state
#include "Vtb_top.h"
#include "verilated.h"
#include "via_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <functional>

static const int N = 2;
static const int DW = 320;
typedef via6522_ref::Pins Pins;

static std::mt19937_64 rng(1);
static inline uint64_t R() { return rng(); }
static inline bool P(double p) { return (R() % 1000000) < (uint64_t)(p * 1000000); }
static inline int RI(int n) { return int(R() % uint64_t(n)); }

// ---------------- internal state map (tb_top.sv dbg word, LSB first) ----------------
struct Field { const char *name; int w; };
static const Field DBG[] = {
	{"c1", 17}, {"t1tmr", 17}, {"t2tmr", 17}, {"c2f", 16}, {"pcnt", 16}, {"hi8", 8}, {"lo9", 9}, {"shtmr", 9},
	{"scnt", 4}, {"sdone", 1}, {"t2act", 1}, {"t1pb7", 1}, {"ca2p", 1}, {"sirq", 1}, {"sr", 8}, {"ifr", 7},
	{"ier", 7}, {"pcr", 8}, {"acr", 8}, {"ora", 8}, {"orb", 8}, {"ddra", 8}, {"ddrb", 8}, {"lat_a", 8},
	{"lat_b", 8}, {"t1ll", 8}, {"t1lh", 8}, {"t2ll", 8}, {"t2lh", 8}, {"in_a", 8}, {"in_b", 8}, {"in_ca1", 1},
	{"in_ca2", 1}, {"in_cb1", 1}, {"in_cb2", 1}, {"out_ca2", 1}, {"out_cb1", 1}, {"out_cb2", 1}};
static const int NF = sizeof DBG / sizeof DBG[0];

static uint64_t getbits(const uint32_t *w, int lsb, int width)
{
	uint64_t v = 0;
	for (int b = 0; b < width; b++) v |= uint64_t((w[(lsb + b) >> 5] >> ((lsb + b) & 31)) & 1) << b;
	return v;
}

static void expected(via6522_ref &r, uint64_t *e)
{
	int k = 0;
	e[k++] = r.counter1_next17();
	e[k++] = r.timer_reg(r.m_t1);
	e[k++] = r.timer_reg(r.m_t2);
	e[k++] = r.counter2_free_next();
	e[k++] = (r.m_t2ch << 8) | r.m_t2cl;
	u32 c8 = r.counter2_8bit_next();
	e[k++] = c8 >> 9;
	e[k++] = c8 & 0x1ff;
	e[k++] = r.timer_reg(r.m_shift_timer);
	e[k++] = r.m_shift_counter;
	e[k++] = r.m_shift_done;
	e[k++] = r.m_t2_active;
	e[k++] = r.m_t1_pb7 & 1;
	e[k++] = r.timer_reg(r.m_ca2_timer);
	e[k++] = r.timer_reg(r.m_shift_irq_timer);
	e[k++] = r.m_sr;
	e[k++] = r.m_ifr & 0x7f;
	e[k++] = r.m_ier & 0x7f;
	e[k++] = r.m_pcr;
	e[k++] = r.m_acr;
	e[k++] = r.m_out_a;
	e[k++] = r.m_out_b;
	e[k++] = r.m_ddr_a;
	e[k++] = r.m_ddr_b;
	e[k++] = r.m_latch_a;
	e[k++] = r.m_latch_b;
	e[k++] = r.m_t1ll;
	e[k++] = r.m_t1lh;
	e[k++] = r.m_t2ll;
	e[k++] = r.m_t2lh;
	e[k++] = r.m_in_a;
	e[k++] = r.m_in_b;
	e[k++] = r.m_in_ca1 & 1;
	e[k++] = r.m_in_ca2 & 1;
	e[k++] = r.m_in_cb1 & 1;
	e[k++] = r.m_in_cb2 & 1;
	e[k++] = r.m_out_ca2 & 1;
	e[k++] = r.m_out_cb1 & 1;
	e[k++] = r.m_out_cb2 & 1;
}

// ---------------- coverage ----------------
#define COV_LIST \
	X(t1_fire_os) X(t1_fire_fr) X(t1_fire_os_pb7) X(t1_fire_fr_pb7) X(t1_load_pb7) X(t1_latch0_fr) X(t1_anchor_uf) \
	X(t1_anchor_reload_ffff) X(t1_latchwr_fire) X(t1_rd_fire) X(t1_rd_clear) X(t1_acr_change_armed) X(t1_ffff_fire) \
	X(t2_fire_16) X(t2_fire_8) X(t2_rd_fire) X(t2_rd_clear) X(t2_rd_armed) X(t2_rd_free) X(t2_rd_8b_past) \
	X(pb6_dec) X(pb6_uf_act) X(pb6_uf_inact) X(t2ch_pb6) X(acr_to_pb6) X(acr_from_pb6_act) X(acr_from_pb6_inact) \
	X(acr_from_pb6_ffff) X(rule1_8b) X(rule1_visible) X(acr_8b_change_armed) \
	X(sh0) X(sh1) X(sh2) X(sh3) X(sh4) X(sh5) X(sh6) X(sh7) X(sh4_rot8) \
	X(srirq1) X(srirq2) X(srirq3) X(srirq5) X(srirq6) X(srirq7) \
	X(sr_rd_restart) X(sr_rd_norestart) X(srw0) X(srw1) X(srw2) X(srw3) X(srw4) X(srw5) X(srw6) X(srw7) \
	X(acr_srmode_running) X(acr_t2sr_idle) X(acr_off_cb1low) X(sirq_fire) X(double_shift) X(sh_blocked_tick) \
	X(ca1_neg) X(ca1_pos) X(cb1_neg) X(cb1_pos) X(ca2_in0) X(ca2_in1) X(ca2_in2) X(ca2_in3) \
	X(cb2_in0) X(cb2_in1) X(cb2_in2) X(cb2_in3) \
	X(ca2_hs_rd) X(ca2_hs_wr) X(ca2_hs_ca1) X(ca2_pulse_lo) X(ca2_pulse_end) X(cb2_hs_wr) X(cb2_hs_cb1) \
	X(cb2_pulse_lo) X(ca2_fix0) X(ca2_fix1) X(cb2_fix0) X(cb2_fix1) \
	X(lat_ca1) X(lat_cb1) X(lat_en_a) X(lat_en_b) X(pa_rd_wiredand) X(pb_rd_pb7) \
	X(irq_on) X(irq_off_ifr) X(irq_off_ier) X(irq_off_rd) X(ifr_multi_clear) \
	X(res_busy) X(res_cs) X(rst_busy) \
	X(rd0) X(rd1) X(rd2) X(rd3) X(rd4) X(rd5) X(rd6) X(rd7) X(rd8) X(rd9) X(rd10) X(rd11) X(rd12) X(rd13) X(rd14) X(rd15) \
	X(wr0) X(wr1) X(wr2) X(wr3) X(wr4) X(wr5) X(wr6) X(wr7) X(wr8) X(wr9) X(wr10) X(wr11) X(wr12) X(wr13) X(wr14) X(wr15)
enum {
#define X(n) C_##n,
	COV_LIST
#undef X
	C_COUNT };
static const char *CN[] = {
#define X(n) #n,
	COV_LIST
#undef X
};

// ---------------- instances ----------------
struct In { bool rst = false, ce = false, res = false, cs = false, rw = true; int rs = 0; u8 din = 0; Pins p; };

struct Drv {
	int focus = 0;                     // 0 T1, 1 T2, 2 SR, 3 handshake, 4 mix, 5 chaos
	double p_acc = 0.2, p_wr = 0.5, p_ce = 1.0, p_res = 0, p_rst = 0;
	double p_pin[6] = {};              // pa, pb, ca1, ca2, cb1, cb2 toggles per VIA cycle
	int cb1_per = 0, cb1_ctr = 0;      // external CB1 clock (0 = off)
	int pb6_per = 0, pb6_ctr = 0;      // PB6 pulse train (0 = off)
	int res_left = 0;
	int big = 0;                       // larger timer values this phase
};

struct Inst {
	via6522_ref *r = nullptr;
	In in;
	Pins pins;                         // current pin levels (held between VIA cycles)
	Drv d;
	uint64_t cov[C_COUNT] = {};
	uint64_t vcyc = 0;                 // VIA cycles
	struct H { uint64_t cyc, vc; In in; u8 pk; };
	H hist[16]; unsigned hn = 0;
};

static Inst I[N];
static Vtb_top *top;
static uint64_t clk_n = 0;
static bool ext_only = false;      // --ext-only: compare dout / pins / irq_n only (no internal state)

static void dump_and_die(int i, const char *what, uint64_t rtl, uint64_t ref)
{
	Inst &x = I[i];
	fprintf(stderr, "DIVERGENCE clk %llu inst %d (VIA cycle %llu): %s rtl %llx ref %llx\n", (unsigned long long)clk_n, i,
	        (unsigned long long)x.vcyc, what, (unsigned long long)rtl, (unsigned long long)ref);
	via6522_ref &r = *x.r;
	fprintf(stderr, "  ref: acr %02x pcr %02x ifr %02x ier %02x sr %02x cnt %d done %d t1 %u t2 %u sh %u t2act %d\n",
	        r.m_acr, r.m_pcr, r.m_ifr, r.m_ier, r.m_sr, r.m_shift_counter, r.m_shift_done, r.timer_reg(r.m_t1),
	        r.timer_reg(r.m_t2), r.timer_reg(r.m_shift_timer), r.m_t2_active);
	fprintf(stderr, "  last VIA cycles (inputs, peek):\n");
	for (unsigned k = 0; k < 16; k++) {
		const Inst::H &h = x.hist[(x.hn + k) & 15];
		fprintf(stderr, "   clk %8llu vc %8llu rst %d res %d cs %d rw %d rs %2d din %02x | pa %02x pb %02x ca1 %d ca2 %d cb1 %d cb2 %d | peek %02x\n",
		        (unsigned long long)h.cyc, (unsigned long long)h.vc, h.in.rst, h.in.res, h.in.cs, h.in.rw, h.in.rs, h.in.din,
		        h.in.p.pa, h.in.p.pb, h.in.p.ca1, h.in.p.ca2, h.in.p.cb1, h.in.p.cb2, h.pk);
	}
	exit(1);
}

static void ref_fail(int i, const char *what)
{
	fprintf(stderr, "REFERENCE SANITY clk %llu inst %d: %s\n", (unsigned long long)clk_n, i, what);
	exit(4);
}

static inline int srmode(u8 acr) { return (acr >> 2) & 7; }

// coverage that needs the state between the reference's steps
struct Pre { u8 acr, pcr, ifr, ier; int out_ca2, out_cb2, out_cb1, irq; bool sh_never, t1_armed, t2_act, t2_armed;
             u8 t2cl, t2ch, in_b; int in_ca1, in_cb1, in_ca2, in_cb2; u64 tf, r1; u64 sh_all; };

static u64 shifts_all(const via6522_ref &r) { u64 s = 0; for (int m = 0; m < 8; m++) s += r.obs_shift[m]; return s; }

static Pre snap(const via6522_ref &r)
{
	Pre p;
	p.acr = r.m_acr; p.pcr = r.m_pcr; p.ifr = r.m_ifr; p.ier = r.m_ier; p.out_ca2 = r.m_out_ca2; p.out_cb2 = r.m_out_cb2;
	p.out_cb1 = r.m_out_cb1; p.irq = r.cb_irq; p.sh_never = r.m_shift_timer.is_never(); p.t1_armed = !r.m_t1.is_never();
	p.t2_act = r.m_t2_active; p.t2_armed = !r.m_t2.is_never(); p.t2cl = r.m_t2cl; p.t2ch = r.m_t2ch; p.in_b = r.m_in_b;
	p.in_ca1 = r.m_in_ca1; p.in_cb1 = r.m_in_cb1; p.in_ca2 = r.m_in_ca2; p.in_cb2 = r.m_in_cb2;
	p.tf = r.t2_time_future; p.r1 = r.pure_mame_t2_differs; p.sh_all = shifts_all(r);
	return p;
}

// one fabric clock for every instance
static void step()
{
	top->clk = 0;
	CData rst = 0, ce = 0, res = 0, cs = 0, rw = 0, ca1 = 0, ca2 = 0, cb1 = 0, cb2 = 0;
	SData rs = 0, din = 0, pa = 0, pb = 0;
	for (int i = 0; i < N; i++) {
		const In &v = I[i].in;
		rst |= CData(v.rst) << i; ce |= CData(v.ce) << i; res |= CData(v.res) << i; cs |= CData(v.cs) << i;
		rw |= CData(v.rw) << i; rs |= SData(v.rs & 15) << (i * 4); din |= SData(v.din) << (i * 8);
		pa |= SData(v.p.pa) << (i * 8); pb |= SData(v.p.pb) << (i * 8);
		ca1 |= CData(v.p.ca1 & 1) << i; ca2 |= CData(v.p.ca2 & 1) << i; cb1 |= CData(v.p.cb1 & 1) << i;
		cb2 |= CData(v.p.cb2 & 1) << i;
	}
	top->rst = rst; top->ce = ce; top->res = res; top->cs = cs; top->rw = rw; top->rs = rs; top->din = din;
	top->pa_i = pa; top->pb_i = pb; top->ca1 = ca1; top->ca2_i = ca2; top->cb1_i = cb1; top->cb2_i = cb2;
	top->eval();

	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		via6522_ref &r = *x.r;
		const In &v = x.in;
		uint64_t *c = x.cov;
		if (v.rst) {
			if (!r.m_t1.is_never()) c[C_rst_busy]++;
			continue;
		}
		if (!v.ce) continue;
		x.vcyc++;
		// ---- step 1: timers
		Pre p0 = snap(r);
		u32 c1_now = r.counter1_17(r.now + 1);           // T1 count at the cycle about to run
		r.begin_cycle();
		int fm = r.fired_mask;
		if (fm & 1) {
			bool fr = p0.acr & 0x40, pb7 = p0.acr & 0x80;
			c[fr ? (pb7 ? C_t1_fire_fr_pb7 : C_t1_fire_fr) : (pb7 ? C_t1_fire_os_pb7 : C_t1_fire_os)]++;
			if (fr && r.m_t1ll == 0 && r.m_t1lh == 0) c[C_t1_latch0_fr]++;
			if (r.m_t1ll == 0xff && r.m_t1lh == 0xff) c[C_t1_ffff_fire]++;
		}
		if (fm & 2) c[t2_shifter_clocked(p0.acr) ? C_t2_fire_8 : C_t2_fire_16]++;
		if (fm & 4) c[C_ca2_pulse_end]++;
		if (fm & 32) c[C_sirq_fire]++;
		if ((fm & 16) && p0.sh_all == shifts_all(r) && srmode(p0.acr) != 0 && r.m_out_cb1 == p0.out_cb1) c[C_sh_blocked_tick]++;
		u64 sh_after_timers = shifts_all(r);
		u8 pk = r.peek(v.rs);
		Inst::H &h = x.hist[x.hn++ & 15];
		h = {clk_n, x.vcyc, v, pk};
		u8 dv = u8(top->dout >> (i * 8));
		if (dv != pk) dump_and_die(i, "dout", dv, pk);
		// ---- step 2: access
		Pre p1 = snap(r);
		bool acc = v.cs && !v.res;
		if (acc) {
			c[(v.rw ? C_rd0 : C_wr0) + v.rs]++;
			if (v.rw) {
				if ((fm & 1) && (v.rs == 4 || v.rs == 5)) c[C_t1_rd_fire]++;
				if ((fm & 2) && (v.rs == 8 || v.rs == 9)) c[C_t2_rd_fire]++;
				if (v.rs == 4 && (p1.ifr & 0x40)) c[C_t1_rd_clear]++;
				if (v.rs == 8 && (p1.ifr & 0x20)) c[C_t2_rd_clear]++;
				if ((v.rs == 8 || v.rs == 9) && !(p1.acr & 0x20)) {
					if (t2_shifter_clocked(p1.acr)) {
						bool uf; (void)uf;
						s64 t = r.now - r.m_t2_load - 1;
						if (t > s64(r.m_t2_start & 0xff)) c[C_t2_rd_8b_past]++;
					} else if (p1.t2_act && p1.t2_armed) c[C_t2_rd_armed]++;
					else c[C_t2_rd_free]++;
				}
				if (v.rs == 10) {
					bool ext = srmode(p1.acr) == 3 || srmode(p1.acr) == 7;
					c[(ext || (p1.ifr & 4) || (r.m_shift_done && srmode(p1.acr) != 0)) ? C_sr_rd_restart : C_sr_rd_norestart]++;
				}
				if ((v.rs == 1 || v.rs == 15) && !(p1.acr & 1) && (r.m_ddr_a & ~r.m_in_a & r.m_out_a)) c[C_pa_rd_wiredand]++;
				if (v.rs == 0 && (p1.acr & 0x80) && !(p1.acr & 2)) c[C_pb_rd_pb7]++;
				if (v.rs == 1 && p1.out_ca2 && (p1.pcr & 0x0c) == 0x08) c[C_ca2_hs_rd]++;
			} else {
				if (v.rs == 4 || v.rs == 6 || v.rs == 7) {
					if ((fm & 1)) c[C_t1_latchwr_fire]++;
					if (c1_now == 0x1ffff) c[C_t1_anchor_uf]++;
					if (c1_now == 0x0ffff) c[C_t1_anchor_reload_ffff]++;
				}
				if (v.rs == 5 && (p1.acr & 0x80)) c[C_t1_load_pb7]++;
				if (v.rs == 9 && (p1.acr & 0x20)) c[C_t2ch_pb6]++;
				if (v.rs == 10) c[C_srw0 + srmode(p1.acr)]++;
				if (v.rs == 8 && t2_shifter_clocked(p1.acr)) c[C_rule1_8b]++;
				if (v.rs == 1 && p1.out_ca2 && (p1.pcr & 0x0c) == 0x08) c[C_ca2_hs_wr]++;
				if (v.rs == 1 && p1.out_ca2 && (p1.pcr & 0x0e) == 0x0a) c[C_ca2_pulse_lo]++;
				if (v.rs == 0 && p1.out_cb2 && (p1.pcr & 0xe0) == 0x80) c[C_cb2_hs_wr]++;
				if (v.rs == 0 && p1.out_cb2 && (p1.pcr & 0xe0) == 0xa0) c[C_cb2_pulse_lo]++;
				if (v.rs == 12) {
					if ((v.din & 0x0e) == 0x0c) c[C_ca2_fix0]++;
					if ((v.din & 0x0e) == 0x0e) c[C_ca2_fix1]++;
					if ((v.din & 0xe0) == 0xc0) c[C_cb2_fix0]++;
					if ((v.din & 0xe0) == 0xe0) c[C_cb2_fix1]++;
				}
				if (v.rs == 13 && __builtin_popcount(p1.ifr & v.din & 0x7f) >= 2) c[C_ifr_multi_clear]++;
				if (v.rs == 11) {
					u8 d = v.din;
					if (((p1.acr ^ d) & 0xc0) && p1.t1_armed) c[C_t1_acr_change_armed]++;
					if (((p1.acr ^ d) & 0x20)) {
						if (d & 0x20) c[C_acr_to_pb6]++;
						else c[p1.t2_act ? C_acr_from_pb6_act : C_acr_from_pb6_inact]++;
					}
					if (t2_shifter_clocked(p1.acr) != t2_shifter_clocked(d) && p1.t2_armed) c[C_acr_8b_change_armed]++;
					if (((p1.acr ^ d) & 0x1c) && !p1.sh_never) c[C_acr_srmode_running]++;
					if ((srmode(d) == 1 || srmode(d) == 4 || srmode(d) == 5) && p1.sh_never) c[C_acr_t2sr_idle]++;
					if (srmode(d) == 0 && !p1.out_cb1) c[C_acr_off_cb1low]++;
					if (!(p1.acr & 1) && (d & 1)) c[C_lat_en_a]++;
					if (!(p1.acr & 2) && (d & 2)) c[C_lat_en_b]++;
				}
			}
		}
		if (v.res && v.cs) c[C_res_cs]++;
		if (v.res && (!r.m_t1.is_never() || !r.m_shift_timer.is_never() || !r.m_t2.is_never())) c[C_res_busy]++;
		int rd = r.do_access(v.res, v.cs, v.rw, v.rs, v.din);
		if (rd >= 0 && rd != pk) ref_fail(i, "read value != side-effect-free read");
		if (acc && p1.irq && !r.cb_irq) c[v.rw ? C_irq_off_rd : (v.rs == 14 ? C_irq_off_ier : C_irq_off_ifr)]++;
		if (r.t2_time_future != p1.tf) c[C_acr_from_pb6_ffff]++;
		if (r.pure_mame_t2_differs != p1.r1) c[C_rule1_visible]++;
		// ---- step 3: pins
		Pre p2 = snap(r);
		r.do_pins(v.p);
		if ((p2.in_b & ~v.p.pb & 0x40) && (p2.acr & 0x20)) {
			c[C_pb6_dec]++;
			if (p2.t2cl == 0 && p2.t2ch == 0) c[p2.t2_act ? C_pb6_uf_act : C_pb6_uf_inact]++;
		}
		if (v.p.ca1 != p2.in_ca1 && v.p.ca1 == (p2.pcr & 1)) {
			c[v.p.ca1 ? C_ca1_pos : C_ca1_neg]++;
			if (p2.acr & 1) c[C_lat_ca1]++;
			if (!p2.out_ca2 && (p2.pcr & 0x0c) == 0x08) c[C_ca2_hs_ca1]++;
		}
		if (v.p.cb1 != p2.in_cb1 && v.p.cb1 == ((p2.pcr >> 4) & 1)) {
			c[v.p.cb1 ? C_cb1_pos : C_cb1_neg]++;
			if (p2.acr & 2) c[C_lat_cb1]++;
			if (!p2.out_cb2 && (p2.pcr & 0xc0) == 0x80) c[C_cb2_hs_cb1]++;
		}
		if (v.p.ca2 != p2.in_ca2 && !(p2.pcr & 8) && ((r.m_ifr & 1) && !(p2.ifr & 1))) c[C_ca2_in0 + ((p2.pcr >> 1) & 3)]++;
		if (v.p.cb2 != p2.in_cb2 && !(p2.pcr & 0x80) && ((r.m_ifr & 8) && !(p2.ifr & 8))) c[C_cb2_in0 + ((p2.pcr >> 5) & 3)]++;
		if (shifts_all(r) != p2.sh_all && sh_after_timers != p0.sh_all) c[C_double_shift]++;
		if (v.res) r.device_reset();
		if (!p0.irq && r.cb_irq) c[C_irq_on]++;
	}

	top->clk = 1;
	top->eval();
	clk_n++;

	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		via6522_ref &r = *x.r;
		if (x.in.rst) r.power_on(x.in.p);
		// outputs
		if (u8(top->pa_o >> (i * 8)) != r.read_pa()) dump_and_die(i, "pa_o", u8(top->pa_o >> (i * 8)), r.read_pa());
		if (u8(top->pa_oe >> (i * 8)) != r.m_ddr_a) dump_and_die(i, "pa_oe", u8(top->pa_oe >> (i * 8)), r.m_ddr_a);
		if (u8(top->pb_o >> (i * 8)) != r.read_pb()) dump_and_die(i, "pb_o", u8(top->pb_o >> (i * 8)), r.read_pb());
		u8 pboe = r.m_ddr_b | (r.m_acr & 0x80);
		if (u8(top->pb_oe >> (i * 8)) != pboe) dump_and_die(i, "pb_oe", u8(top->pb_oe >> (i * 8)), pboe);
		if (((top->ca2_o >> i) & 1) != unsigned(r.m_out_ca2)) dump_and_die(i, "ca2_o", (top->ca2_o >> i) & 1, r.m_out_ca2);
		if (((top->cb1_o >> i) & 1) != unsigned(r.m_out_cb1)) dump_and_die(i, "cb1_o", (top->cb1_o >> i) & 1, r.m_out_cb1);
		if (((top->cb2_o >> i) & 1) != unsigned(r.m_out_cb2)) dump_and_die(i, "cb2_o", (top->cb2_o >> i) & 1, r.m_out_cb2);
		unsigned ca2oe = (r.m_pcr >> 3) & 1;
		int m = srmode(r.m_acr);
		unsigned cb1oe = (m == 1 || m == 2 || m == 4 || m == 5 || m == 6);
		unsigned cb2oe = (r.m_acr & 0x10) || (m == 0 && (r.m_pcr & 0x80));
		if (((top->ca2_oe >> i) & 1) != ca2oe) dump_and_die(i, "ca2_oe", (top->ca2_oe >> i) & 1, ca2oe);
		if (((top->cb1_oe >> i) & 1) != cb1oe) dump_and_die(i, "cb1_oe", (top->cb1_oe >> i) & 1, cb1oe);
		if (((top->cb2_oe >> i) & 1) != cb2oe) dump_and_die(i, "cb2_oe", (top->cb2_oe >> i) & 1, cb2oe);
		if (((top->irq_n >> i) & 1) != unsigned(!r.cb_irq)) dump_and_die(i, "irq_n", (top->irq_n >> i) & 1, !r.cb_irq);
		// reference sanity: MAME's handler values are the pin values compared above
		if (r.cb_out_a != r.read_pa() || r.cb_out_b != r.read_pb() || r.cb_ca2 != r.m_out_ca2 || r.cb_cb1 != r.m_out_cb1 ||
		    r.cb_cb2 != r.m_out_cb2 || r.cb_irq != ((r.m_ifr & 0x80) != 0) || r.cb_irq != ((r.m_ier & r.m_ifr & 0x7f) != 0))
			ref_fail(i, "handler value differs from the state");
		// internal state
		if (ext_only) continue;
		uint64_t e[NF];
		expected(r, e);
		const uint32_t *w = &top->dbg[i * (DW / 32)];
		for (int f = 0, lsb = 0; f < NF; lsb += DBG[f].w, f++) {
			uint64_t g = getbits(w, lsb, DBG[f].w);
			if (g != e[f]) dump_and_die(i, DBG[f].name, g, e[f]);
		}
	}
}

// ---------------- input helpers ----------------
static void garbage(In &v)        // non-ce clock: every bus / pin input random
{
	v.cs = R() & 1; v.rw = R() & 1; v.rs = RI(16); v.din = u8(R()); v.res = R() & 1;
	v.p.pa = u8(R()); v.p.pb = u8(R()); v.p.ca1 = R() & 1; v.p.ca2 = R() & 1; v.p.cb1 = R() & 1; v.p.cb2 = R() & 1;
}

static void power_on_all()
{
	for (int i = 0; i < N; i++) { I[i].in = In(); I[i].in.rst = true; I[i].in.p = I[i].pins; }
	step();
	for (int i = 0; i < N; i++) I[i].in.rst = false;
}

// ---------------- directed ----------------
// a script runs in VIA cycles on both instances (instance 1 with random non-ce clocks of garbage in between)
enum { O_RD = 1, O_WR, O_PIN, O_RES };
enum { PIN_PA, PIN_PB, PIN_CA1, PIN_CA2, PIN_CB1, PIN_CB2 };
struct Op { int k, kind, a, d; };

static void set_pin(Pins &p, int a, int d)
{
	switch (a) {
		case PIN_PA: p.pa = u8(d); break; case PIN_PB: p.pb = u8(d); break; case PIN_CA1: p.ca1 = d & 1; break;
		case PIN_CA2: p.ca2 = d & 1; break; case PIN_CB1: p.cb1 = d & 1; break; default: p.cb2 = d & 1; break;
	}
}

static uint64_t dir_cycles = 0;

static void run_script(const std::vector<Op> &ops, int len, std::function<void(int, Pins &)> pinfn = nullptr)
{
	for (int i = 0; i < N; i++) I[i].pins = Pins();
	power_on_all();
	int k[N] = {0, 0};
	while (k[0] < len || k[1] < len) {
		for (int i = 0; i < N; i++) {
			Inst &x = I[i];
			In &v = x.in;
			bool ce = (i == 0) ? true : P(0.4);
			if (k[i] >= len) ce = false;
			if (!ce) { garbage(v); v.ce = false; v.rst = false; continue; }
			v = In(); v.ce = true;
			for (const Op &o : ops) {
				if (o.k != k[i]) continue;
				if (o.kind == O_PIN) set_pin(x.pins, o.a, o.d);
				else if (o.kind == O_RES) v.res = true;
				else { v.cs = true; v.rw = o.kind == O_RD; v.rs = o.a; v.din = u8(o.d); }
			}
			if (pinfn) pinfn(k[i], x.pins);
			v.p = x.pins;
			k[i]++;
		}
		step();
		dir_cycles++;
	}
}

static std::vector<Op> W(std::initializer_list<std::pair<int, int>> regs, int k0 = 0)   // writes on consecutive cycles
{
	std::vector<Op> v; int k = k0;
	for (auto &rw : regs) v.push_back({k++, O_WR, rw.first, rw.second});
	return v;
}
static void add(std::vector<Op> &a, const std::vector<Op> &b) { a.insert(a.end(), b.begin(), b.end()); }

static void directed()
{
	uint64_t c0 = dir_cycles;
	// every register read from power-on, then written and read back
	{
		std::vector<Op> s;
		for (int r = 0; r < 16; r++) s.push_back({r, O_RD, r, 0});
		const int vals[16] = {0x5a, 0xa5, 0x0f, 0xf0, 0x12, 0x00, 0x34, 0x00, 0x56, 0x00, 0x99, 0x00, 0x00, 0x7f, 0xff, 0xc3};
		for (int r = 0; r < 16; r++) { s.push_back({20 + 2 * r, O_WR, r, vals[r]}); s.push_back({21 + 2 * r, O_RD, r, 0}); }
		run_script(s, 60);
	}
	// T1: modes x latch values x a probe at every offset
	const int t1modes[4] = {0x00, 0x40, 0x80, 0xc0};
	const int t1lat[5] = {0, 1, 2, 3, 0x10};
	const int probes[7][2] = {{O_WR, 6}, {O_WR, 7}, {O_WR, 4}, {O_RD, 4}, {O_RD, 5}, {O_WR, 11}, {O_WR, 5}};
	for (int m : t1modes)
		for (int L : t1lat)
			for (int pr = 0; pr < 7; pr++)
				for (int off = 0; off <= 2 * L + 8; off++) {
					std::vector<Op> s = W({{14, 0xc0}, {11, m}, {6, L}, {5, 0}});
					int d = pr == 5 ? (m ^ 0x40) : pr == 6 ? 0 : (off & 3);
					s.push_back({4 + off, probes[pr][0], probes[pr][1], d});
					for (int k = 5 + off; k < 2 * L + 20 + off; k++) s.push_back({k, O_RD, (k & 1) ? 4 : 13, 0});
					run_script(s, 2 * L + 24 + off);
				}
	// T1 latch FFFF: the late start, latch writes at the -1 state and at the reload $FFFF, one full period
	for (int off = 0; off < 5; off++) {
		std::vector<Op> s = W({{6, 0xff}, {5, 0xff}});
		s.push_back({2 + off, O_WR, 6, 0x00});
		for (int k = 3 + off; k < 12 + off; k++) s.push_back({k, O_RD, 4 + (k & 1), 0});
		run_script(s, 16 + off);
	}
	{
		std::vector<Op> s = W({{14, 0xc0}, {11, 0xc0}, {6, 0xff}, {5, 0xff}});
		for (int k = 0x10000; k < 0x10010; k++) s.push_back({k, O_RD, (k & 1) ? 4 : 13, 0});
		run_script(s, 0x10012);
	}
	// T2 timer: latch values x probes at every offset
	const int t2lat[4] = {0, 1, 2, 5};
	const int t2probes[6][3] = {{O_RD, 8, 0}, {O_RD, 9, 0}, {O_WR, 9, 0}, {O_WR, 11, 0x20}, {O_WR, 11, 0x04}, {O_WR, 8, 3}};
	for (int L : t2lat)
		for (int pr = 0; pr < 6; pr++)
			for (int off = 0; off <= L + 6; off++) {
				std::vector<Op> s = W({{14, 0xa0}, {8, L}, {9, 0}});
				s.push_back({3 + off, t2probes[pr][0], t2probes[pr][1], t2probes[pr][2]});
				for (int k = 4 + off; k < L + 16 + off; k++) s.push_back({k, O_RD, (k % 3 == 0) ? 13 : 8 + (k & 1), 0});
				run_script(s, L + 20 + off, [](int k, Pins &p) { if (k > 6) p.pb = (k % 4 < 2) ? 0xff : 0xbf; });
			}
	// T2 PB6 counting: counts 0..3, PB6 pulse spacing 1..3, switch back to timer mode at every phase
	for (int cnt = 0; cnt < 4; cnt++)
		for (int sp = 1; sp <= 3; sp++)
			for (int off = 0; off < 4 * sp * (cnt + 2); off++) {
				std::vector<Op> s = W({{14, 0xa0}, {11, 0x20}, {8, cnt}, {9, 0}});
				s.push_back({5 + off, O_WR, 11, 0x00});
				for (int k = 6 + off; k < 6 + off + 12; k++) s.push_back({k, O_RD, (k % 3 == 0) ? 13 : 8 + (k & 1), 0});
				int len = 20 + off;
				run_script(s, len, [sp](int k, Pins &p) { if (k >= 4) p.pb = ((k - 4) / sp) & 1 ? 0xbf : 0xff; });
				// and with T2 left inactive by the underflow, then PB6 -> timer (the counter-at-FFFF case)
			}
	// PB6 counting with T2 inactive: the free-running count from power-on reaches a small value after ~65530 cycles,
	// then ACR -> PB6 mode (counter = that value - 1) and a few PB6 pulses underflow it with no interrupt
	for (int j = 0; j < 4; j++) {
		std::vector<Op> s = {{0, O_WR, 14, 0xa0}, {65528 + j, O_WR, 11, 0x20}};
		for (int k = 65530 + j; k < 65560; k += 3) s.push_back({k, O_RD, (k & 1) ? 8 : 13, 0});
		run_script(s, 65564, [](int k, Pins &p) { if (k > 65530) p.pb = (k & 1) ? 0xbf : 0xff; });
	}
	// T2 8-bit: modes x latch x high byte, T2LL write / ACR change at every offset
	const int m8[3] = {0x04, 0x10, 0x14};
	for (int m : m8)
		for (int L : {0, 1, 2, 5})
			for (int hi : {0, 1, 2})
				for (int pr = 0; pr < 3; pr++)
					for (int off = 0; off <= (L + 2) * (hi + 1) + 4; off++) {
						std::vector<Op> s = W({{14, 0xa0}, {11, m}, {8, L}, {9, hi}});
						if (pr == 0) s.push_back({4 + off, O_WR, 8, (L + 3) & 7});
						if (pr == 1) s.push_back({4 + off, O_WR, 11, (off & 1) ? 0x00 : 0x20});
						if (pr == 2) s.push_back({4 + off, O_WR, 11, m ^ 0x18});
						for (int k = 5 + off; k < 5 + off + (L + 3) * (hi + 2) + 4; k++) s.push_back({k, O_RD, (k % 3 == 0) ? 13 : 8 + (k & 1), 0});
						run_script(s, 10 + off + (L + 3) * (hi + 2) + 4);
					}
	// shift register: every mode x T2LL x probe at every offset; CB1 clock for the external modes
	for (int mode = 0; mode < 8; mode++)
		for (int L : {0, 1, 3})
			for (int pr = 0; pr < 5; pr++)
				for (int off = 0; off <= 40; off += (pr == 4 ? 1 : 2)) {
					std::vector<Op> s = W({{14, 0x84}, {8, L}, {11, mode << 2}, {10, 0xa5}});
					if (pr == 0) s.push_back({4 + off, O_RD, 10, 0});
					if (pr == 1) s.push_back({4 + off, O_WR, 10, 0x3c});
					if (pr == 2) s.push_back({4 + off, O_WR, 11, ((mode + 1 + (off % 7)) & 7) << 2});
					if (pr == 3) s.push_back({4 + off, O_WR, 8, (L + 2) & 3});
					if (pr == 4) s.push_back({4 + off, O_RD, 10, 0}), s.push_back({5 + off + (off % 5), O_RD, 10, 0});
					for (int k = 6 + off; k < 120; k += 7) s.push_back({k, O_RD, 13, 0});
					int per = 1 + (off % 4);
					run_script(s, 130, [per, off](int k, Pins &p) { p.cb1 = (k >= 4) ? ((k / per) & 1) : 0; p.cb2 = ((k * 7 + off) >> 2) & 1; });
				}
	// CA side: every PCR CA mode x CA1 polarity, B side likewise: accesses and edges
	for (int pc = 0; pc < 16; pc++)
		for (int side = 0; side < 2; side++) {
			int pcr = side ? (pc << 4) : pc;
			std::vector<Op> s = W({{14, 0xff}, {12, pcr}});
			int rsO = side ? 0 : 1;
			s.push_back({3, O_RD, rsO, 0});
			s.push_back({6, O_WR, rsO, 0x11});
			s.push_back({9, O_WR, 15, 0x22});
			s.push_back({12, O_RD, 13, 0});
			s.push_back({14, O_WR, 13, 0x7f});
			s.push_back({18, O_RD, rsO, 0});
			s.push_back({22, O_RD, 13, 0});
			s.push_back({24, O_WR, 12, pcr ^ (side ? 0x20 : 0x02)});
			s.push_back({27, O_WR, rsO, 0x33});
			run_script(s, 40, [side](int k, Pins &p) {
				int a = (k >= 4) ? ((k / 3) & 1) : 0, b = (k >= 5) ? ((k / 2) & 1) : 0;
				if (side) { p.cb1 = a; p.cb2 = b; } else { p.ca1 = a; p.ca2 = b; }
			});
		}
	// latching, DDR mixes, PB7 on the CB1 latch
	for (int acr : {0x01, 0x02, 0x03, 0x83, 0xc3})
		for (int ddr : {0x00, 0x0f, 0xff}) {
			std::vector<Op> s = W({{2, ddr}, {3, ddr}, {0, 0x5a}, {1, 0xa5}, {6, 2}, {5, 0}, {11, acr}});
			for (int k = 8; k < 40; k += 3) { s.push_back({k, O_RD, 0, 0}); s.push_back({k + 1, O_RD, 1, 0}); }
			s.push_back({20, O_WR, 11, 0}); s.push_back({24, O_WR, 11, acr});
			run_script(s, 44, [](int k, Pins &p) { p.pa = u8(k * 37); p.pb = u8(k * 91); p.ca1 = (k / 4) & 1; p.cb1 = (k / 5) & 1; });
		}
	// RES at every offset of a busy setup (T1 free-run PB7, T2, SR under O2, handshakes)
	for (int off = 0; off < 40; off++) {
		std::vector<Op> s = W({{14, 0xff}, {12, 0xaa}, {11, 0xd8}, {6, 2}, {5, 0}, {8, 3}, {9, 0}, {10, 0x96}, {1, 1}, {0, 2}});
		s.push_back({10 + off, O_RES, 0, 0});
		s.push_back({10 + off, O_WR, 13, 0x7f});      // ignored while RES
		if (off & 1) s.push_back({11 + off, O_RES, 0, 0});
		for (int k = 12 + off; k < 60; k += 2) s.push_back({k, O_RD, (k % 6) + 8, 0});
		run_script(s, 64, [](int k, Pins &p) { p.ca1 = (k / 3) & 1; p.cb1 = (k / 4) & 1; p.pb = (k & 2) ? 0xff : 0xbf; });
	}
	printf("directed: %llu clocks x %d instances, 0 divergences\n", (unsigned long long)(dir_cycles - c0), N);
}

// ---------------- random ----------------
static int rand_val(Drv &d, int rs)
{
	int r = RI(100);
	switch (rs) {
		case 4: case 6: case 8:
			if (d.big) return u8(R());
			return r < 55 ? RI(7) : r < 65 ? 0xff : u8(R());
		case 5: case 7: case 9:
			if (d.big) return r < 50 ? RI(4) : u8(R());
			return r < 70 ? 0 : r < 80 ? 0xff : r < 92 ? RI(4) : u8(R());
		case 2: case 3:
			return r < 30 ? 0 : r < 60 ? 0xff : u8(R());
		case 11: {
			int v = u8(R());
			switch (d.focus) {
				case 0: v &= (r < 70) ? 0xe3 : 0xff; break;                         // T1: mostly SR off
				case 1: if (r < 60) v = (v & 0xe3) | ((r & 1) ? 0x04 : (r & 2) ? 0x10 : 0x14); break;
				case 2: if (r < 30) v &= 0x1f; break;
				default: break;
			}
			return v;
		}
		case 12:
			return (d.focus == 3 || d.focus >= 4 || r < 30) ? u8(R()) : 0;
		case 13: return u8(R());
		case 14: return u8(R());
		default: return u8(R());
	}
}

static int pick_rs(Drv &d, bool wr)
{
	static const int t1w[16] = {1, 1, 1, 1, 6, 6, 6, 6, 1, 1, 1, 4, 1, 3, 2, 1};
	static const int t2w[16] = {1, 1, 1, 1, 1, 1, 1, 1, 6, 6, 1, 5, 1, 3, 2, 1};
	static const int srw[16] = {1, 1, 1, 1, 1, 1, 1, 1, 4, 1, 8, 5, 1, 3, 2, 1};
	static const int hsw[16] = {6, 6, 2, 2, 1, 1, 1, 1, 1, 1, 1, 3, 5, 4, 2, 3};
	static const int rdw[16] = {3, 3, 1, 1, 4, 4, 1, 1, 4, 4, 3, 1, 1, 6, 1, 2};
	const int *w = d.focus == 0 ? t1w : d.focus == 1 ? t2w : d.focus == 2 ? srw : d.focus == 3 ? hsw : nullptr;
	if (!wr && d.focus != 5) w = (d.focus == 3) ? hsw : rdw;
	if (!w) return RI(16);
	int tot = 0; for (int k = 0; k < 16; k++) tot += w[k];
	int x = RI(tot);
	for (int k = 0; k < 16; k++) { if (x < w[k]) return k; x -= w[k]; }
	return 0;
}

static void reroll(Inst &x, int i)
{
	Drv &d = x.d;
	d.focus = RI(6);
	d.p_acc = 0.05 + (RI(1000) / 1000.0) * 0.6;
	d.p_wr = 0.2 + (RI(1000) / 1000.0) * 0.5;
	d.p_ce = (i == 0) ? 1.0 : 0.15 + (RI(1000) / 1000.0) * 0.85;
	d.p_res = P(0.3) ? 0.0002 : 0;
	d.p_rst = P(0.2) ? 0.00002 : 0;
	d.big = P(0.15);
	for (int k = 0; k < 6; k++) d.p_pin[k] = P(0.5) ? (RI(1000) / 1000.0) * (d.focus == 3 || d.focus == 5 ? 0.3 : 0.05) : 0;
	d.cb1_per = (d.focus == 2 || d.focus >= 4) && P(0.6) ? 1 + RI(6) : 0;
	d.pb6_per = (d.focus == 1 || d.focus >= 4) && P(0.6) ? 1 + RI(8) : 0;
}

static void drive_random(Inst &x, int i)
{
	Drv &d = x.d;
	In &v = x.in;
	bool ce = P(d.p_ce);
	if (!ce) { garbage(v); v.ce = false; v.rst = false; return; }
	v = In(); v.ce = true;
	if (P(d.p_rst)) { v.rst = true; v.p = x.pins; return; }
	if (d.res_left > 0) { v.res = true; d.res_left--; }
	else if (P(d.p_res)) { v.res = true; d.res_left = RI(3); }
	if (P(d.p_acc)) {
		bool wr = P(d.p_wr);
		v.cs = true; v.rw = !wr; v.rs = pick_rs(d, wr);
		v.din = u8(wr ? rand_val(d, v.rs) : R());
	} else {
		v.rs = RI(16); v.din = u8(R());          // rs still drives dout (peek compare)
	}
	Pins &p = x.pins;
	if (P(d.p_pin[0])) p.pa = u8(R());
	if (P(d.p_pin[1])) p.pb = u8(R());
	if (P(d.p_pin[2])) p.ca1 ^= 1;
	if (P(d.p_pin[3])) p.ca2 ^= 1;
	if (P(d.p_pin[4])) p.cb1 ^= 1;
	if (P(d.p_pin[5])) p.cb2 ^= 1;
	if (d.cb1_per && ++d.cb1_ctr >= d.cb1_per) { d.cb1_ctr = 0; p.cb1 ^= 1; if (P(0.5)) p.cb2 = R() & 1; }
	if (d.pb6_per && ++d.pb6_ctr >= d.pb6_per) { d.pb6_ctr = 0; p.pb ^= 0x40; }
	v.p = p;
}

static void random_run(long clocks)
{
	for (int i = 0; i < N; i++) reroll(I[i], i);
	for (long k = 0; k < clocks; k++) {
		for (int i = 0; i < N; i++) {
			if ((k % 8192) == 0 && P(0.25)) reroll(I[i], i);
			drive_random(I[i], i);
		}
		step();
	}
}

static int coverage_report()
{
	int holes = 0;
	for (int i = 0; i < N; i++) {
		uint64_t *c = I[i].cov;
		const via6522_ref &rr = *I[i].r;
		for (int m = 0; m < 8; m++) c[C_sh0 + m] = rr.obs_shift[m];       // shifts / SR IRQs by mode (reference observers)
		c[C_sh4_rot8] = rr.obs_shift[4] >= 8 ? rr.obs_shift[4] / 8 : 0;
		c[C_srirq1] = rr.obs_srirq[1]; c[C_srirq2] = rr.obs_srirq[2]; c[C_srirq3] = rr.obs_srirq[3];
		c[C_srirq5] = rr.obs_srirq[5]; c[C_srirq6] = rr.obs_srirq[6]; c[C_srirq7] = rr.obs_srirq[7];
		uint64_t mn = ~0ull; int mi = 0;
		printf("inst %d (%llu VIA cycles):", i, (unsigned long long)I[i].vcyc);
		for (int k = 0; k < C_COUNT; k++) {
			if (k % 6 == 0) printf("\n ");
			printf(" %s %llu", CN[k], (unsigned long long)c[k]);
			if (c[k] == 0) holes++;
			if (c[k] < mn) { mn = c[k]; mi = k; }
		}
		printf("\n  smallest: %s %llu\n", CN[mi], (unsigned long long)mn);
		via6522_ref &r = *I[i].r;
		printf("  unreachable branches (must be 0): t1 hold %llu, t1 reanchor %llu, t2 hold %llu, shift-irq re-arm while due %llu\n",
		       (unsigned long long)r.unreach_t1_hold, (unsigned long long)r.unreach_t1_reanchor,
		       (unsigned long long)r.unreach_t2_hold, (unsigned long long)r.shift_tick_rearmed_due_irq);
		printf("  RULE-1: %llu T2LL re-anchors, %llu reads / ACR uses where MAME's unmodified closed form differs\n",
		       (unsigned long long)r.rule1_reanchors, (unsigned long long)r.pure_mame_t2_differs);
		if (r.unreach_t1_hold || r.unreach_t1_reanchor || r.unreach_t2_hold || r.shift_tick_rearmed_due_irq) holes++;
	}
	printf("coverage: %d gates x %d instances, %d holes\n", C_COUNT, N, holes);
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
		else if (s == "--ext-only") ext_only = true;
		else if (s[0] != '-' && s[0] != '+') what = s;
	}
	top = new Vtb_top;
	for (int i = 0; i < N; i++) I[i].r = new via6522_ref();
	power_on_all();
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
