// gen_tables.cpp -- prints the RTL gain table from MAME's own TA7630 code (ref_ta7630.h): for every volume value v the
// float gain MAME's set_device_volume() hands to the sound stream, written exactly as gain = M * 2^(s - 30) with a
// 24-bit mantissa M and a shift s (0..7). Every float in (2^-7, 1] is exactly representable that way, which is what
// makes the RTL's rounding equal to rounding the exact product of MAME's float gain.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "ref_ta7630.h"

int main()
{
	machine_config mc;
	ta7630_device t(mc, "ta7630", nullptr, 0);
	t.device_start();
	device_sound_interface d(1);
	for (int v = 0; v < 16; v++) {
		t.set_device_volume(&d, v);
		const double g = d.gain[0];
		const double G = std::ldexp(g, 30);
		if (G != std::floor(G) || G > std::ldexp(1.0, 31)) { fprintf(stderr, "gain %d not exact at 2^-30\n", v); return 1; }
		unsigned long long gi = (unsigned long long)G;
		int s = 0;
		while (gi >= (1ull << 24)) { if (gi & 1) { fprintf(stderr, "no split\n"); return 1; } gi >>= 1; s++; }
		if (s > 7) { fprintf(stderr, "shift > 7\n"); return 1; }
		printf("        4'd%-2d: begin gm = 24'h%06llX; gs = 3'd%d; end   // %.9f (float %a)\n", v, gi, s, g, (double)d.gain[0]);
	}
	return 0;
}
