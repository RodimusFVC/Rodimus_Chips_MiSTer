// tb_c116.cpp -- lockstep bench: namco_c116 (Verilator) against MAME's own namco_c116_device and the window arithmetic of
// namcos1_state::screen_update (ref_c116.h). The bench owns the three palette RAMs (the board's 6264s) as two-port RAMs
// with one clock to q (port A = the chip's CPU port, port B = its pixel port), like the core's pool blocks.
// Every clock: register file and the RAMs against MAME's m_regs / m_ram_r/g/b after any write; dout against MAME's
// read() whenever the address was held for the previous clock without a write; the pixel output against the value
// expected two clocks earlier: black outside the clip rectangle MAME's screen_update hands to the tilemap draw (computed
// from the registers of that clock, with cliprect = the System 1 visible area), else the RAM bytes. Exit 1 on mismatch.
//   directed <seed>        every RAM / register byte lane, register mirrors, window edges swept pixel by pixel
//   window <clocks> <seed> window-register-heavy traffic, pixels clustered around the window edges
//   rand <clocks> <seed>   random CPU traffic over the whole 32 KB window + random pixels, occasional resets
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_c116.h"

static Vtb_top *top;
static namco_c116_device *ref;
static namcos1_state drv;
static u8 ram[3][0x2000];
static u8 qa[3], qb[3];
static unsigned long long n_clk = 0, n_cmp = 0;
static const rectangle VIS = { 9 + 8 * 8, 9 + 44 * 8 - 1, 2 * 8, 30 * 8 - 1 };   // namcos1.cpp set_raw visible area

struct pend { int valid, black; u8 r, g, b; };
static pend pipe1;                              // expected r/g/b of the previous clock's pixel
static int prev_a = -1, prev_wr = 0;

enum { C_WR_R, C_WR_G, C_WR_B, C_WR_REG_HI, C_WR_REG_LO, C_RD_RAM, C_RD_REG, C_REG_MIRROR, C_PIX_IN, C_PIX_OUT, C_EDGE_L,
       C_EDGE_R, C_EDGE_T, C_EDGE_B, C_EMPTY, C_RST, C_NCOV };
static const char *COVN[] = { "write R", "write G", "write B", "write reg hi", "write reg lo", "read RAM", "read reg",
	"register mirror (a >= 0x2000 or a[10:4] != 0)", "pixel inside", "pixel outside", "x on left edge", "x on right edge",
	"y on top edge", "y on bottom edge", "empty window", "reset" };
static unsigned long long cov[C_NCOV];

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu)\n", what, got, want, n_clk);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }

// MAME's clip rectangle for the current registers (empty -> screen_update returns before drawing: all black)
static bool mame_clip(rectangle &c)
{
	screen_device scr; bitmap_ind16 bm;
	drv.t.draws = 0;
	drv.screen_update(scr, bm, VIS);
	if (!drv.t.draws) return false;
	c = drv.t.clip;
	return true;
}

static void clock(int rst, int wr, unsigned a, unsigned din, unsigned pa, unsigned x, unsigned y)
{
	top->rst = rst; top->wr = wr; top->a = a; top->din = din; top->pix_a = pa; top->x = x; top->y = y;
	top->cpu_ram_q_r = qa[0]; top->cpu_ram_q_g = qa[1]; top->cpu_ram_q_b = qa[2];
	top->pix_q_r = qb[0]; top->pix_q_g = qb[1]; top->pix_q_b = qb[2];
	top->clk = 0; top->eval();

	// combinational checks
	const unsigned sel = (a >> 11) & 3;
	eq("cpu_ram_a", top->cpu_ram_a, ((a & 0x6000) >> 2) | (a & 0x7ff));
	eq("cpu_ram_we", top->cpu_ram_we, (wr && sel != 3) ? (1u << sel) : 0);
	eq("pix_ram_a", top->pix_ram_a, pa);
	eq("irq_line", top->irq_line, ref->m_regs[5] & 0xff);
	if (!rst && (int)a == prev_a && !prev_wr) {
		eq("dout", top->dout, ref->read(a));
		cov[sel == 3 ? C_RD_REG : C_RD_RAM]++;
	}

	// expected pixel for this clock's inputs (registers as of now, before this clock's write)
	pend p{ 1, 1, 0, 0, 0 };
	rectangle c;
	const bool any = mame_clip(c);
	const bool in = any && (int)x >= c.min_x && (int)x <= c.max_x && (int)y >= c.min_y && (int)y <= c.max_y;
	p.black = !in;
	cov[in ? C_PIX_IN : C_PIX_OUT]++;
	if (!any) cov[C_EMPTY]++;
	if (any) {
		if ((int)x == c.min_x) cov[C_EDGE_L]++;
		if ((int)x == c.max_x) cov[C_EDGE_R]++;
		if ((int)y == c.min_y) cov[C_EDGE_T]++;
		if ((int)y == c.max_y) cov[C_EDGE_B]++;
	}

	// the clock edge: RAM ports (read old data), MAME write, chip
	const u8 nqa[3] = { ram[0][top->cpu_ram_a], ram[1][top->cpu_ram_a], ram[2][top->cpu_ram_a] };
	const u8 nqb[3] = { ram[0][pa], ram[1][pa], ram[2][pa] };
	p.r = nqb[0]; p.g = nqb[1]; p.b = nqb[2];        // the pixel's RAM bytes arrive at the next clock (port B q)
	for (int k = 0; k < 3; k++) if (top->cpu_ram_we & (1 << k)) ram[k][top->cpu_ram_a] = din;
	if (rst) {
		std::fill(std::begin(ref->m_regs), std::end(ref->m_regs), 0);
		if (wr && sel != 3) ref->write(a, din);      // the RAMs are not the chip's: a write still reaches them
		cov[C_RST]++;
	} else if (wr) {
		ref->write(a, din);
		if (sel == 3) { cov[(a & 1) ? C_WR_REG_LO : C_WR_REG_HI]++; if ((a & 0x6000) || (a & 0x7f0)) cov[C_REG_MIRROR]++; }
		else cov[C_WR_R + sel]++;
	}
	top->clk = 1; top->eval();
	n_clk++;
	memcpy(qa, nqa, 3); memcpy(qb, nqb, 3);

	// state after the edge
	for (int i = 0; i < 8; i++) { char nm[16]; snprintf(nm, sizeof nm, "reg %d", i); eq(nm, top->tb_top__DOT__dut__DOT__regs[i], ref->m_regs[i]); }
	if (wr && sel != 3) {
		const unsigned ra = ((a & 0x6000) >> 2) | (a & 0x7ff);
		eq("ram R", ram[0][ra], ref->m_ram_r[ra]); eq("ram G", ram[1][ra], ref->m_ram_g[ra]); eq("ram B", ram[2][ra], ref->m_ram_b[ra]);
	}
	// pixel pipeline: inputs of clock t -> r/g/b after the edge that ends clock t+1 (port B q, then the output register)
	if (pipe1.valid) {
		eq("r", top->r, pipe1.black ? 0 : pipe1.r);
		eq("g", top->g, pipe1.black ? 0 : pipe1.g);
		eq("b", top->b, pipe1.black ? 0 : pipe1.b);
	}
	pipe1 = p;
	prev_a = rst ? -1 : (int)a; prev_wr = wr;
}

static void wreg(int reg, unsigned v, unsigned pa = 0, unsigned x = 100, unsigned y = 100)
{
	clock(0, 1, 0x1800 | (reg << 1), v >> 8, pa, x, y);
	clock(0, 1, 0x1801 | (reg << 1), v & 0xff, pa, x, y);
}

static void directed()
{
	clock(1, 0, 0, 0, 0, 100, 100);
	for (unsigned a = 0; a < 0x8000; a += 0x100) { clock(0, 1, a | (a >> 8 & 0xff), a >> 7, a & 0x1fff, 80, 20); clock(0, 0, a | (a >> 8 & 0xff), 0, 0, 80, 20); clock(0, 0, a | (a >> 8 & 0xff), 0, 0, 80, 20); }
	for (int reg = 0; reg < 8; reg++) { wreg(reg, 0x1234 * (reg + 1)); clock(0, 0, 0x1800 | (reg << 1), 0, 0, 0, 0); clock(0, 0, 0x1800 | (reg << 1), 0, 0, 0, 0); clock(0, 0, 0x7ff1 | (reg << 1), 0, 0, 0, 0); clock(0, 0, 0x7ff1 | (reg << 1), 0, 0, 0, 0); }
	// typical window, then sweep every pixel of the visible area (plus one line / column outside the window)
	wreg(0, 73 + 1 + 20); wreg(1, 360 + 2 - 30); wreg(2, 16 + 0x11 + 10); wreg(3, 239 + 0x12 - 12);
	for (unsigned y = 16; y <= 239; y++) for (unsigned x = 73; x <= 360; x++) clock(0, 0, 0, 0, (x * 7 + y) & 0x1fff, x, y);
	// empty and inverted windows, register written mid-sweep
	wreg(0, 300); wreg(1, 100);
	for (unsigned x = 73; x <= 360; x += 3) clock(0, 0, 0, 0, x, x, 100);
	wreg(0, 0); wreg(1, 0xffff); wreg(2, 0); wreg(3, 0xffff);
	for (unsigned x = 73; x <= 360; x += 3) clock(0, 0, 0, 0, x, x, 17);
	for (int i = 0; i < 4; i++) clock(0, 0, 0, 0, 0, 100, 100);
}

static void random_run(unsigned long long clocks, unsigned seed, bool window_mode)
{
	rng r{ 0x9e3779b97f4a7c15ULL ^ ((unsigned long long)seed * 0x100000001b3ULL) };
	for (int i = 0; i < 8; i++) r.next();
	clock(1, 0, 0, 0, 0, 100, 100);
	unsigned a = 0;
	for (unsigned long long i = 0; i < clocks; i++) {
		const int rst = (r.next() % 500000) == 0;
		int wr = 0; unsigned din = r.next() & 0xff;
		if (r.next() % 3 == 0) {                         // new CPU address (else hold it: a read)
			if (window_mode && r.next() % 2) {
				const int reg = r.next() % 4;
				const unsigned base[4] = { 74, 362, 33, 257 };
				const unsigned v = (r.next() % 8 == 0) ? (r.next() & 0xffff) : (unsigned)((int)base[reg] - 40 + (int)(r.next() % 80));
				a = 0x1800 | (reg << 1) | (r.next() & 1) | (r.next() & 0x6000);
				din = (a & 1) ? (v & 0xff) : (v >> 8);
			} else a = r.next() & 0x7fff;
			wr = r.next() % 2;
		}
		unsigned x, y;
		if (window_mode) {
			const unsigned l = ref->m_regs[0] - 1, rr = ref->m_regs[1] - 2, t = ref->m_regs[2] - 0x11, bb = ref->m_regs[3] - 0x12;
			const unsigned ex[4] = { l, rr, t, bb };
			x = (r.next() % 2) ? ex[r.next() % 2] + (r.next() % 3) - 1 : 73 + r.next() % 288;
			y = (r.next() % 2) ? ex[2 + r.next() % 2] + (r.next() % 3) - 1 : 16 + r.next() % 224;
			if (x < 73 || x > 360) x = 73 + r.next() % 288;
			if (y < 16 || y > 239) y = 16 + r.next() % 224;
		} else { x = 73 + r.next() % 288; y = 16 + r.next() % 224; }
		clock(rst, wr, a, din, r.next() & 0x1fff, x, y);
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new namco_c116_device;
	ref->device_start();
	drv.m_c116 = ref;
	const std::string mode = argc > 1 ? argv[1] : "directed";
	if (mode == "directed") directed();
	else if (mode == "window") random_run(strtoull(argv[2], nullptr, 0), argc > 3 ? atoi(argv[3]) : 1, true);
	else if (mode == "rand") random_run(strtoull(argv[2], nullptr, 0), argc > 3 ? atoi(argv[3]) : 1, false);
	else { printf("usage: %s directed|window|rand <clocks> [seed]\n", argv[0]); return 2; }
	int holes = 0;
	for (int i = 0; i < C_NCOV; i++) {
		if (mode == "rand" && i >= C_EDGE_L && i <= C_EDGE_B) continue;   // window edges are the window mode's job
		if (!cov[i]) { printf("coverage hole: %s\n", COVN[i]); holes++; }
	}
	printf("PASS %s: %llu clocks, %llu compares, 0 mismatches, %d coverage holes\n", mode.c_str(), n_clk, n_cmp, holes);
	delete top;
	return 0;
}
