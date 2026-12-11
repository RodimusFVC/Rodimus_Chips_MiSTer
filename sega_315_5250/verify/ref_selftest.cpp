// ref_selftest.cpp -- checks the generated reference (ref_5250.h = MAME's own code) against values worked out by hand
// from segaic16_m.cpp, so a broken extraction or shim cannot pass silently. Also pins down how the x86 build of MAME
// behaves for the history shift past bit 31 (undefined in C++; x86 shifts use the count mod 32).
#include <cstdio>
#include "ref_5250.h"

static int fails = 0, checks = 0;
static void chk(const char *what, unsigned got, unsigned want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %04X want %04X\n", what, got, want); }
}

int main()
{
	machine_config mc;
	sega_315_5250_compare_timer_device t(mc, "cmp", nullptr, 0);
	auto w = [&](unsigned off, unsigned d, unsigned mask = 0xffff) { t.write(off, d, mask); t.machine().scheduler().flush(); };
	auto edge = [&]() { t.exck_w(0); t.exck_w(1); };
	t.device_start();
	t.device_reset();
	for (unsigned k = 0; k < 8; k++) chk("reset read", t.read(k), 0);
	chk("read 8", t.read(8), 0xffff);
	chk("read A", t.read(10), 0xffff);
	chk("irq after reset", t.m_68kint_callback.state, 0);

	w(0, 100); w(1, 0xff9c);                      // bounds 100 and -100
	w(6, 50);
	chk("inside flag", t.read(3), 0x0000);
	chk("inside value", t.read(7), 50);
	w(6, 0xff38);                                 // -200
	chk("below flag", t.read(3), 0x8000);
	chk("below clamp", t.read(7), 0xff9c);
	w(6, 300);
	chk("above flag", t.read(3), 0x4000);
	chk("above clamp", t.read(7), 100);
	chk("read 5 = bound 2", t.read(5), 0xff9c);
	chk("read 6 = value", t.read(6), 300);
	w(0, 0x8000); w(1, 0x7fff); w(6, 0x8000);    // full range, value = min: inside
	chk("edge inside", t.read(3), 0);
	w(0, 0xff9c); w(1, 100);                      // bounds swapped: same result as 100 / -100
	w(6, 0xff9b);
	chk("swapped below", t.read(3), 0x8000);
	chk("swapped clamp", t.read(7), 0xff9c);

	// history: offset 2 compares and shifts in, offset 6 does not
	w(4, 0);
	w(2, 0); w(2, 500); w(2, 7);                  // inside, above, inside
	chk("history 101", t.read(4), 0x0005);
	w(6, 3);
	chk("offset 6 keeps history", t.read(4), 0x0005);
	w(4, 0x1234);
	chk("offset 4 clears", t.read(4), 0);
	for (int i = 0; i < 16; i++) w(2, 0);
	chk("16 inside", t.read(4), 0xffff);
	w(4, 0);
	for (int i = 0; i < 16; i++) w(2, 999);      // results 0-15 outside
	for (int i = 0; i < 16; i++) w(2, 0);        // results 16-31 inside: lost (bits above 15)
	chk("results 16-31 lost", t.read(4), 0);
	w(2, 0);                                      // result 32: x86 shift count mod 32 -> bit 0
	chk("result 32 -> bit 0", t.read(4), 0x0001);

	// timer
	w(10, 1); w(8, 0xffe);
	for (int i = 0; i < 0xfff; i++) edge();       // 0 -> FFF
	chk("counter FFF", t.m_counter, 0xfff);
	chk("no irq yet", t.m_68kint_callback.state, 0);
	edge();
	chk("irq at FFF", t.m_68kint_callback.state, 1);
	chk("reload", t.m_counter, 0xffe);
	chk("read 9 = FFFF", t.read(9), 0xffff);
	chk("read 9 acks", t.m_68kint_callback.state, 0);
	edge(); edge();
	chk("irq again", t.m_68kint_callback.state, 1);
	w(13, 0);
	chk("write D acks", t.m_68kint_callback.state, 0);
	w(10, 0);                                     // disabled, counter = FFE: stays
	edge(); edge();
	chk("disabled holds", t.m_counter, 0xffe);
	w(10, 1); edge(); w(10, 0);                   // FFF
	edge();                                       // disabled at FFF: fires and reloads anyway
	chk("disabled at FFF fires", t.m_68kint_callback.state, 1);
	chk("disabled at FFF reloads", t.m_counter, 0xffe);
	w(8, 0x1abc);
	chk("reload low 12 bits only", t.m_regs[8] & 0xfff, 0xabc);
	t.exck_w(1);
	t.device_reset();
	chk("reset keeps exck level", t.m_exck, 1);
	t.exck_w(1);
	chk("no edge across reset", t.m_counter, 0);

	// sound mailbox
	w(11, 0x1234, 0xff00);                        // upper lane only: still D7-D0 (data & 0xff)
	chk("zint set", t.m_zint_callback.state, 1);
	chk("zread value", t.zread(), 0x34);
	chk("zread clears", t.m_zint_callback.state, 0);
	w(15, 0x00a5);
	chk("offset F = B", t.zread(), 0xa5);

	printf("ref_selftest 5250: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
