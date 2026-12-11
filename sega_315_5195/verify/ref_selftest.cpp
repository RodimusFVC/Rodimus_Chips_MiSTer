// ref_selftest.cpp -- checks the generated reference (ref_5195.h = MAME's mapper + 16B callback) and the harness
// (ref_board.h) against values worked out by hand from 315_5195.cpp / segas16b.cpp, so a broken extraction or shim
// cannot pass silently.
#include "ref_board.h"

static int fails = 0, checks = 0;
static void chk(const char *what, unsigned got, unsigned want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %X want %X\n", what, got, want); }
}

int main()
{
	{
		ref_board b;
		b.setup(segas16b_state::ROM_BOARD_171_5704, 0x80000, 0x4000, 1);
		auto &M = b.mem;
		// reset: every region 64 KB at 0, region 0 (ROM 0) wins below 0x10000, the registers everywhere else
		chk("reset rom read", b.cpu_read(0x001234, 0xffff), M.rom[0x1234 / 2]);
		chk("reset regs read r0", b.cpu_read(0x010000, 0xffff), 0xff00);
		chk("reset status", b.cpu_read(0x010004, 0xffff), 0xff0f);
		M.log.clear();
		b.cpu_write(0x000100, 0x5555, 0xffff);
		chk("rom write absorbed", M.log.size() == 1 && M.log[0].tgt == T_NONE, 1);
		// region 0 base 05: ROM 0 at 0x050000; region 1 (ROM 1 = maincpu + 0x40000) now wins at 0
		b.cpu_write(0xfe0023, 0x0005, 0x00ff);
		chk("r11", b.mapper.m_regs[0x11], 5);
		chk("rom0 moved", b.cpu_read(0x050010, 0xffff), M.rom[0x10 / 2]);
		chk("rom1 at 0", b.cpu_read(0x000010, 0xffff), M.rom[(0x40000 + 0x10) / 2]);
		// size 512 KB: base bits inside the size are ignored -> window 0x000000-0x07FFFF, ROM 0 (256 KB) mirrored
		b.cpu_write(0xfe0021, 0x0002, 0x00ff);
		chk("512K window", b.cpu_read(0x000010, 0xffff), M.rom[0x10 / 2]);
		chk("512K mirror", b.cpu_read(0x040010, 0xffff), M.rom[0x10 / 2]);
		chk("inside 512K window", b.cpu_read(0x050010, 0xffff), M.rom[0x10010 / 2]);
		// upper-byte-only write to the registers does nothing; upper-byte read returns FF00 without side effects
		b.cpu_write(0xfe0022, 0x0900, 0xff00);
		chk("UDS write ignored", b.mapper.m_regs[0x11], 5);
		// open bus: an unused register reads the low byte of the word at the CPU's PC
		b.cpu.m_pc = 0x000020;
		chk("open bus", b.cpu_read(0xfe000c, 0xffff), 0xff00 | (M.rom[0x20 / 2] & 0xff));
		chk("open bus on MCU port", b.mcu_read(0x06), 0xff);
		// register 2: 68000 reset when bits 1-0 = 11
		b.cpu_write(0xfe0005, 0x0003, 0x00ff);
		chk("cpu reset asserted", b.cpu.reset_line, ASSERT_LINE);
		chk("status while held", b.mcu_read(0x02), 0x00);
		b.mcu_write(0x02, 0x00);
		chk("cpu reset released", b.cpu.reset_line, CLEAR_LINE);
		chk("status running", b.mcu_read(0x02), 0x0f);
		// sound mailbox
		b.cpu_write(0xfe0007, 0x00a5, 0x00ff);
		chk("pbf set", b.mapper.m_pbf_callback.state, ASSERT_LINE);
		chk("pread", b.snd_read(), 0xa5);
		chk("pbf cleared", b.mapper.m_pbf_callback.state, CLEAR_LINE);
		b.snd_write(0x3c);
		chk("mcu_int set", b.mapper.m_mcu_int_callback.state, ASSERT_LINE);
		chk("from sound", b.cpu_read(0xfe0006, 0xffff), 0xff3c);
		chk("mcu_int cleared", b.mapper.m_mcu_int_callback.state, CLEAR_LINE);
		b.snd_write(0x11);
		chk("UDS read of reg 3", b.cpu_read(0xfe0006, 0xff00), 0xff00);
		chk("no side effect", b.mapper.m_mcu_int_callback.state, ASSERT_LINE);
		// interrupt: write 0B -> level ~3 & 7 = 4 held, the other lines cleared; 07 does nothing
		b.cpu_write(0xfe0009, 0x000b, 0x00ff);
		chk("level 4 held", b.cpu.held_level(), 4);
		b.mcu_write(0x04, 0x07);
		chk("07 no change", b.cpu.held_level(), 4);
		b.mcu_write(0x04, 0x00);
		chk("level 7", b.cpu.held_level(), 7);
		chk("one line", b.cpu.held_count(), 1);
		b.cpu.acknowledge(7);
		chk("acknowledged", b.cpu.held_level(), 0);
		// work RAM in region 3 at 0xFF0000 (16 KB mirrored in the 64 KB window), then a transfer write and read
		b.mcu_write(0x17, 0xff);
		b.cpu_write(0xff0000, 0x1234, 0xffff);
		chk("wram mirror", b.cpu_read(0xff4000, 0xffff), 0x1234);
		b.mcu_write(0x0a, 0x7f); b.mcu_write(0x0b, 0x82); b.mcu_write(0x0c, 0x01);     // (7F << 17 | 82 << 9 | 01 << 1) = FF0402
		b.mcu_write(0x00, 0xbe); b.mcu_write(0x01, 0xef);
		b.mcu_write(0x05, 0x01);
		chk("dma write", b.cpu_read(0xff0402, 0xffff), 0xbeef);
		b.mcu_write(0x07, 0xff); b.mcu_write(0x08, 0x80); b.mcu_write(0x09, 0x00);     // A24 set: dropped -> FF0000
		b.mcu_write(0x05, 0x02);
		chk("dma read hi", b.mcu_read(0x00), 0x12);
		chk("dma read lo", b.mcu_read(0x01), 0x34);
		// transfer read of an unused register: FF, open-bus byte
		b.mcu_write(0x07, 0x7f); b.mcu_write(0x08, 0x00); b.mcu_write(0x09, 0x06);     // FE000C
		b.mcu_write(0x05, 0x02);
		chk("dma read regs hi", b.mcu_read(0x00), 0xff);
		chk("dma read regs lo", b.mcu_read(0x01), M.rom[0x20 / 2] & 0xff);
		// region 2 on the 5704 board is write-only (tile bank): reads fall through
		b.mcu_write(0x15, 0x3f);
		M.log.clear();
		b.cpu_write(0x3f0003, 0x0005, 0x00ff);
		chk("5704 bank write", M.log.size() == 1 && M.log[0].tgt == T_BANK && M.log[0].a == 1, 1);
		chk("5704 region 2 read falls through", b.cpu_read(0x3f0000, 0xffff) >> 8, 0xff);
	}
	{
		// 171-5358 with a 192 KB ROM: region 2 (ROM at 0x40000) has no ROM behind it, region 1 (0x20000, 128 KB) is
		// clamped to the 64 KB that exist
		ref_board b;
		b.setup(segas16b_state::ROM_BOARD_171_5358, 0x30000, 0x4000, 2);
		auto &M = b.mem;
		b.mcu_write(0x12, 0x01); b.mcu_write(0x13, 0x20);    // region 1: 128 KB at 0x200000
		chk("rom1", b.cpu_read(0x200010, 0xffff), M.rom[(0x20000 + 0x10) / 2]);
		chk("rom1 clamp", b.cpu_read(0x210010, 0xffff) >> 8, 0xff);
		M.log.clear();
		b.cpu_write(0x210010, 0x1111, 0xffff);
		chk("clamped part still absorbs writes", M.log.size() == 1 && M.log[0].tgt == T_NONE, 1);
		b.mcu_write(0x15, 0x30);                              // region 2 at 0x300000: no ROM behind it
		chk("rom2 absent", b.cpu_read(0x300000, 0xffff) >> 8, 0xff);
		M.log.clear();
		b.cpu_write(0x300000, 0x2222, 0xffff);
		chk("rom2 absorbs writes", M.log.size() == 1 && M.log[0].tgt == T_NONE, 1);
		// region 5 = tile RAM + text RAM: 128 KB -> tile below 0x10000, text (4 KB mirrored) above; 64 KB -> all text
		b.mcu_write(0x1a, 0x01); b.mcu_write(0x1b, 0x40);
		M.log.clear();
		b.cpu_read(0x40fffe, 0xffff); b.cpu_read(0x411ffe, 0xffff);
		chk("tile", M.log[0].tgt == T_TILE && M.log[0].a == 0x7fff, 1);
		chk("text mirror", M.log[1].tgt == T_TEXT && M.log[1].a == 0x7ff, 1);
		b.mcu_write(0x1a, 0x00);
		M.log.clear();
		b.cpu_read(0x40fffe, 0xffff);
		chk("64K: text covers all", M.log[0].tgt == T_TEXT && M.log[0].a == 0x7ff, 1);
		// priority: region 3 (work RAM) placed over region 7 (I/O): region 3 wins
		b.mcu_write(0x1f, 0xc4); b.mcu_write(0x17, 0xc4);
		M.log.clear();
		b.cpu_read(0xc40000, 0xffff);
		chk("lower index wins", M.log[0].tgt == T_WRAM, 1);
		// reset clears the registers but leaves the 68000 input lines (a held IRQ survives)
		b.mcu_write(0x04, 0x0b);
		b.reset();
		chk("reset regs", b.mapper.m_regs[0x13] | b.mapper.m_regs[0x17], 0);
		chk("held irq survives reset", b.cpu.held_level(), 4);
	}
	printf("ref_selftest 5195: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
