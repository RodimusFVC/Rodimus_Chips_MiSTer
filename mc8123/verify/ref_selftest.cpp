// ref_selftest.cpp -- the reference (mc8123_ref.h, MAME's code) against values worked out by hand from mc8123.cpp
// before running it.  g++ -std=c++17 only, no Verilator.
#include <cstdio>
#include <cstring>
#include "mc8123_ref.h"

static int fails = 0, checks = 0;
static void chk(bool ok, const char *what, unsigned got, unsigned want)
{
	checks++;
	if (!ok) { fails++; printf("FAIL %-58s got %02x want %02x\n", what, got, want); }
}
#define EQ(expr, want, what) do { unsigned g_ = (unsigned)(expr); chk(g_ == (unsigned)(want), what, g_, (unsigned)(want)); } while (0)

int main()
{
	// --- decrypt_internal, worked by hand ---
	// key FE -> inverted 01: type 3 (1b), swap 1, param 7 for opcodes; data: type 2 (1a), param 6
	EQ(mc8123_device::decrypt_internal(0x00, 0xfe, true),  0xc7, "internal(00, key FE, opcode)  type1b p7 s1");
	EQ(mc8123_device::decrypt_internal(0x00, 0xfe, false), 0x03, "internal(00, key FE, data)    type1a p6 s1");
	// key 00 -> inverted FF: type 0, swap 0, param F for opcodes; data: type 1 (type0 again), param E
	EQ(mc8123_device::decrypt_internal(0x00, 0x00, true),  0xde, "internal(00, key 00, opcode)  type0 pF s0");
	EQ(mc8123_device::decrypt_internal(0x00, 0x00, false), 0xff, "internal(00, key 00, data)    type0 pE s0");
	EQ(mc8123_device::decrypt_internal(0x01, 0x00, false), 0xda, "internal(01, key 00, data)    swap0 moves D0 to D2");
	// the per-type functions directly
	EQ(mc8123_device::decrypt_type1b(0x00, 7, 1), 0xc7, "type1b(00, p7, s1)");
	EQ(mc8123_device::decrypt_type1a(0x00, 6, 1), 0x03, "type1a(00, p6, s1)");
	EQ(mc8123_device::decrypt_type0(0x00, 15, 0), 0xde, "type0(00, pF, s0): final bitswap keeps DE");
	EQ(mc8123_device::decrypt_type0(0x00, 14, 0), 0xff, "type0(00, pE, s0)");

	// key FF = pass-through, every byte, both spaces
	{
		bool ok = true;
		for (int v = 0; v < 256; v++)
			for (int op = 0; op < 2; op++)
				if (mc8123_device::decrypt_internal(v, 0xff, op) != v) ok = false;
		EQ(ok, 1, "key FF passes every byte unchanged (opcode and data)");
	}
	// no other key byte passes everything
	{
		int passing = 0;
		for (int k = 0; k < 255; k++) {
			bool all = true;
			for (int v = 0; v < 256 && all; v++)
				if (mc8123_device::decrypt_internal(v, k, true) != v) all = false;
			passing += all;
		}
		EQ(passing, 0, "no key byte other than FF is an identity (opcodes)");
	}

	// --- decrypt(): key index = bitswap<12>(addr,15,14,13,12,11,10,8,6,4,2,1,0) | (opcode ? 0 : 0x1000) ---
	{
		static u8 key[0x2000];
		memset(key, 0xff, sizeof key);
		key[0x0801] = 0x00;                       // opcode half, A15 + A0
		mc8123_device dev(key);
		EQ(dev.decrypt(0x8001, 0x00, true),  0xde, "decrypt(8001, opcode) reads key[0801]");
		EQ(dev.decrypt(0x8201, 0x00, true),  0xde, "decrypt(8201, opcode): A9 is not in the index");
		EQ(dev.decrypt(0x80a9, 0x00, true),  0xde, "decrypt(80A9, opcode): A7 A5 A3 are not in the index");
		EQ(dev.decrypt(0x8001, 0x00, false), 0x00, "decrypt(8001, data) reads key[1801] = FF: pass");
		EQ(dev.decrypt(0x8003, 0x00, true),  0x00, "decrypt(8003, opcode) reads key[0803] = FF: pass");
		EQ(dev.decrypt(0x0001, 0x00, true),  0x00, "decrypt(0001, opcode) reads key[0001] = FF: pass");
		key[0x1000 | 0x020] = 0x00;               // data half, A8 -> index bit 5
		EQ(dev.decrypt(0x0100, 0x00, false), 0xff, "decrypt(0100, data) reads key[1020]");
		EQ(dev.decrypt(0x0100, 0x00, true),  0x00, "decrypt(0100, opcode) reads key[0020] = FF");
		key[0x400] = 0x00;                        // A14 -> index bit 10
		EQ(dev.decrypt(0x4000, 0x00, true),  0xde, "decrypt(4000, opcode) reads key[0400]");
	}

	// --- decode(): rom offsets >= C000 are decrypted as CPU address (offset & 3FFF) | 8000 ---
	{
		static u8 key[0x2000], rom[0x14000], ops[0x14000];
		memset(key, 0x00, sizeof key);
		key[0x800] = 0xfe;                        // opcode key of CPU address 8000
		memset(rom, 0x00, sizeof rom);
		mc8123_device dev(key);
		dev.decode(rom, ops, sizeof rom);
		EQ(ops[0x00000], 0xde, "decode: ops[00000] (CPU 0000, key 00)");
		EQ(rom[0x00000], 0xff, "decode: data[00000] (CPU 0000, key 00)");
		EQ(ops[0x08000], 0xc7, "decode: ops[08000] = CPU 8000 (key FE)");
		EQ(ops[0x0c000], 0xc7, "decode: ops[0C000] -> CPU 8000");
		EQ(ops[0x10000], 0xc7, "decode: ops[10000] (bank 0) -> CPU 8000");
		EQ(ops[0x10001], 0xde, "decode: ops[10001] -> CPU 8001 (key 00)");
		EQ(ops[0x13fff], 0xde, "decode: ops[13FFF] -> CPU BFFF");
		EQ(rom[0x10000], 0xff, "decode: data[10000] -> CPU 8000, data key [1800] = 00");
	}

	// --- generate_key() from the comment: first byte for seed 088992 worked by hand, FF fill above the bound ---
	{
		static uint8_t key[0x2000];
		generate_key(key, 0x088992, 0x1800);
		EQ(key[0], 0x3f, "generate_key(088992): key[0] = (~(s*0x29 + (s*0x29<<16)) >> 16) & FF");
		bool ff_hi = true, no_ff_lo = true;
		for (int i = 0x1800; i < 0x2000; i++) if (key[i] != 0xff) ff_hi = false;
		for (int i = 0; i < 0x1800; i++) if (key[i] == 0xff) no_ff_lo = false;
		EQ(ff_hi, 1, "generate_key: bytes from the upper bound are FF");
		EQ(no_ff_lo, 1, "generate_key: no FF below the upper bound (skipped)");
		EQ(mc8123_seed_count >= 15, 1, "seed table parsed from the comment");
	}

	// --- property (information): is every (key byte, space) a permutation of the 256 byte values? ---
	{
		int nonbij = 0;
		for (int k = 0; k < 256; k++)
			for (int op = 0; op < 2; op++) {
				bool seen[256] = { false };
				for (int v = 0; v < 256; v++) seen[mc8123_device::decrypt_internal(v, k, op)] = true;
				for (int v = 0; v < 256; v++) if (!seen[v]) { nonbij++; break; }
			}
		printf("info: (key byte, space) pairs that are not a permutation: %d of 512\n", nonbij);
	}

	printf("ref_selftest: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
