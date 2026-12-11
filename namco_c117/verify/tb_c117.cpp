// tb_c117.cpp -- lockstep bench: namco_c117 (Verilator) against MAME's own namco_c117_device + namcos1_state::screen_vblank
// (ref_c117.h). Every clock, before the edge: m_va / s_va against MAME's remap() for the address on each port, m_we / s_we
// against "write below E000" (MAME's main_w / sub_w split), main_reset against rst. Then the clock's events go to MAME in
// the chip's documented order (main write, sub write, vblank edge) and after the edge all 16 bank registers, the four
// interrupt lines, sub_reset and the watchdog kick strobes are compared. Exit 1 on the first mismatch.
// A reset here is a power cycle on both sides (fresh MAME device + device_reset; the RTL clears everything).
//   directed <seed>        reset values, every register of both CPUs, sub-only-ignored registers, ordering cases
//   raster <seed>          firq_in (not wired in MAME): rising edge sets main FIRQ, F800 clears it; self-checked
//   rand <clocks> <seed>   random traffic on both ports, register-heavy, random vblank, occasional power cycles
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_c117.h"

static Vtb_top *top;
static namco_c117_device *ref;
static namcos1_state st;
static int vb_prev = 0;
static unsigned long long n_clk = 0, n_cmp = 0;

enum { C_REG0 = 0, C_SREG0 = 16, C_BANK_EVEN = 32, C_BANK_ODD = 33, C_SUB_ONLY_IGN = 34, C_MS_SAME = 35, C_ACK_VB_SAME = 36,
       C_SFIRQ_SET_ACK_SAME = 37, C_FC00_SUBB7_SAME = 38, C_VB_RISE = 39, C_VB_FALL = 40, C_MEM_W = 41, C_SMEM_W = 42,
       C_POWER = 43, C_SUBRES_REL = 44, C_SUBRES_HOLD = 45, C_NCOV };
static unsigned long long cov[C_NCOV];
static const char *covname(int i)
{
	static char b[48];
	if (i < 16) { snprintf(b, sizeof b, "main reg %X written", i); return b; }
	if (i < 32) { snprintf(b, sizeof b, "sub reg %X written", i - 16); return b; }
	static const char *n[] = { "bank even write", "bank odd write", "sub write to main-only reg", "main + sub write same clock",
		"IRQ ack + vblank same clock", "sub FIRQ set (main) + ack (sub) same clock", "FC00 + sub bank 7 write same clock",
		"vblank rise", "vblank fall", "main mem write", "sub mem write", "power cycle", "SUBRES release", "SUBRES hold" };
	return n[i - 32];
}

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu)\n", what, got, want, n_clk);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }

static void power_cycle_ref()
{
	*ref = namco_c117_device();
	st.m_maincpu = &ref->m_cpuexec[0].c;
	st.m_subcpu = &ref->m_cpuexec[1].c;
}

static void compare_state(int k0, int k1)
{
	char nm[32];
	for (int i = 0; i < 8; i++) {
		snprintf(nm, sizeof nm, "main bank %d", i);
		eq(nm, top->tb_top__DOT__dut__DOT__bank_m[i], ref->m_offsets[0][i] >> 13);
		snprintf(nm, sizeof nm, "sub bank %d", i);
		eq(nm, top->tb_top__DOT__dut__DOT__bank_s[i], ref->m_offsets[1][i] >> 13);
	}
	eq("main irq", top->m_irq, ref->m_cpuexec[0].c.irq);
	eq("main firq", top->m_firq, ref->m_cpuexec[0].c.firq);
	eq("sub irq", top->s_irq, ref->m_cpuexec[1].c.irq);
	eq("sub firq", top->s_firq, ref->m_cpuexec[1].c.firq);
	eq("sub_reset", top->sub_reset, ref->m_subres_cb.state == ASSERT_LINE);
	eq("wdog kick main", top->wdog_kick & 1, k0);
	eq("wdog kick sub", (top->wdog_kick >> 1) & 1, k1);
}

// one clock with the given events
static void clock(int rst, int mwr, unsigned ma, unsigned md, int swr, unsigned sa, unsigned sd, int vb)
{
	top->rst = rst; top->m_wr = mwr; top->m_a = ma; top->m_din = md; top->s_wr = swr; top->s_a = sa; top->s_din = sd;
	top->vblank = vb; top->firq_in = 0;
	top->clk = 0; top->eval();

	eq("m_va", top->m_va, ref->remap(0, ma));
	eq("s_va", top->s_va, ref->remap(1, sa));
	eq("m_we", top->m_we, mwr && ma < 0xe000);
	eq("s_we", top->s_we, swr && sa < 0xe000);
	eq("main_reset", top->main_reset, rst);

	int kk0 = ref->m_watchdog_cb.kick[0], kk1 = ref->m_watchdog_cb.kick[1];
	const int sfirq0 = ref->m_cpuexec[1].c.firq;
	if (rst) {
		power_cycle_ref();
		kk0 = kk1 = 0;                          // the fresh device's counters start at 0
		ref->device_reset();
		cov[C_POWER]++;
	} else {
		if (mwr) {
			const int w0 = ref->m_program.writes;
			ref->main_w(ma, md);
			if (ma < 0xe000) { eq("main write va", top->m_va, ref->m_program.last_wa); eq("main writes", ref->m_program.writes, w0 + 1); cov[C_MEM_W]++; }
			else {
				const unsigned r = (ma >> 9) & 15;
				cov[C_REG0 + r]++;
				if (r < 8) cov[(ma & 1) ? C_BANK_ODD : C_BANK_EVEN]++;
				if (r == 8) cov[(md & 1) ? C_SUBRES_REL : C_SUBRES_HOLD]++;
			}
		}
		if (swr) {
			const int w0 = ref->m_program.writes;
			ref->sub_w(sa, sd);
			if (sa < 0xe000) { eq("sub write va", top->s_va, ref->m_program.last_wa); eq("sub writes", ref->m_program.writes, w0 + 1); cov[C_SMEM_W]++; }
			else {
				const unsigned r = (sa >> 9) & 15;
				cov[C_SREG0 + r]++;
				if (r < 8) cov[(sa & 1) ? C_BANK_ODD : C_BANK_EVEN]++;
				if (r == 8 || r == 13 || r == 14) cov[C_SUB_ONLY_IGN]++;
			}
		}
		if (mwr && swr) cov[C_MS_SAME]++;
		const bool ack = (mwr && ma >= 0xf600 && ma < 0xf800) || (swr && sa >= 0xf600 && sa < 0xf800);
		if (vb && !vb_prev) { st.screen_vblank(1); cov[C_VB_RISE]++; if (ack) cov[C_ACK_VB_SAME]++; }
		if (!vb && vb_prev) { st.screen_vblank(0); cov[C_VB_FALL]++; }
		if (mwr && swr && ma >= 0xfa00 && ma < 0xfc00 && sa >= 0xf800 && sa < 0xfa00) { cov[C_SFIRQ_SET_ACK_SAME]++; (void)sfirq0; }
		if (mwr && swr && ma >= 0xfc00 && ma < 0xfe00 && sa >= 0xee00 && sa < 0xf000) cov[C_FC00_SUBB7_SAME]++;
	}
	vb_prev = vb;

	top->clk = 1; top->eval();
	n_clk++;
	compare_state(ref->m_watchdog_cb.kick[0] - kk0, ref->m_watchdog_cb.kick[1] - kk1);
}

static void idle(int n, int vb = 0) { for (int i = 0; i < n; i++) clock(0, 0, 0, 0, 0, 0, 0, vb); }
static void mw(unsigned a, unsigned d) { clock(0, 1, a, d, 0, 0, 0, vb_prev); }
static void sw(unsigned a, unsigned d) { clock(0, 0, 0, 0, 1, a, d, vb_prev); }

static void directed()
{
	clock(1, 0, 0, 0, 0, 0, 0, 0);                 // power-on reset: defaults + MAME's reset kick
	idle(3);
	for (unsigned a = 0; a < 0x10000; a += 0x1000) { clock(0, 0, a, 0, 0, a, 0, 0); }   // every bank's va on both ports
	for (int b = 0; b < 8; b++) {                  // every bank register of both CPUs, both halves
		mw(0xe000 | (b << 9), 0xfe | (b & 1)); mw(0xe001 | (b << 9), 0x5a ^ b);
		sw(0xe000 | (b << 9), 0x02 | b);       sw(0xe001 | (b << 9), 0xa5 ^ b);
		mw(0xe1fe | (b << 9), 0x03); mw(0xe1ff | (b << 9), 0xff);   // A8-A1 ignored
	}
	for (unsigned a = 0; a < 0x10000; a += 0x0800) { clock(0, 1, a, a >> 8, 1, a ^ 0x2000, a >> 9, 0); }  // writes everywhere
	mw(0xf000, 0x01); mw(0xf000, 0x00); mw(0xf000, 0xff); sw(0xf000, 0x00);       // SUBRES; sub write ignored
	mw(0xf200, 0); sw(0xf200, 0); clock(0, 1, 0xf3ff, 0, 1, 0xf201, 0, 0);       // watchdog kicks, both same clock
	clock(0, 0, 0, 0, 0, 0, 0, 1); idle(2, 1); idle(2, 0);                         // vblank -> IRQs
	mw(0xf600, 0); sw(0xf7ff, 0);                                                  // IRQ acks
	mw(0xfa00, 0); sw(0xfa00, 0); sw(0xf800, 0);                                   // sub FIRQ: set by main, sub's FA00 ignored, ack
	clock(0, 1, 0xfa00, 0, 1, 0xf800, 0, 0);                                       // set + ack same clock: ack wins (sub after main)
	mw(0xfa00, 0); mw(0xf800, 0);                                                  // main's F800 acks main FIRQ only
	mw(0xfc00, 0x12); sw(0xfc00, 0x34); mw(0xfc00, 0xff);                          // sub bank 7 from main; sub's ignored
	clock(0, 1, 0xfc00, 0x77, 1, 0xee01, 0x99, 0);                                 // FC00 + sub bank-7 odd write same clock
	mw(0xf400, 0x55); mw(0xfe00, 0x55); sw(0xf400, 0); sw(0xfe00, 0);              // unknown registers
	clock(0, 1, 0xf600, 0, 0, 0, 0, 1);                                            // ack + vblank rise same clock: set wins
	idle(4, 1); idle(4, 0);
	clock(1, 1, 0xe001, 0x12, 1, 0xf000, 1, 1);                                    // reset with writes and vblank high
	idle(3, 1); idle(3, 0);
}

static void raster()
{
	// firq_in is not wired in MAME, so this is a self check of the documented behaviour (rising edge -> main FIRQ)
	auto step = [](int rst, int fi, int mwr, unsigned ma) {
		top->rst = rst; top->m_wr = mwr; top->m_a = ma; top->m_din = 0; top->s_wr = 0; top->vblank = 0; top->firq_in = fi;
		top->clk = 0; top->eval(); top->clk = 1; top->eval(); n_clk++;
	};
	step(1, 0, 0, 0); step(0, 0, 0, 0);
	if (top->m_firq) { printf("raster: FIRQ set after reset\n"); exit(1); }
	step(0, 1, 0, 0); if (!top->m_firq || top->s_firq) { printf("raster: rising edge did not set main FIRQ only\n"); exit(1); }
	step(0, 1, 1, 0xf800); if (top->m_firq) { printf("raster: F800 did not clear\n"); exit(1); }
	step(0, 1, 0, 0); if (top->m_firq) { printf("raster: level (not edge) set FIRQ\n"); exit(1); }
	step(0, 0, 0, 0); step(0, 1, 1, 0xf800); if (!top->m_firq) { printf("raster: edge + ack same clock must leave FIRQ set\n"); exit(1); }
	step(1, 1, 0, 0); if (top->m_firq) { printf("raster: reset did not clear\n"); exit(1); }
	printf("PASS raster: %llu clocks (self-checked; MAME has no raster FIRQ)\n", n_clk);
}

static void random_run(unsigned long long clocks, unsigned seed)
{
	rng r{ 0x9e3779b97f4a7c15ULL ^ ((unsigned long long)seed * 0x100000001b3ULL) };
	for (int i = 0; i < 8; i++) r.next();
	clock(1, 0, 0, 0, 0, 0, 0, 0);
	int vb = 0;
	auto addr = [&r]() -> unsigned {
		const unsigned p = r.next() % 10;
		if (p < 6) return 0xe000 | ((r.next() % 16) << 9) | (r.next() & 0x1ff);   // register region, any reg, A8-A0 noise
		return r.next() & 0xffff;                                                  // anywhere
	};
	for (unsigned long long i = 0; i < clocks; i++) {
		if (r.next() % 40 == 0) vb ^= 1;
		const int rst = (r.next() % 300000) == 0;
		const int mwr = (r.next() % 3) == 0, swr = (r.next() % 3) == 0;
		clock(rst, mwr, addr(), r.next() & 0xff, swr, addr(), r.next() & 0xff, vb);
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new namco_c117_device;
	st.m_audiocpu = new cpu_shim; st.m_mcu = new cpu_shim;
	power_cycle_ref();
	const std::string mode = argc > 1 ? argv[1] : "directed";
	if (mode == "directed") directed();
	else if (mode == "raster") { raster(); return 0; }
	else if (mode == "rand") random_run(strtoull(argv[2], nullptr, 0), argc > 3 ? atoi(argv[3]) : 1);
	else { printf("usage: %s directed|raster|rand <clocks> [seed]\n", argv[0]); return 2; }
	int holes = 0;
	for (int i = 0; i < C_NCOV; i++) if (!cov[i]) { printf("coverage hole: %s\n", covname(i)); holes++; }
	printf("PASS %s: %llu clocks, %llu compares, 0 mismatches, %d coverage holes\n", mode.c_str(), n_clk, n_cmp, holes);
	delete top;
	return 0;
}
