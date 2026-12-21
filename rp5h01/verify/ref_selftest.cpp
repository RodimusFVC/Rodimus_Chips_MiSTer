// ref_selftest.cpp -- the generated reference (ref_rp5h01.h, MAME's own code) against values derived by hand from
// rp5h01.cpp, so a shim mistake cannot hide behind a lockstep pass.
#include <cstdio>
#include "ref_rp5h01.h"

static int fails = 0, checks = 0;
static void expect(const char *what, int got, int want)
{
	checks++;
	if (got != want) { printf("FAIL %s: got %d want %d\n", what, got, want); fails++; }
}

int main()
{
	machine_config mc;
	uint8_t prom[16] = { 0xA5, 0x00, 0xFF, 0x12, 0, 0, 0, 0, 0x80, 0, 0, 0, 0, 0, 0, 0x01 };
	rp5h01_device d(mc, "rp5h01", nullptr, 0);
	d.m_rom.p = prom;
	d.device_start();
	d.device_reset();
	expect("disabled data reads 1", d.data_r(), 1);
	expect("disabled counter reads 1", d.counter_r(), 1);
	d.enable_w(0);                                           // /CE low = enabled
	expect("counter 0: bit 7 of A5", d.data_r(), 1);
	d.clock_w(1); d.clock_w(0);                              // 1 -> 0: count
	expect("counter 1: bit 6 of A5", d.data_r(), 0);
	d.clock_w(1);                                            // rising: no count
	expect("rising edge does not count", d.m_counter, 1);
	for (int i = 1; i < 32; i++) { d.clock_w(0); d.clock_w(1); }
	expect("counter 32: COUNTER OUT = bit 5", d.counter_r(), 1);
	for (int i = 32; i < 64; i++) { d.clock_w(0); d.clock_w(1); }
	expect("counter 64, 6-bit mode: byte 0 bit 7", d.data_r(), 1);
	d.test_w(1);
	expect("counter 64, 7-bit mode: byte 8 bit 7 (0x80)", d.data_r(), 1);
	d.clock_w(0);
	expect("counter 65, 7-bit mode: byte 8 bit 6", d.data_r(), 0);
	d.reset_w(1);
	expect("RESET 0 -> 1 clears", d.m_counter, 0);
	d.reset_w(1);
	d.clock_w(1); d.clock_w(0);
	d.reset_w(1);
	expect("RESET held high does not clear again", d.m_counter, 1);
	d.cs_w(1);
	expect("CS high clears", d.m_counter, 0);
	d.enable_w(1);
	d.clock_w(1); d.clock_w(0);
	expect("disabled: CLOCK ignored", d.m_counter, 0);
	if (fails) { printf("ref_selftest: %d FAIL\n", fails); return 1; }
	printf("ref_selftest: PASS (%d checks)\n", checks);
	return 0;
}
