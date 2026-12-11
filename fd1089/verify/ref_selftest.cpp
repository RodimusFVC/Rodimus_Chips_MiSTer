// ref_selftest.cpp — fd1089_ref.h (MAME's code) against values worked out by hand from fd1089.cpp, plus structural
// properties MAME's own design implies.  g++ only.  Exit 0 = all passed.
#include <cstdio>
#include <cstring>
#include "fd1089_ref.h"

static int checks = 0, fails = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main()
{
	fd1089a_device a;
	fd1089b_device b;

	// ---- hand-derived from the source (see REPORT.md "hand vectors") ----
	// rearrange_key(0x01, opcode):  0x01 ^4 ^8 ^0x10 = 0x1d; BIT(~t,3)=0; BIT(t,7)=0; bitswap(5,7,6,4,2,3,1,0) = 0x1d;
	//                               BIT(t,6)=0 -> BIT(~t,4)=0 -> no change                        => 0x1d
	CHECK(a.rearrange_key(0x01, true) == 0x1d, "rearrange(01,op)=%02x", a.rearrange_key(0x01, true));
	// rearrange_key(0x01, data):    ^0x10 ^0x20 = 0x31; BIT(~t,3)=1 -> ^2 = 0x33; bitswap(1,0,6,4,3,5,2,7) = 0xd4;
	//                               BIT(t,6)=1 -> bitswap(7,6,2,4,5,3,1,0) = 0xf0; BIT(t,6)&BIT(t,5) -> ^0x10  => 0xe0
	CHECK(a.rearrange_key(0x01, false) == 0xe0, "rearrange(01,data)=%02x", a.rearrange_key(0x01, false));

	// decode(0x00, key 0x01, opcode): addr_params[1], family 5, data_params_a[5]   => A 0xb6; B: bit swaps only => 0x01
	CHECK(a.decode(0x00, 0x01, true) == 0xb6, "A op decode=%02x", a.decode(0x00, 0x01, true));
	CHECK(b.decode(0x00, 0x01, true) == 0x01, "B op decode=%02x", b.decode(0x00, 0x01, true));
	// decode(0x00, key 0x01, data): table 0xe0, addr_params[14], base[0xf4]=0xc9, family 0, data_params_a[0] => A 0x0f
	CHECK(a.decode(0x00, 0x01, false) == 0x0f, "A data decode=%02x", a.decode(0x00, 0x01, false));

	// decrypt_one packing: src = word bits {15..10, 6, 3}; result bits go back to the same positions (mask 0xfc48)
	static uint8_t key[0x2000];
	memset(key, 0, sizeof key);
	key[0x0000] = 0x01;                                         // opcode half, index 0
	key[0x1000] = 0x01;                                         // data half, index 0
	CHECK(a.decrypt_one(0, 0x0000, key, true)  == 0xb440, "A op word %04x", a.decrypt_one(0, 0x0000, key, true));
	CHECK(a.decrypt_one(0, 0x0000, key, false) == 0x0c48, "A data word %04x", a.decrypt_one(0, 0x0000, key, false));
	// bits outside the mask are untouched
	CHECK(a.decrypt_one(0, 0x03b7, key, true)  == ((0x03b7 & ~0xfc48) | (a.decrypt_one(0, 0x03b7, key, true) & 0xfc48)), "mask");
	CHECK((a.decrypt_one(0, 0x03b7, key, true) & ~0xfc48) == (0x03b7 & ~0xfc48), "unmasked bits changed");

	// key byte 0 = "don't decrypt": word returned unchanged for every word, both chips, both spaces
	int keep = 1;
	for (int w = 0; w < 65536; w++)
		for (int op = 0; op < 2; op++)
			keep &= a.decrypt_one(0x1234, w, key + 0x0800, op) == w && b.decrypt_one(0x1234, w, key + 0x0800, op) == w;
	CHECK(keep, "key 0 not a pass-through");

	// key index (tbl_num): which key byte decrypt_one reads.  Key array with only index I set to 1: a word that
	// decode() changes is changed iff the address maps to I.  Hand-picked: addr bits 1,3,5,9 -> idx bits 0..3, 23..16 -> 11..4
	struct { offs_t addr; int idx; } t[] = {
		{ 0x000002, 0x001 }, { 0x000008, 0x002 }, { 0x000020, 0x004 }, { 0x000200, 0x008 },
		{ 0x010000, 0x010 }, { 0x800000, 0x800 }, { 0xff0000, 0xff0 }, { 0xfffffe, 0xfff },
		{ 0x000004, 0x000 }, { 0x000010, 0x000 }, { 0x000100, 0x000 }, { 0x00fdd5, 0x000 + 0 },
	};
	t[11].idx = ((0x00fdd5 & 2) >> 1) | ((0x00fdd5 & 8) >> 2) | ((0x00fdd5 & 0x20) >> 3) | ((0x00fdd5 & 0x200) >> 6); // 0xfdd5: bits 1,3,5,9 -> 0,1,0,0? computed, not guessed
	uint16_t w0 = 0;
	for (int op = 0; op < 2; op++) {
		// find a word the key 0x01 changes
		uint16_t w = 0; bool found = false;
		for (int c = 0; c < 65536 && !found; c++) { if (a.decrypt_one(0, c, key + 0, op) != c) { /* key[0]=1 */ } }
		(void)w; (void)w0;
		for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
			static uint8_t k2[0x2000];
			memset(k2, 0, sizeof k2);
			k2[t[i].idx + (op ? 0 : 0x1000)] = 0x01;
			uint16_t x = 0x0000;                            // word 0 -> changed under key 1 (see 0xb440 / 0x0c48 above)
			CHECK(a.decrypt_one(t[i].addr, x, k2, op) != x, "addr %06x op %d: key idx %03x not used", t[i].addr, op, t[i].idx);
			// and a different index is not
			k2[t[i].idx + (op ? 0 : 0x1000)] = 0;
			k2[((t[i].idx + 1) & 0xfff) + (op ? 0 : 0x1000)] = 0x01;
			CHECK(a.decrypt_one(t[i].addr, x, k2, op) == x, "addr %06x op %d: idx %03x used too", t[i].addr, op, (t[i].idx + 1) & 0xfff);
		}
	}

	// the A and B chips differ (otherwise the lockstep could not tell them apart)
	int differ = 0;
	for (int k = 1; k < 256; k++) for (int v = 0; v < 256; v++) differ += a.decode(v, k, true) != b.decode(v, k, true);
	CHECK(differ > 1000, "A and B nearly identical (%d)", differ);

	printf("ref_selftest: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
