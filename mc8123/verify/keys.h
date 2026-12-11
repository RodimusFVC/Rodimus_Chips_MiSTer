// keys.h -- the test key list shared by tb_mc8123.cpp and tb_z80.cpp.
// Keys 0..6 are synthetic; keys 7.. are built with generate_key() and the seed table that mc8123_ref.h carries from
// the comment at the top of MAME's mc8123.cpp (the LCG MAME documents).  Nothing is read from a ROM file.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "mc8123_ref.h"

//----------------------------------------------------------------------------------------------------------------------
// key list
//----------------------------------------------------------------------------------------------------------------------
struct LcgPick { const char *cpu; const char *game; };
static const LcgPick lcg_picks[] = {
	{ "317-0054", nullptr },        // Shinobi sound CPU (16B shinobi3 / shinobi4)
	{ "317-0066", nullptr },        // Altered Beast sound CPU (16B altbeast2 / altbeast4)
	{ nullptr, "Center Court" },    // Center Court sound CPU (16B cencourt)
	{ "317-0029", nullptr },        // Block Gal (System 1)
	{ "317-0040", nullptr },        // Toki no Senshi (System 2)
	{ "317-0043", nullptr },        // Wonder Boy Monster Land (System 2)
	{ "317-0064", nullptr },        // Ufo Senshi Yohko Chan (System 2)
	{ "317-5014", nullptr },        // DakkoChan (System 2)
};
static const int NRAND = 7;          // keys 0..6 synthetic, 7.. LCG
static const int NKEYS = NRAND + (int)(sizeof lcg_picks / sizeof lcg_picks[0]);

static const mc8123_seed_row *lcg_row(int i)
{
	for (unsigned r = 0; r < mc8123_seed_count; r++) {
		const mc8123_seed_row &w = mc8123_seed_rows[r];
		if (lcg_picks[i].cpu && !strcmp(w.cpu, lcg_picks[i].cpu)) return &w;
		if (lcg_picks[i].game && !strncmp(w.game, lcg_picks[i].game, strlen(lcg_picks[i].game))) return &w;
	}
	fprintf(stderr, "seed row %d not found\n", i); exit(2);
}

static void key_name(int k, char *out, size_t n)
{
	static const char *syn[NRAND] = { "random A", "random B", "random C (1/8 FF)", "random D (1/2 FF)", "all FF",
	                                  "all 00", "ramp (i*37 + i/256)" };
	if (k < NRAND) snprintf(out, n, "%s", syn[k]);
	else { const mc8123_seed_row *w = lcg_row(k - NRAND);
	       snprintf(out, n, "LCG %s %s seed %06X bound %04X", w->cpu, w->game, w->seed, w->upper); }
}

static void make_key(int k, uint8_t (&key)[0x2000])
{
	uint64_t rs = 0x9e3779b97f4a7c15ull * (uint64_t)(k + 1);
	auto rnd = [&rs]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; };
	for (int i = 0; i < 8; i++) rnd();
	for (int i = 0; i < 0x2000; i++) {
		switch (k) {
		case 0: case 1: key[i] = (uint8_t)rnd(); break;
		case 2: key[i] = (rnd() & 7) ? (uint8_t)rnd() : 0xff; break;
		case 3: key[i] = (rnd() & 1) ? (uint8_t)rnd() : 0xff; break;
		case 4: key[i] = 0xff; break;
		case 5: key[i] = 0x00; break;
		case 6: key[i] = (uint8_t)(i * 37 + (i >> 8)); break;
		default: break;
		}
	}
	if (k >= NRAND) { const mc8123_seed_row *w = lcg_row(k - NRAND); generate_key(key, w->seed, w->upper); }
}

