// ref_selftest.cpp -- checks the generated reference (ref_5248.h = MAME's own code) against values worked out by hand
// from segaic16_m.cpp, so a broken extraction or shim cannot pass silently.
#include <cstdio>
#include "ref_5248.h"

static int fails = 0, checks = 0;
static void chk(const char *what, unsigned got, unsigned want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %04X want %04X\n", what, got, want); }
}

int main()
{
	machine_config mc;
	sega_315_5248_multiplier_device m(mc, "mul", nullptr, 0);
	m.device_start();
	m.device_reset();
	chk("reset X", m.read(0), 0);
	chk("reset Y", m.read(1), 0);
	chk("reset hi", m.read(2), 0);
	chk("reset lo", m.read(3), 0);

	m.write(0, 0x8000); m.write(1, 0x8000);                // -32768 * -32768 = 0x40000000
	chk("min*min hi", m.read(2), 0x4000);
	chk("min*min lo", m.read(3), 0x0000);
	m.write(0, 0xffff); m.write(1, 0x0001);                // -1 * 1 = -1
	chk("-1*1 hi", m.read(2), 0xffff);
	chk("-1*1 lo", m.read(3), 0xffff);
	m.write(0, 0x7fff); m.write(1, 0x8000);                // 32767 * -32768 = -1073709056 = 0xC0008000
	chk("max*min hi", m.read(2), 0xc000);
	chk("max*min lo", m.read(3), 0x8000);
	m.write(0, 0x7fff); m.write(1, 0x7fff);                // 0x3FFF0001
	chk("max*max hi", m.read(2), 0x3fff);
	chk("max*max lo", m.read(3), 0x0001);

	m.write(2, 0x1234);                                    // offset 2 writes X (only A1 decodes the register)
	chk("write 2 -> X", m.read(0), 0x1234);
	m.write(3, 0x5678);                                    // offset 3 writes Y
	chk("write 3 -> Y", m.read(1), 0x5678);
	m.write(0, 0xabcd, 0xff00);                            // upper byte only
	chk("byte lane hi", m.read(0), 0xab34);
	m.write(0, 0xabcd, 0x00ff);                            // lower byte only
	chk("byte lane lo", m.read(0), 0xabcd);
	chk("read 4 = read 0", m.read(4), 0xabcd);             // offset & 3
	m.device_reset();
	chk("reset again", m.read(0) | m.read(1), 0);

	printf("ref_selftest 5248: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
