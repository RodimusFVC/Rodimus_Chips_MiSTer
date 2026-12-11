// tb_fd1089.cpp — exhaustive lockstep of rtl/fd1089.sv against MAME's code (fd1089_ref.h), one vector per clock.
//   usage: Vtb_top [all] [--first]       (--first: exit at the first mismatch; default counts them all)
// Classes:
//   decode   : chip {A,B} x key byte 0..255 x op/data x every 16-bit word, address varied randomly (must not matter)
//   keyaddr  : every word address 0..2^23-1 x op/data: key_a == the index MAME's decrypt_one reads
//   passthru : chip 0 and 3, random everything: dout == din
//   e2e      : random 8 KB key, random addresses/words, the caller's 1-clock ROM and key ports modelled, op/chip held
//              as the 68000 holds them: dout == MAME decrypt_one(addr, word, key, op) at the contracted latency
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include "Vtb_top.h"
#include "verilated.h"
#include "fd1089_ref.h"

#ifndef LAT
#define LAT 1
#endif

static Vtb_top *dut;
static uint64_t seed = 0x243f6a8885a308d3ull;
static inline uint64_t rnd() { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed; }

static bool first_only = false;
static uint64_t mism[4] = {0, 0, 0, 0}, nvec[4] = {0, 0, 0, 0};
static const char *cname[4] = { "decode", "keyaddr", "passthru", "e2e" };

static void fail(int cls, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
#include <cstdarg>
static void fail(int cls, const char *fmt, ...)
{
	if (mism[cls]++ < 5) {
		va_list ap; va_start(ap, fmt);
		fprintf(stderr, "MISMATCH %s: ", cname[cls]); vfprintf(stderr, fmt, ap); fprintf(stderr, "\n");
		va_end(ap);
	}
	if (first_only) { fprintf(stderr, "DIVERGENCE (first mismatch, class %s)\n", cname[cls]); exit(1); }
}

static inline void clock_once()
{
	dut->eval();                                            // inputs settle before the edge, as on a board
	dut->clk = 1; dut->eval();
	dut->clk = 0; dut->eval();
}

static fd1089a_device refA;
static fd1089b_device refB;
static inline fd1089_base_device &ref(int chip) { return chip == 2 ? static_cast<fd1089_base_device &>(refB) : refA; }

// ---- decode: pipelined, one vector per clock; expected value compared LAT-1 clocks after it was applied ----
struct Pend { uint16_t exp, w; int chip, k, op; };
static Pend pq[4]; static int np = 0;
static void dec_check()
{
	nvec[0]++;
	if (dut->dout != pq[0].exp)
		fail(0, "chip %d key %02x op %d din %04x: rtl %04x ref %04x", pq[0].chip, pq[0].k, pq[0].op, pq[0].w, dut->dout, pq[0].exp);
	for (int i = 1; i < np; i++) pq[i - 1] = pq[i];
	np--;
}
static void run_decode()
{
	static uint8_t key[0x2000];
	for (int chip = 1; chip <= 2; chip++)
		for (int k = 0; k < 256; k++) {
			memset(key, k, sizeof key);
			for (int op = 0; op < 2; op++)
				for (uint32_t w = 0; w < 65536; w++) {
					dut->chip = chip; dut->op = op; dut->key_d = k; dut->din = w;
					dut->a = rnd() & 0x7fffff;
					clock_once();
					pq[np++] = Pend{ ref(chip).decrypt_one(0, (uint16_t)w, key, op), (uint16_t)w, chip, k, op };
					if (np == LAT) dec_check();
				}
		}
	while (np > 0) { clock_once(); dec_check(); }              // flush: the last LAT-1 vectors
}

// ---- keyaddr: reference index found by probing MAME's decrypt_one with one-hot key arrays ----
static void run_keyaddr()
{
	static uint8_t K[13][0x2000];
	for (int j = 0; j < 12; j++) for (int i = 0; i < 0x2000; i++) K[j][i] = ((i & 0xfff) >> j) & 1;
	for (int i = 0; i < 0x2000; i++) K[12][i] = i >= 0x1000;
	uint16_t v0[2];
	for (int op = 0; op < 2; op++) {                        // a word decode() changes under key 1 (checked below)
		static uint8_t one[0x2000]; memset(one, 1, sizeof one);
		v0[op] = 0;
		bool ok = false;
		for (uint32_t w = 0; w < 65536 && !ok; w++) if (refA.decrypt_one(0, w, one, op) != w) { v0[op] = w; ok = true; }
		if (!ok) { fprintf(stderr, "no probe word\n"); exit(2); }
	}
	dut->chip = 1; dut->din = 0; dut->key_d = 0;
	for (int op = 0; op < 2; op++)
		for (uint32_t a = 0; a < (1u << 23); a++) {
			dut->a = a; dut->op = op;
			clock_once();
			int idx = 0;
			for (int j = 0; j < 12; j++) idx |= (refA.decrypt_one(a << 1, v0[op], K[j], op) != v0[op]) << j;
			int hi = refA.decrypt_one(a << 1, v0[op], K[12], op) != v0[op];   // 1 = data half
			int want = idx | (hi << 12);
			if (!!op == !!hi) fail(1, "probe sanity op %d hi %d a %06x", op, hi, a);
			nvec[1]++;
			if (dut->key_a != want) fail(1, "op %d word addr %06x: rtl key_a %04x ref %04x", op, a, dut->key_a, want);
		}
}

// ---- pass-through ----
static void run_passthru()
{
	for (uint32_t n = 0; n < 4000000; n++) {
		uint64_t r = rnd();
		dut->chip = (r & 1) ? 3 : 0; dut->op = (r >> 1) & 1; dut->key_d = r >> 8; dut->din = r >> 16;
		dut->a = (r >> 24) & 0x7fffff;
		uint16_t exp_din = dut->din;
		// din is stable for LAT clocks so the output at the end is the contracted result whatever LAT is
		for (int i = 0; i < LAT; i++) clock_once();
		nvec[2]++;
		if (dut->dout != exp_din) fail(2, "chip %d din %04x -> %04x", dut->chip, exp_din, dut->dout);
	}
}

// ---- end to end with the caller's 1-clock ROM/key ports ----
static inline uint16_t rom_word(uint32_t a, uint64_t salt)           // the ROM store, a hash of the address
{
	uint64_t h = (a + 1) * 0x9e3779b97f4a7c15ull ^ salt;
	h ^= h >> 29; h *= 0xbf58476d1ce4e5b9ull; h ^= h >> 32;
	return (uint16_t)h;
}

static void run_e2e()
{
	static uint8_t key[0x2000];
	const int ACCESSES = 6000000;
	for (int round = 0; round < 3; round++) {
		for (int i = 0; i < 0x2000; i++) key[i] = (rnd() & 7) ? (uint8_t)rnd() : 0;   // ~1/8 "don't decrypt" bytes
		uint64_t salt = rnd();
		for (int n = 0; n < ACCESSES / 3; n++) {
			uint64_t r = rnd();
			int chip = (int)(r % 3);                                  // 0 / 1 / 2
			int op = (r >> 4) & 1;
			uint32_t a = (uint32_t)(r >> 8) & 0x7fffff;
			if (n & 1) a &= 0x0fffff;                                  // half the accesses in the 1 MB a ROM really has
			dut->chip = chip; dut->op = op; dut->a = a;
			dut->din = rom_word(a ^ 0x155555, salt);                   // garbage for clock 0 (previous access's data)
			dut->key_d = (uint8_t)rnd();
			uint16_t w = rom_word(a, salt);
			// clock 0: address presented, ROM answers next clock; clocks 1..3: the answer is on din / key_d
			dut->eval();
			uint16_t kaddr = dut->key_a;
			clock_once();
			uint8_t kb = key[kaddr];
			dut->din = w; dut->key_d = kb;
			for (int c = 1; c <= 3; c++) {
				clock_once();
				if (c == LAT) {                                         // first clock at which dout is contracted valid
					uint16_t exp_w = chip == 0 ? w : ref(chip).decrypt_one(a << 1, w, key, op);
					nvec[3]++;
					if (dut->dout != exp_w)
						fail(3, "chip %d op %d a %06x din %04x key %02x: rtl %04x ref %04x", chip, op, a, w, kb, dut->dout, exp_w);
				}
			}
			// dout must stay put while inputs are held (c = LAT..3 gave the same value)
			uint16_t keep = dut->dout;
			clock_once();
			if (dut->dout != keep) fail(3, "dout moved with held inputs");
		}
	}
}

int main(int argc, char **argv)
{
	for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--first")) first_only = true;
	Verilated::commandArgs(argc, argv);
	dut = new Vtb_top;
	dut->clk = 0; dut->chip = 0; dut->op = 0; dut->a = 0; dut->din = 0; dut->key_d = 0;
	dut->eval();

	run_decode();
	run_keyaddr();
	run_passthru();
	run_e2e();

	uint64_t tot = 0, bad = 0;
	printf("fd1089 lockstep, STAGES=%d (latency %d)\n", LAT, LAT);
	for (int c = 0; c < 4; c++) {
		printf("  %-9s %12llu vectors  %llu mismatches\n", cname[c], (unsigned long long)nvec[c], (unsigned long long)mism[c]);
		tot += nvec[c]; bad += mism[c];
	}
	printf("  total     %12llu vectors  %llu mismatches\n", (unsigned long long)tot, (unsigned long long)bad);
	delete dut;
	if (bad) { fprintf(stderr, "DIVERGENCE\n"); return 1; }
	return 0;
}
