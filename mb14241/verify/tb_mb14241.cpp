// tb_mb14241.cpp -- lockstep bench: mb14241 (Verilator) against MAME's own mb14241_device (ref_mb14241.h).
// After every clock the whole state (15-bit window, 3-bit count) and the read value are compared. Exit 1 on the first
// mismatch.
//   exh <cnt_first> <cnt_end>   exhaustive: every state (window 0-7FFF x count in [cnt_first, cnt_end)) x every
//                               operation (data write 00-FF, count write 00-FF, both in one clock 00-FF, idle, reset)
//   rand <clocks> <seed>        random strobes (data / count / both / idle / reset), random data
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_mb14241.h"

#define U(n) (top->tb_top__DOT__dut__DOT__##n)

static Vtb_top *top;
static machine_config mc;
static mb14241_device *ref;
static unsigned long long n_clk = 0, n_cmp = 0, n_dw = 0, n_cw = 0, n_rst = 0, n_trans = 0;

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void compare(const char *where)
{
	n_cmp++;
	const unsigned want = ref->shift_result_r();
	if (top->dout != want || U(win) != ref->m_shift_data || U(cnt) != ref->m_shift_count) {
		printf("MISMATCH %s (clock %llu): rtl window %04X count %u dout %02X; mame window %04X count %u read %02X\n",
		       where, n_clk, (unsigned)U(win), (unsigned)U(cnt), (unsigned)top->dout, ref->m_shift_data,
		       ref->m_shift_count, want);
		exit(1);
	}
}

// one clock: present the strobes, rising edge, the same operation on the reference, compare
static void clock(int rst, int cw, int dw, unsigned din)
{
	top->rst = rst; top->cnt_wr = cw; top->data_wr = dw; top->din = din;
	top->clk = 0; top->eval();
	top->clk = 1; top->eval();
	n_clk++;
	if (rst) { ref->device_reset(); n_rst++; }
	else {
		if (dw) { ref->shift_data_w(din); n_dw++; }
		if (cw) { ref->shift_count_w(din); n_cw++; }
	}
	top->rst = 0; top->cnt_wr = 0; top->data_wr = 0;
	top->clk = 0; top->eval();
	compare("after clock");
}

// reach window w, count c through the chip's own ports: two data writes, one count write
static void set_state(unsigned w, unsigned c)
{
	clock(0, 0, 1, (w & 0x7f) << 1);
	clock(0, 0, 1, w >> 7);
	clock(0, 1, 0, ~c & 7);
	if (U(win) != w || U(cnt) != c) { printf("set_state failed\n"); exit(1); }
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new mb14241_device(mc, "mb14241", nullptr, 0);
	ref->device_start();
	const std::string mode = argc > 1 ? argv[1] : "rand";
	clock(1, 0, 0, 0);

	if (mode == "exh") {
		const unsigned c0 = strtoul(argv[2], nullptr, 0), c1 = strtoul(argv[3], nullptr, 0);
		for (unsigned c = c0; c < c1; c++)
			for (unsigned w = 0; w < 0x8000; w++)
				for (unsigned op = 0; op < 3 * 256 + 2; op++) {
					set_state(w, c);
					if (op < 256) clock(0, 0, 1, op);
					else if (op < 512) clock(0, 1, 0, op & 0xff);
					else if (op < 768) clock(0, 1, 1, op & 0xff);
					else if (op == 768) clock(0, 0, 0, w & 0xff);
					else clock(1, w & 1, (w >> 1) & 1, c);
					n_trans++;
				}
	} else if (mode == "rand") {
		const unsigned long long n = strtoull(argv[2], nullptr, 0);
		rng r{ 0x2545F4914F6CDD1DULL * (unsigned long long)(atoi(argv[3]) + 1) };
		for (unsigned long long i = 0; i < n; i++) {
			const unsigned k = r.next() % 1000;
			const unsigned d = r.next() & 0xff;
			if (k < 3) clock(1, r.next() & 1, r.next() & 1, d);
			else if (k < 500) clock(0, 0, 1, d);
			else if (k < 800) clock(0, 1, 0, d);
			else if (k < 820) clock(0, 1, 1, d);
			else clock(0, 0, 0, d);
		}
	} else {
		printf("unknown mode %s\n", mode.c_str());
		return 2;
	}
	printf("PASS %s: clocks %llu, data writes %llu, count writes %llu, resets %llu, transitions %llu, compares %llu, mismatches 0\n",
	       mode.c_str(), n_clk, n_dw, n_cw, n_rst, n_trans, n_cmp);
	delete top;
	return 0;
}
