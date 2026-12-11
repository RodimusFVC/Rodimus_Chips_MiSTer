// tb_5248.cpp -- lockstep bench: sega_315_5248 (Verilator) against MAME's own sega_315_5248_multiplier_device (ref_5248.h).
// After every clock the read value of all four offsets is compared (dout is combinational in a, so the bench sets a and
// re-evaluates without a clock edge). Exit code 1 on the first mismatch.
//   directed <seed>          edge operand pairs (every pair of 48 edge values), offset aliases, byte lanes, reset
//   exh <x_first> <x_end>    exhaustive: X in [x_first, x_end), every Y; compares offsets 2 and 3 for each pair
//   rand <ops> <seed>        random writes (offset 0-3, byte enables, edge-biased data), idle clocks, resets
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_5248.h"

static Vtb_top *top;
static machine_config mc;
static sega_315_5248_multiplier_device *ref;
static unsigned long long n_clk = 0, n_cmp = 0, n_wr = 0, n_rst = 0, n_pairs = 0;

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static const unsigned EDGE[] = { 0x0000, 0x0001, 0x0002, 0x0003, 0x007f, 0x0080, 0x00ff, 0x0100, 0x0101, 0x7ffe, 0x7fff,
	0x8000, 0x8001, 0x8002, 0xff7f, 0xff80, 0xfffe, 0xffff, 0xff00, 0x00fe, 0x5555, 0xaaaa, 0x3fff, 0x4000, 0xc000, 0xbfff,
	0x0fff, 0xf000, 0x1000, 0xefff, 0x00aa, 0xaa00, 0x1234, 0xedcb, 0x7f00, 0x80ff, 0x0081, 0xff81, 0x4001, 0xc001, 0x2aaa,
	0xd555, 0x0007, 0xfff9, 0x0010, 0xfff0, 0x6000, 0xa000 };
static const int NEDGE = sizeof(EDGE) / sizeof(EDGE[0]);

static void fail(const char *what, unsigned off, unsigned got, unsigned want)
{
	printf("MISMATCH %s offset %u: rtl %04X mame %04X (clock %llu, X %04X Y %04X)\n", what, off, got, want, n_clk,
	       ref->m_regs[0], ref->m_regs[1]);
	exit(1);
}

// one clock: present (rst, wr, a, be, din), rising edge, then the same operation on the reference
static void clock(int rst, int wr, unsigned a, unsigned be, unsigned din)
{
	top->rst = rst; top->wr = wr; top->a = a; top->be = be; top->din = din;
	top->clk = 0; top->eval();
	top->clk = 1; top->eval();
	n_clk++;
	if (rst) { ref->device_reset(); n_rst++; }
	else if (wr) {
		const u16 mask = (be & 2 ? 0xff00 : 0) | (be & 1 ? 0x00ff : 0);
		ref->write(a, din, mask);
		ref->machine().scheduler().flush();
		n_wr++;
	}
	top->wr = 0; top->rst = 0;
}

static void compare(unsigned first, unsigned last)
{
	for (unsigned k = first; k <= last; k++) {
		top->a = k; top->eval();
		const unsigned want = ref->read(k);
		n_cmp++;
		if (top->dout != want) fail("read", k, top->dout, want);
	}
}

static void wr_cmp(unsigned a, unsigned be, unsigned d) { clock(0, 1, a, be, d); compare(0, 3); }

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new sega_315_5248_multiplier_device(mc, "mul", nullptr, 0);
	ref->device_start();
	const std::string mode = argc > 1 ? argv[1] : "directed";
	clock(1, 0, 0, 0, 0);
	compare(0, 3);

	if (mode == "directed") {
		rng r{ 0x9e3779b97f4a7c15ULL ^ (unsigned long long)atoi(argc > 2 ? argv[2] : "1") };
		for (int i = 0; i < NEDGE; i++)
			for (int j = 0; j < NEDGE; j++) {
				wr_cmp(0, 3, EDGE[i]);
				wr_cmp(1, 3, EDGE[j]);
				n_pairs++;
				wr_cmp(2, 3, EDGE[j]);                       // offset 2 aliases X
				wr_cmp(3, 3, EDGE[i]);                        // offset 3 aliases Y
				n_pairs++;
				wr_cmp(r.next() & 3, 1 + (r.next() % 3), r.next() & 0xffff);   // byte lanes
			}
		for (int i = 0; i < 64; i++) { clock(1, 0, 0, 0, 0); compare(0, 3); wr_cmp(r.next() & 3, 3, r.next()); }
		// a write in the same clock as reset: reset wins
		clock(1, 1, 0, 3, 0x1234); compare(0, 3);
		// back-to-back: write then read in the very next clock (dout follows the new operand)
		for (int i = 0; i < 4096; i++) { wr_cmp(r.next() & 1, 3, EDGE[r.next() % NEDGE]); }
	} else if (mode == "exh") {
		const unsigned x0 = strtoul(argv[2], nullptr, 0), x1 = strtoul(argv[3], nullptr, 0);
		for (unsigned x = x0; x < x1; x++) {
			wr_cmp(0, 3, x);
			for (unsigned y = 0; y < 65536; y++) {
				clock(0, 1, 1, 3, y);
				compare(2, 3);
				n_pairs++;
			}
		}
	} else if (mode == "rand") {
		const unsigned long long ops = strtoull(argv[2], nullptr, 0);
		rng r{ 0x2545F4914F6CDD1DULL * (unsigned long long)(atoi(argv[3]) + 1) };
		for (unsigned long long i = 0; i < ops; i++) {
			const unsigned k = r.next() % 1000;
			if (k < 2) clock(1, (r.next() & 1), r.next() & 3, 3, r.next());
			else if (k < 700) {
				const unsigned d = (r.next() & 3) ? EDGE[r.next() % NEDGE] ^ ((r.next() & 7) == 0 ? r.next() & 0xffff : 0) : r.next() & 0xffff;
				const unsigned be = (r.next() & 3) ? 3 : 1 + (r.next() & 1);
				clock(0, 1, r.next() & 3, be, d);
			} else clock(0, 0, r.next() & 3, r.next() & 3, r.next());
			compare(0, 3);
		}
	} else {
		printf("unknown mode %s\n", mode.c_str());
		return 2;
	}
	printf("PASS %s: clocks %llu, writes %llu, resets %llu, operand pairs %llu, reads compared %llu, mismatches 0\n",
	       mode.c_str(), n_clk, n_wr, n_rst, n_pairs, n_cmp);
	delete top;
	return 0;
}
