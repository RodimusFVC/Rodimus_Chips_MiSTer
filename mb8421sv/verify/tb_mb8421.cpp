// mb8421sv lockstep bench: RTL flags vs MAME's own dual_port_mailbox_ram_base (ref_mb8421.h) for <u16, 11, 16>
// (M72's MB8421 + MB8431 pair) and <u8, 10, 8> (IDT7130). Per clock: left access, then right access, then compare.
//   usage: Vtb_top rand <clocks> <seed>
#include "ref_mb8421.h"
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
double sc_time_stamp() { return 0; }
template <typename T, unsigned A, unsigned D> struct Ref : dual_port_mailbox_ram_base<T, A, D> {
	machine_config mc; int l = 0, r = 0;
	Ref() : dual_port_mailbox_ram_base<T, A, D>(mc, 0, "r", nullptr, 0) {
		this->m_intl_callback.f = [this](int s) { l = s; }; this->m_intr_callback.f = [this](int s) { r = s; };
		this->device_start(); this->device_reset();
	}
};
int main(int argc, char **argv)
{
	if (argc < 4 || strcmp(argv[1], "rand")) { printf("usage: %s rand <clocks> <seed>\n", argv[0]); return 2; }
	long n = atol(argv[2]); std::mt19937_64 rng(atol(argv[3]));
	auto R = [&](int m) { return int(rng() % m); };
	auto addr = [&](int aw) { int top = (1 << aw) - 1; int k = R(8); return k < 3 ? top : k < 6 ? top - 1 : R(1 << aw); };
	Vtb_top *t = new Vtb_top;
	Ref<u16, 11, 16> m11; Ref<u8, 10, 8> m10;
	t->clk = 0; t->rst = 1; t->eval(); t->clk = 1; t->eval(); t->clk = 0; t->eval(); t->rst = 0;
	long fails = 0, acc = 0, set = 0;
	for (long c = 1; c <= n; c++) {
		int rst = R(5000) == 0, la = R(3) == 0, ra = R(3) == 0, lw = R(2), rw = R(2), lad = addr(11), rad = addr(11);
		t->rst = rst; t->l_acc = la; t->l_we = lw; t->l_addr = lad; t->r_acc = ra; t->r_we = rw; t->r_addr = rad;
		if (rst) { m11.device_reset(); m10.device_reset(); }
		else {
			if (la) { if (lw) { m11.left_w(lad, u16(rng())); m10.left_w(lad & 0x3FF, u8(rng())); } else { m11.left_r(lad); m10.left_r(lad & 0x3FF); } }
			if (ra) { if (rw) { m11.right_w(rad, u16(rng())); m10.right_w(rad & 0x3FF, u8(rng())); } else { m11.right_r(rad); m10.right_r(rad & 0x3FF); } }
			acc += la + ra;
		}
		t->clk = 1; t->eval(); t->clk = 0; t->eval();
		set += m11.l + m11.r;
		if (t->intl11 != m11.l || t->intr11 != m11.r || t->intl10 != m10.l || t->intr10 != m10.r) {
			if (fails++ < 10) printf("clk %ld: rtl11 %d%d mame11 %d%d rtl10 %d%d mame10 %d%d\n", c, t->intl11, t->intr11,
			                         m11.l, m11.r, t->intl10, t->intr10, m10.l, m10.r);
		}
	}
	printf("mb8421sv lockstep: %ld clocks, %ld accesses, flag-high clock-instances %ld: %s (%ld mismatches)\n", n, acc, set,
	       fails ? "FAIL" : "PASS", fails);
	delete t; return fails ? 1 : 0;
}
