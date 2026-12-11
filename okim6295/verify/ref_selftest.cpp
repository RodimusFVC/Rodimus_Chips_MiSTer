// ref_selftest.cpp — checks oki_ref.h against values derived by hand from MAME okim6295.cpp / okiadpcm.cpp (no
// Verilator needed):  g++ -std=c++17 -O2 -Wall -Wextra -o ref_selftest ref_selftest.cpp && ./ref_selftest
#include "oki_ref.h"
#include <cstdio>
#include <cstring>
#include <vector>

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the OKI / Dialogic step table, written out (floor(16 x 1.1^n))
static const int STEP[49] = { 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
	118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
	1060, 1166, 1282, 1411, 1552 };

static std::vector<u8> rom(0x40000, 0);

static void phrase(int n, offs_t start, offs_t stop)
{
	offs_t b = n * 8;
	rom[b + 0] = start >> 16; rom[b + 1] = start >> 8; rom[b + 2] = start;
	rom[b + 3] = stop >> 16;  rom[b + 4] = stop >> 8;  rom[b + 5] = stop;
}

// run until n ticks have happened (cen every clock, pin7 = 1)
static void ticks(okim6295_ref &r, int n)
{
	int t = 0;
	while (t < n) t += r.clock(false, true, true, false, false, 0);
}

int main()
{
	oki_adpcm_state::compute_tables();
	// diff table: step s, nibble n = sign(n.3) x (STEP x n.2 + STEP/2 x n.1 + STEP/4 x n.0 + STEP/8)
	for (int s = 0; s < 49; s++)
		for (int n = 0; n < 16; n++) {
			int v = STEP[s], d = (n & 4 ? v : 0) + (n & 2 ? v / 2 : 0) + (n & 1 ? v / 4 : 0) + v / 8;
			if (n & 8) d = -d;
			CHECK(oki_adpcm_state::s_diff_lookup[s * 16 + n] == d, "diff[%d][%d] = %d, want %d", s, n,
			      oki_adpcm_state::s_diff_lookup[s * 16 + n], d);
		}

	// decode by hand: 7 from step 0 = 16 + 8 + 4 + 2 = 30, step 8; 7 again (34) = 34 + 17 + 8 + 4 = 63 -> 93, step 16
	{
		oki_adpcm_state a; a.reset();
		CHECK(a.clock(7) == 30 && a.m_step == 8, "decode 7 from 0: %d step %d", a.m_signal, a.m_step);
		CHECK(a.clock(7) == 93 && a.m_step == 16, "decode 7 again: %d step %d", a.m_signal, a.m_step);
		CHECK(a.clock(0) == 93 + 73 / 8 && a.m_step == 15, "decode 0: %d step %d", a.m_signal, a.m_step);
		CHECK(a.clock(8) == 93 + 9 - 66 / 8 && a.m_step == 14, "decode 8: %d step %d", a.m_signal, a.m_step);
		// clamps: 30 x nibble 7 reaches +2047 and step 48; then 30 x nibble 15 reaches -2048
		for (int i = 0; i < 30; i++) a.clock(7);
		CHECK(a.m_signal == 2047 && a.m_step == 48, "clamp high: %d step %d", a.m_signal, a.m_step);
		for (int i = 0; i < 30; i++) a.clock(15);
		CHECK(a.m_signal == -2048 && a.m_step == 48, "clamp low: %d step %d", a.m_signal, a.m_step);
		for (int i = 0; i < 60; i++) a.clock(3);
		CHECK(a.m_step == 0, "step clamp at 0: %d", a.m_step);
	}

	// protocol + timing: phrase 5 = 0x100..0x101 (4 nibbles), ROM 0x100 = 0x7f, 0x101 = 0x08
	phrase(5, 0x100, 0x101);
	phrase(6, 0x200, 0x200);                                         // invalid: start == stop
	phrase(7, 0x3c0300, 0xc0310);                                    // bits above 17 masked: 0x00300..0x00310
	rom[0x100] = 0x7f; rom[0x101] = 0x08;
	{
		okim6295_ref r(rom.data());
		r.power_on();
		CHECK(r.read() == 0xf0, "idle status %02x", r.read());
		r.clock(false, false, true, false, true, 0x85);                     // phrase 5
		CHECK(r.m_command == 5 && r.read() == 0xf0, "first byte: command %d", r.m_command);
		r.clock(false, false, true, false, true, 0x21);                     // voice 1, volume index 1 (0x16)
		CHECK(r.m_command == -1 && r.read() == 0xf2 && r.m_voice[1].m_count == 4 && r.m_voice[1].m_volume == 0x16,
		      "start voice 1: status %02x count %u volume %d", r.read(), r.m_voice[1].m_count, r.m_voice[1].m_volume);
		// nibbles 7, f, 0, 8 at step 0..: 30, 30 - (34+17+8+4) = -33, -33 + 73/8 = -24, -24 - 66/8 = -32
		ticks(r, 4);
		CHECK(r.out.size() == 4, "4 samples: %zu", r.out.size());
		int want[4] = { 30 * 0x16, -33 * 0x16, -24 * 0x16, -32 * 0x16 };
		for (int i = 0; i < 4 && i < int(r.out.size()); i++)
			CHECK(r.out[i] == want[i], "sample %d = %d, want %d", i, r.out[i], want[i]);
		CHECK(r.read() == 0xf0, "voice 1 ends after count nibbles: %02x", r.read());
		ticks(r, 1);
		CHECK(r.out.back() == 0, "silence after the end: %d", r.out.back());
		// invalid phrase: nothing starts
		r.clock(false, false, true, false, true, 0x86); r.clock(false, false, true, false, true, 0x10);
		CHECK(r.read() == 0xf0 && r.last_start == 0, "invalid phrase starts nothing: %02x", r.read());
		// masked addresses, multi-voice start, start on a playing voice ignored, volume index 9 = silent
		r.clock(false, false, true, false, true, 0x87); r.clock(false, false, true, false, true, 0x59);
		CHECK(r.read() == 0xf5 && r.m_voice[0].m_base_offset == 0x300 && r.m_voice[2].m_count == 2 * 0x11 &&
		      r.m_voice[0].m_volume == 0, "voices 0 + 2 start, masked, volume 9 silent: %02x", r.read());
		r.clock(false, false, true, false, true, 0x85); r.clock(false, false, true, false, true, 0x10);
		CHECK(r.m_voice[0].m_base_offset == 0x300, "start on a playing voice is ignored");
		ticks(r, 1);
		CHECK(r.out.back() == 0, "volume 9 voices add nothing: %d", r.out.back());
		// stop voice 2 (bit 5 of a byte with bit 7 clear)
		r.clock(false, false, true, false, true, 0x20);
		CHECK(r.read() == 0xf1, "stop voice 2: %02x", r.read());
		// a second byte with bit 7 set is still the second byte
		r.clock(false, false, true, false, true, 0x85); r.clock(false, false, true, false, true, 0xa0);
		CHECK(r.read() == 0xfb && r.m_command == -1, "second byte with bit 7 set starts voices 1 + 3: %02x", r.read());
	}

	// tick spacing: pin7 = 1 -> every 132 chip clocks, pin7 = 0 -> 165; pin7 drop mid-count ends at 165, raise past
	// 131 ends at once
	{
		okim6295_ref r(rom.data());
		r.power_on();
		long c = 0, last = -1; int n = 0; bool ok = true;
		for (; n < 3; c++) if (r.clock(false, true, true, false, false, 0)) { if (last >= 0 && c - last != 132) ok = false; last = c; n++; }
		CHECK(ok && last == 131 + 2 * 132, "pin7 = 1: tick every 132 (last at %ld)", last);
		ok = true; n = 0;
		for (; n < 3; c++) if (r.clock(false, true, false, false, false, 0)) { if (n && c - last != 165) ok = false; last = c; n++; }
		CHECK(ok, "pin7 = 0: tick every 165");
		for (int i = 0; i < 150; i++, c++) r.clock(false, true, false, false, false, 0);   // div = 149
		bool t = r.clock(false, true, true, false, false, 0);
		CHECK(t, "pin7 raised with the count past 131: tick at once");
	}

	// device_reset (vrst): voices stop, a pending first byte stays pending
	{
		okim6295_ref r(rom.data());
		r.power_on();
		r.clock(false, false, true, false, true, 0x85); r.clock(false, false, true, false, true, 0x10);
		r.clock(false, false, true, false, true, 0x85);                // first byte of the next command
		CHECK(r.read() == 0xf1 && r.m_command == 5, "before vrst: %02x command %d", r.read(), r.m_command);
		r.clock(false, false, true, true, false, 0);
		CHECK(r.read() == 0xf0 && r.m_command == 5, "vrst: voices off, command kept: %02x %d", r.read(), r.m_command);
		r.clock(false, false, true, false, true, 0x20);                // completes the kept command: voice 1
		CHECK(r.read() == 0xf2, "kept command starts voice 1: %02x", r.read());
		// vrst and a write in one clock: the reset first, so the write's start survives
		r.clock(false, false, true, false, true, 0x85);
		r.clock(false, false, true, true, true, 0x40);
		CHECK(r.read() == 0xf4, "vrst then write in one clock: %02x", r.read());
	}

	printf("%d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
