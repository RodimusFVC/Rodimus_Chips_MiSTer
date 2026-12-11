// ref_selftest.cpp -- checks the generated reference (ref_mb14241.h = MAME's own code) against values worked out by hand
// from mb14241.cpp, so a broken extraction or shim cannot pass silently.
#include <cstdio>
#include "ref_mb14241.h"

static int fails = 0, checks = 0;
static void chk(const char *what, unsigned got, unsigned want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %04X want %04X\n", what, got, want); }
}

int main()
{
	machine_config mc;
	mb14241_device m(mc, "mb14241", nullptr, 0);
	m.device_start();
	m.device_reset();
	chk("reset window", m.m_shift_data, 0);
	chk("reset count", m.m_shift_count, 0);
	chk("reset read", m.shift_result_r(), 0);

	m.shift_data_w(0xff);                    // window = FF << 7 = 7F80
	chk("data FF window", m.m_shift_data, 0x7f80);
	chk("count 0 read", m.shift_result_r(), 0x80);
	m.shift_count_w(0x00);                   // count = ~0 & 7 = 7
	chk("count write 00", m.m_shift_count, 7);
	chk("count 7 read", m.shift_result_r(), 0xff);
	m.shift_data_w(0x01);                    // window = (7F80 >> 8) | (01 << 7) = 7F | 80 = FF
	chk("second data window", m.m_shift_data, 0x00ff);
	chk("count 7 read 2", m.shift_result_r(), 0x01);
	m.shift_count_w(0xfd);                   // count = ~FD & 7 = 2
	chk("count write FD", m.m_shift_count, 2);
	chk("count 2 read", m.shift_result_r(), 0x3f);
	m.shift_count_w(0xf8);                   // upper bits ignored: ~F8 & 7 = 7
	chk("count write F8", m.m_shift_count, 7);
	m.shift_data_w(0xaa); m.shift_data_w(0x55);   // window = (AA << 7 >> 8) | (55 << 7) = 55 | 2A80 = 2AD5
	chk("two writes window", m.m_shift_data, 0x2ad5);
	chk("count 7 read 3", m.shift_result_r(), 0x55);
	m.shift_count_w(0x07);                   // count 0
	chk("count 0 read 2", m.shift_result_r(), 0xd5);
	m.device_reset();
	chk("reset again", m.m_shift_data | m.m_shift_count, 0);

	printf("ref_selftest mb14241: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
