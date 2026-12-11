// gen_tables.cpp -- derives the RTL's constants from MAME's own MSM5232 code (ref_msm5232.h).
//   gen_tables rom                       the pitch ROM (MAME's MSM5232_ROM) as RTL case lines
//   gen_tables <clock Hz> <cap1..cap8>   the per-board parameter override
// Per board: sample rate SR (clock / 16), update step US, noise step NSTEP, division width NB, and for every voice and
// each of the three envelope resistors (R51 attack, R52 decay 1 / release, R53 decay 2) a reciprocal K with
//     floor(D * K / 2^FSH) == (int)(D / rate0)      for every D in 0..32768
// (rate0 = MAME's double rate at duty 1), found from the exact feasible interval and checked exhaustively against
// MAME's own double division. Every other rate MAME uses is rate0 * 2^k exactly (checked here too), and
// (int)(D / (rate0 * 2^k)) == (int)(D / rate0) >> k, so the RTL uses K << (5 - k) at a shift of FSH + 5.
#include "ref_msm5232.h"
#include <cinttypes>

typedef unsigned __int128 u128;

static int duty_k(int i) { return (i & 4) ? (i & ~2) : i; }
static u128 cdiv(u128 a, u128 b) { return (a + b - 1) / b; }

int main(int argc, char **argv)
{
	if (argc == 2 && !strcmp(argv[1], "rom")) {
		for (int i = 0; i < 88; i++)
			printf("        7'h%02X: begin rom_pc = 9'd%d; rom_n = 3'd%d; end\n", i, MSM5232_ROM[i] & 0x1ff, (MSM5232_ROM[i] >> 9) & 7);
		return 0;
	}
	if (argc < 10) { fprintf(stderr, "usage: gen_tables rom | <clock> <cap1..cap8>\n"); return 2; }
	const u32 clock = (u32)strtoul(argv[1], nullptr, 0);
	double cap[8];
	for (int i = 0; i < 8; i++) cap[i] = strtod(argv[2 + i], nullptr);
	msm5232_device *d = ref_create(clock, cap);
	double r0[8][3];
	uint64_t K[8][3]; int F[8][3]; long long qmax = 0;
	for (int v = 0; v < 8; v++) {
		const int g = v >> 2;
		d->write(0x08 + g, 0); r0[v][0] = d->m_voi[v].ar_rate;
		d->write(0x0a + g, 0); r0[v][1] = d->m_voi[v].dr_rate;
		d->write(0x0a + g, 8); r0[v][2] = d->m_voi[v].dr_rate;
		if (d->m_voi[v].rr_rate != r0[v][1]) { fprintf(stderr, "rr != R52 base\n"); return 1; }
		for (int i = 0; i < 8; i++) {
			d->write(0x08 + g, i);
			if (d->m_voi[v].ar_rate != std::ldexp(r0[v][0], duty_k(i))) { fprintf(stderr, "attack %d not 2^k x base\n", i); return 1; }
		}
		for (int i = 0; i < 16; i++) {
			d->write(0x0a + g, i);
			if (d->m_voi[v].dr_rate != std::ldexp(r0[v][(i >> 3) ? 2 : 1], duty_k(i & 7))) { fprintf(stderr, "decay %d not 2^k x base\n", i); return 1; }
		}
		for (int r = 0; r < 3; r++) {
			int f;
			for (f = 0; f < 80; f++) {
				u128 lo = 0, hi = ~(u128)0;
				bool ok = true;
				for (int D = 1; D <= 32768; D++) {
					const long long q = (int)((double)D / r0[v][r]);
					if (q > qmax) qmax = q;
					const u128 a = cdiv((u128)q << f, (u128)D);
					const u128 b = cdiv((u128)(q + 1) << f, (u128)D) - 1;
					if (a > lo) lo = a;
					if (b < hi) hi = b;
					if (lo > hi) { ok = false; break; }
				}
				if (ok && (lo >> 60) == 0) { K[v][r] = (uint64_t)lo; F[v][r] = f; break; }
			}
			if (f == 80) { fprintf(stderr, "no K found for voice %d resistor %d\n", v, r); return 1; }
		}
	}
	int nb = 0; while ((qmax / (long long)d->m_rate) >> nb) nb++;
	int fsh = 0;
	for (int v = 0; v < 8; v++) for (int r = 0; r < 3; r++) if (F[v][r] > fsh) fsh = F[v][r];
	int kw = 1;
	for (int v = 0; v < 8; v++) for (int r = 0; r < 3; r++) {
		K[v][r] <<= (fsh - F[v][r]);
		while (K[v][r] >> kw) kw++;
		for (int D = 0; D <= 32768; D++)   // exhaustive recheck of the normalized constant, every duty shift
			for (int k = 0; k <= 5; k++) {
				const long long want = (int)((double)D / std::ldexp(r0[v][r], k));
				if ((long long)(((u128)D * (K[v][r] << (5 - k))) >> (fsh + 5)) != want) { fprintf(stderr, "recheck failed\n"); return 1; }
			}
	}
	if (d->m_noise_step >= 65536) { fprintf(stderr, "noise step >= 65536 (more than one LFSR step per sample)\n"); return 1; }
	printf("// gen_tables %u Hz, caps", clock);
	for (int i = 0; i < 8; i++) printf(" %g", cap[i]);
	printf(" (MAME rates checked: every D 0..32768 x every duty shift x 3 resistors x 8 voices)\n");
	printf("    parameter int SR    = %d,\n", d->m_rate);
	printf("    parameter int US    = %u,\n", d->m_UpdateStep);
	printf("    parameter int NSTEP = %d,\n", d->m_noise_step);
	printf("    parameter int NB    = %d,\n", nb);
	printf("    parameter int KW    = %d,\n", kw);
	printf("    parameter int FSH   = %d,\n", fsh);
	printf("    parameter logic [24*KW-1:0] KTAB = {\n");
	for (int v = 7; v >= 0; v--) {
		printf("        ");
		for (int r = 2; r >= 0; r--) printf("%d'h%" PRIX64 "%s", kw, K[v][r], (v || r) ? ", " : "");
		printf("   // voice %d: R53, R52, R51\n", v);
	}
	printf("    },\n");
	return 0;
}
