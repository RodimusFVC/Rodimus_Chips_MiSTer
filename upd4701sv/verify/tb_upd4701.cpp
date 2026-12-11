// upd4701sv lockstep bench: RTL pins vs MAME's own upd4701_device (ref_upd4701.h). Per clock, random pin changes and
// counts are applied to MAME in the RTL's order (switches, resets, counts, /CS, X/Y, U/L), then D (while /CS is low),
// /CF and /SF are compared.   usage: Vupd4701sv rand <clocks> <seed>
#include "ref_upd4701.h"
#include "Vupd4701sv.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
double sc_time_stamp() { return 0; }
int main(int argc, char **argv)
{
	if (argc < 4 || strcmp(argv[1], "rand")) { printf("usage: %s rand <clocks> <seed>\n", argv[0]); return 2; }
	long n = atol(argv[2]); std::mt19937_64 rng(atol(argv[3]));
	auto R = [&](int m) { return int(rng() % m); };
	machine_config mc;
	upd4701_device *m = new upd4701_device(mc, "u", nullptr, 0);
	int cf = 1, sf = 1;
	m->m_cf_cb.f = [&](int s) { cf = s; }; m->m_sf_cb.f = [&](int s) { sf = s; };
	m->device_start();
	Vupd4701sv *t = new Vupd4701sv;
	int cs = 1, xy = 0, ul = 0, rx = 0, ry = 0, l = 1, r = 1, mi = 1;
	auto drive = [&]() { t->cs_n = cs; t->xy = xy; t->ul = ul; t->resetx = rx; t->resety = ry; t->left_n = l; t->right_n = r; t->middle_n = mi; };
	t->rst = 1; drive(); t->x_stb = 0; t->y_stb = 0; t->clk = 0; t->eval(); t->clk = 1; t->eval(); t->clk = 0; t->eval(); t->rst = 0;
	long fails = 0, latches = 0, dchk = 0;
	for (long c = 1; c <= n; c++) {
		if (R(6) == 0) l = !l;
		if (R(6) == 0) r = !r;
		if (R(9) == 0) mi = !mi;
		if (R(40) == 0) rx = !rx;
		if (R(40) == 0) ry = !ry;
		int xs = R(3) == 0, ys = R(3) == 0;
		int xd = R(4) == 0 ? 0 : (R(2) ? R(9) - 4 : R(8191) - 4095), yd = R(4) == 0 ? 0 : (R(2) ? R(9) - 4 : R(8191) - 4095);
		if (R(5) == 0) cs = !cs;
		if (R(4) == 0) xy = !xy;
		if (R(4) == 0) ul = !ul;
		// MAME, in the RTL's order
		m->left_w(l); m->right_w(r); m->middle_w(mi);
		m->resetx_w(rx); m->resety_w(ry);
		if (xs) m->x_add(s16(xd));
		if (ys) m->y_add(s16(yd));
		if (!cs && m->m_cs) latches++;
		m->cs_w(cs); m->xy_w(xy); m->ul_w(ul);
		drive(); t->x_stb = xs; t->x_d = xd & 0xfff; t->y_stb = ys; t->y_d = yd & 0xfff;
		t->clk = 1; t->eval(); t->clk = 0; t->eval();
		int bad = t->cf_n != cf || t->sf_n != sf || t->sf_n != m->sf_r() || t->cf_n != m->cf_r();
		if (!cs) { dchk++; if (t->d != m->d_r()) bad = 1; }
		if (bad && fails++ < 10)
			printf("clk %ld: d rtl %02X mame %02X cf %d/%d sf %d/%d cs %d xy %d ul %d\n", c, t->d, cs ? 0 : m->d_r(), t->cf_n, cf, t->sf_n, sf, cs, xy, ul);
	}
	printf("upd4701sv lockstep: %ld clocks, %ld /CS latches, %ld D compares: %s (%ld mismatches)\n", n, latches, dchk,
	       fails ? "FAIL" : "PASS", fails);
	delete t; delete m; return fails ? 1 : 0;
}
