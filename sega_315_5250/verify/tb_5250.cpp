// tb_5250.cpp -- lockstep bench: sega_315_5250 (Verilator) against MAME's own sega_315_5250_compare_timer_device (ref_5250.h).
// Every clock: the clock's events are applied to both in the chip's documented order (zrd, then the bus access, then the
// exck level), read values returned by rd / zrd are compared before the edge, and after the edge all 16 read values
// (peeked with MAME's side_effects_disabled), irq, zint, zq and the internal state (counter, history position, reload,
// enable, bounds, value, compare result, exck level) are compared. Exit 1 on the first mismatch.
//   directed <seed>        every compare outcome, history incl. the wrap, timer modes, acks, sound mailbox, X-board frame
//   rand <clocks> <seed>   random traffic on every offset with random exck activity, resets, zrd
//   timer <clocks> <seed>  timer-heavy: reloads near FFF, enable toggles, acks, exck every 1-3 clocks
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_5250.h"

static Vtb_top *top;
static machine_config mc;
static sega_315_5250_compare_timer_device *ref;
static unsigned long long n_clk = 0, n_rd = 0, n_wr = 0, n_zrd = 0, n_edge = 0, n_rst = 0, n_cmp = 0;
static unsigned long long cov[64];
enum { C_BELOW, C_ABOVE, C_INSIDE, C_SWAPPED_BELOW, C_SWAPPED_ABOVE, C_SWAPPED_INSIDE, C_EQUAL_BOUNDS, C_HIST_SET, C_HIST_LOST,
       C_HIST_WRAP, C_FIRE_EN, C_FIRE_DIS, C_ACK_R9, C_ACK_RD, C_ACK_W9, C_ACK_WD, C_SND_B, C_SND_F, C_ZRD_CLR, C_ZRD_SND_SAME,
       C_ACK_FIRE_SAME, C_RELOAD_EDGE_SAME, C_CTL_EDGE_SAME, C_RST_EXCK_HIGH, C_WR6, C_WR4, C_PART_LANE, C_COUNT, C_NCOV };
static const char *COVN[] = { "below", "above", "inside", "swapped below", "swapped above", "swapped inside", "equal bounds",
	"history bit set", "history result 16-31 (lost)", "history position wrap (32+)", "timer fire enabled", "timer fire disabled",
	"ack read 9", "ack read D", "ack write 9", "ack write D", "sound write B", "sound write F", "zrd clears zint",
	"zrd + sound write same clock", "ack + timer fire same clock", "reload write + edge same clock",
	"enable write + edge same clock", "reset with exck high", "write 6 (no history)", "write 4 (clear)", "partial byte lane write",
	"timer count" };

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu)\n", what, got, want, n_clk);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }

static unsigned peek_read(unsigned k)
{
	ref->machine().peek = true;
	const unsigned v = ref->read(k);
	ref->machine().peek = false;
	return v;
}

static void compare_all()
{
	for (unsigned k = 0; k < 16; k++) {
		top->a = k; top->eval();
		char nm[16]; snprintf(nm, sizeof nm, "read %X", k);
		eq(nm, top->dout, peek_read(k));
	}
	auto *r = top;
	eq("irq", top->irq, ref->m_68kint_callback.state);
	eq("zint", top->zint, ref->m_zint_callback.state);
	eq("zq", top->zq, ref->m_regs[11] & 0xff);
	eq("counter", r->tb_top__DOT__dut__DOT__cnt, ref->m_counter);
	eq("history position", r->tb_top__DOT__dut__DOT__hbit, ref->m_bit & 31);
	eq("reload", r->tb_top__DOT__dut__DOT__reload, ref->m_regs[8] & 0xfff);
	eq("enable", r->tb_top__DOT__dut__DOT__cnt_en, ref->m_regs[10] & 1);
	eq("exck", r->tb_top__DOT__dut__DOT__exck_q, ref->m_exck ? 1 : 0);
	eq("history", r->tb_top__DOT__dut__DOT__hist, ref->m_regs[4]);
}

// one clock with the given events
static void clock(int rst, int rd, int wr, unsigned a, unsigned be, unsigned din, int exck, int zrd)
{
	top->rst = rst; top->rd = rd; top->wr = wr; top->a = a; top->be = be; top->din = din; top->exck = exck; top->zrd = zrd;
	top->clk = 0; top->eval();
	const int irq0 = ref->m_68kint_callback.state, zint0 = ref->m_zint_callback.state;
	const unsigned cnt0 = ref->m_counter;
	const bool rise = exck && !ref->m_exck;
	if (rst) {
		ref->device_reset();
		n_rst++;
		if (exck && ref->m_exck) cov[C_RST_EXCK_HIGH]++;
	} else {
		if (zrd) {
			eq("zrd value", top->zq, ref->zread());
			n_zrd++;
			if (zint0) cov[C_ZRD_CLR]++;
		}
		if (rd) {
			eq("rd value", top->dout, ref->read(a));
			ref->machine().scheduler().flush();
			n_rd++;
			if (a == 9) cov[C_ACK_R9]++;
			if (a == 13) cov[C_ACK_RD]++;
		} else if (wr) {
			const u16 mask = (be & 2 ? 0xff00 : 0) | (be & 1 ? 0x00ff : 0);
			const unsigned bit0 = ref->m_bit;
			ref->write(a, din, mask);
			ref->machine().scheduler().flush();
			n_wr++;
			if (be != 3) cov[C_PART_LANE]++;
			if (a == 0 || a == 1 || a == 2 || a == 6) {
				const s16 b1 = s16(ref->m_regs[0]), b2 = s16(ref->m_regs[1]);
				const int res = ref->m_regs[3] == 0x8000 ? 0 : ref->m_regs[3] == 0x4000 ? 1 : 2;
				cov[(b1 > b2 ? 3 : 0) + res]++;
				if (b1 == b2) cov[C_EQUAL_BOUNDS]++;
			}
			if (a == 2) {
				const unsigned pos = bit0 & 31;
				if (bit0 >= 32) cov[C_HIST_WRAP]++;
				if (pos >= 16) cov[C_HIST_LOST]++;
				else if (ref->m_regs[3] == 0) cov[C_HIST_SET]++;
			}
			if (a == 6) cov[C_WR6]++;
			if (a == 4) cov[C_WR4]++;
			if (a == 9) cov[C_ACK_W9]++;
			if (a == 13) cov[C_ACK_WD]++;
			if (a == 11) cov[C_SND_B]++;
			if (a == 15) cov[C_SND_F]++;
			if ((a == 11 || a == 15) && zrd) cov[C_ZRD_SND_SAME]++;
			if (rise && (a == 8 || a == 12)) cov[C_RELOAD_EDGE_SAME]++;
			if (rise && (a == 10 || a == 14)) cov[C_CTL_EDGE_SAME]++;
		}
	}
	if (rise) n_edge++;
	ref->exck_w(exck);
	if (rise && !rst) {
		if (cnt0 == 0xfff) {
			cov[(ref->m_regs[10] & 1) ? C_FIRE_EN : C_FIRE_DIS]++;
			if ((rd || wr) && (a == 9 || a == 13)) cov[C_ACK_FIRE_SAME]++;
		} else if (ref->m_counter != cnt0) cov[C_COUNT]++;
	}
	(void)zint0;
	top->clk = 1; top->eval();
	n_clk++;
	if (getenv("TB_TRACE") && n_clk >= strtoull(getenv("TB_TRACE"), nullptr, 0))
		printf("clk %llu rst %d rd %d wr %d a %X d %04X exck %d zrd %d | rtl irq %d cnt %03X | mame irq %d cnt %03X en %d\n", n_clk, rst, rd,
		       wr, a, din, exck, zrd, top->irq, top->tb_top__DOT__dut__DOT__cnt, ref->m_68kint_callback.state, ref->m_counter, ref->m_regs[10] & 1);
	top->rd = 0; top->wr = 0; top->zrd = 0; top->rst = 0;
	compare_all();
}

static int g_exck = 0;
static void idle(int n) { for (int i = 0; i < n; i++) clock(0, 0, 0, 0, 3, 0, g_exck, 0); }
static void W(unsigned a, unsigned d, unsigned be = 3) { clock(0, 0, 1, a, be, d, g_exck, 0); }
static void R(unsigned a) { clock(0, 1, 0, a, 3, 0, g_exck, 0); }
static void Z() { clock(0, 0, 0, 0, 3, 0, g_exck, 1); }
static void E() { g_exck = 0; idle(1); g_exck = 1; idle(1); }

static const unsigned EDGE[] = { 0x0000, 0x0001, 0xffff, 0x7fff, 0x8000, 0x8001, 0x7ffe, 0x0100, 0x00ff, 0xff00, 0xff01,
	0x0080, 0xff80, 0x007f, 0x4000, 0xc000, 0x1234, 0xedcc, 0x0fff, 0xf001 };
static const int NEDGE = sizeof(EDGE) / sizeof(EDGE[0]);

static unsigned rnd_data(rng &r)
{
	switch (r.next() & 3) {
	case 0: return r.next() & 0xffff;
	case 1: return EDGE[r.next() % NEDGE];
	case 2: return (r.next() & 0x1ff) - 0x100;          // small signed values: frequent inside / outside flips
	default: return (EDGE[r.next() % NEDGE] + (r.next() % 5) - 2) & 0xffff;
	}
}

static void directed(rng &r)
{
	clock(1, 0, 0, 0, 3, 0, 0, 0);
	// every compare outcome with every bound order and edge values
	for (int i = 0; i < NEDGE; i++)
		for (int j = 0; j < NEDGE; j++) {
			W(0, EDGE[i]); W(1, EDGE[j]);
			for (int k = 0; k < NEDGE; k++) { W((k & 1) ? 6 : 2, EDGE[k]); }
			R(3); R(7); R(4);
			W(4, r.next());
		}
	// history: 0..40 results with random outcomes, partial lanes on the value
	for (int n = 0; n < 200; n++) {
		W(4, 0);
		W(0, 0xffc0); W(1, 0x0040);
		const int m = r.next() % 70;
		for (int i = 0; i < m; i++) W(2, (r.next() & 1) ? (r.next() & 0x3f) : 0x0400 + (r.next() & 0xff), (r.next() % 4) ? 3 : 1 + (r.next() & 1));
		R(4);
	}
	// timer: enable, reload near FFF, IRQ, acks of every kind, disabled-at-FFF, reset with exck high
	W(10, 1); W(8, 0xff0);
	for (int i = 0; i < 0x1100; i++) E();
	R(9);
	for (int i = 0; i < 20; i++) E();
	R(13);
	for (int i = 0; i < 20; i++) E();
	W(9, 0);
	for (int i = 0; i < 20; i++) E();
	W(13, 0xffff);
	W(10, 0); for (int i = 0; i < 40; i++) E();
	W(10, 1); W(8, 0xffe); for (int i = 0; i < 10; i++) { E(); if (i == 4) W(10, 0); }
	W(10, 0x0100, 2);                                    // upper lane only: enable bit untouched
	W(10, 0x0001, 1);
	g_exck = 1; idle(2); clock(1, 0, 0, 0, 3, 0, 1, 0); idle(2); g_exck = 0; idle(1);
	// same-clock combinations
	W(10, 1); W(8, 0xffd);
	for (int i = 0; i < 0x1010; i++) E();
	for (int n = 0; n < 64; n++) {
		g_exck = 0; idle(1);
		const unsigned k = r.next() % 4;
		if (k == 0) clock(0, 1, 0, (r.next() & 1) ? 9 : 13, 3, 0, 1, 0);          // ack + edge (maybe fire)
		else if (k == 1) clock(0, 0, 1, (r.next() & 1) ? 8 : 12, 3, 0xff0 + (r.next() & 15), 1, 0);
		else if (k == 2) clock(0, 0, 1, (r.next() & 1) ? 10 : 14, 3, r.next() & 1, 1, 0);
		else clock(0, 0, 1, (r.next() & 1) ? 9 : 13, 3, 0, 1, 0);
		g_exck = 1;
	}
	// acknowledge in the very clock in which the counter expires (irq stays set), and the reverse order
	W(10, 1); W(8, 0xffc);
	for (int n = 0; n < 24; n++) {
		while (ref->m_counter != 0xfff) E();
		g_exck = 0; idle(1);
		if (n & 1) clock(0, (n & 2) ? 1 : 0, (n & 2) ? 0 : 1, (n & 4) ? 9 : 13, 3, 0, 1, 0);
		else { clock(0, 0, 0, 0, 3, 0, 1, 0); clock(0, (n & 2) ? 1 : 0, (n & 2) ? 0 : 1, (n & 4) ? 9 : 13, 3, 0, 1, 0); }
		g_exck = 1;
	}
	// sound mailbox
	for (int n = 0; n < 64; n++) {
		W((r.next() & 1) ? 11 : 15, r.next() & 0xffff, 1 + (r.next() % 3));
		if (r.next() & 1) Z();
		clock(0, 0, 1, (r.next() & 1) ? 11 : 15, 3, r.next(), g_exck, 1);    // zrd + sound write in one clock
		Z(); Z();
	}
	// X-board frame: exck = V0 (one level per 262-line frame line), IRQ handler acks via read 9
	W(8, 0xf80); W(10, 1);
	for (int line = 0; line < 262 * 8; line++) {
		g_exck = line & 1;
		idle(3);
		if (top->irq) R(9);
	}
	// every offset read and written once with random data
	for (unsigned k = 0; k < 16; k++) { W(k, r.next()); R(k); }
}

static void random_run(rng &r, unsigned long long clocks, bool timer_heavy)
{
	clock(1, 0, 0, 0, 3, 0, 0, 0);
	unsigned exck_p = timer_heavy ? 500 : 20 + r.next() % 400;    // per-mille chance of toggling exck each clock
	if (timer_heavy) { W(10, 1); W(8, 0xff0 + (r.next() & 15)); }
	for (unsigned long long i = 0; i < clocks; i++) {
		if ((r.next() & 0xffff) == 0) exck_p = timer_heavy ? 300 + r.next() % 700 : 20 + r.next() % 600;
		if (r.next() % 1000 < exck_p) g_exck ^= 1;
		const unsigned k = r.next() % 1000;
		const int zrd = (r.next() % 100) < 5;
		if (k < 1 && !timer_heavy) { clock(1, 0, 0, r.next() & 15, 3, r.next(), g_exck, zrd); continue; }
		if (timer_heavy && k < 1 && (r.next() % 200) == 0) { clock(1, 0, 0, 0, 3, 0, g_exck, 0); W(10, 1); W(8, 0xf00 + (r.next() & 0xff)); continue; }
		if (k < (timer_heavy ? 150u : 550u)) {
			unsigned a;
			if (timer_heavy) { static const unsigned TA[] = { 8, 9, 10, 12, 13, 14, 11, 15, 2, 4, 0, 1, 3, 5, 6, 7 }; a = TA[r.next() % 16]; }
			else a = (r.next() & 3) ? r.next() & 15 : (r.next() & 7);
			unsigned d = rnd_data(r);
			if ((timer_heavy || (r.next() & 1)) && (a == 8 || a == 12)) d = 0xf00 + (r.next() & 0xff) + ((r.next() & 7) == 0 ? (r.next() & 0xfff) : 0);
			if (a == 10 || a == 14) d = (r.next() % 8) ? 1 : 0;
			const unsigned be = (r.next() % 5) ? 3 : 1 + (r.next() & 1);
			if (r.next() % 100 < 40) clock(0, 1, 0, a, be, 0, g_exck, zrd);
			else clock(0, 0, 1, a, be, d, g_exck, zrd);
		} else clock(0, 0, 0, r.next() & 15, 3, r.next(), g_exck, zrd);
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new sega_315_5250_compare_timer_device(mc, "cmp", nullptr, 0);
	ref->device_start();
	const std::string mode = argc > 1 ? argv[1] : "directed";
	top->clk = 0; top->exck = 0; top->eval();
	if (mode == "directed") {
		rng r{ 0x9e3779b97f4a7c15ULL ^ (unsigned long long)atoi(argc > 2 ? argv[2] : "1") };
		directed(r);
	} else if (mode == "rand" || mode == "timer") {
		const unsigned long long clocks = strtoull(argv[2], nullptr, 0);
		rng r{ 0x2545F4914F6CDD1DULL * (unsigned long long)(atoi(argv[3]) + 1) };
		random_run(r, clocks, mode == "timer");
	} else { printf("unknown mode %s\n", mode.c_str()); return 2; }
	printf("PASS %s: clocks %llu, reads %llu, writes %llu, zrd %llu, exck edges %llu, resets %llu, compares %llu, mismatches 0\n",
	       mode.c_str(), n_clk, n_rd, n_wr, n_zrd, n_edge, n_rst, n_cmp);
	printf("COV");
	for (int i = 0; i < C_NCOV; i++) printf(" %llu", cov[i]);
	printf("\n");
	delete top;
	return 0;
}
