// ref_board.h -- bench harness around the generated reference (ref_5195.h): a System 16B board as the mapper sees it.
// Holds the memories (program ROM, palette / tile / text / sprite / work RAM) and word arrays standing in for the board's
// handlers (custom I/O, 5704 tile bank, 5797 math and region-2 chips, the Korean YM2413 port), and logs every board
// access as (target, word address, read/write, data, mask). The same class serves as the RTL side's board memory, so
// both sides start from identical contents and the logs can be compared entry by entry.
#pragma once
#include "ref_5195.h"
#include <map>

struct board_ev {
	int tgt; offs_t a; int wr; u16 d; u16 mask;
	bool operator==(const board_ev &o) const { return tgt == o.tgt && a == o.a && wr == o.wr && d == o.d && mask == o.mask; }
};

// board memories (one per side)
struct board_mem {
	std::vector<u16> rom;                     // program ROM, words
	std::vector<u16> tgtmem[16];              // per target, words
	std::vector<board_ev> log;
	bool logging = true;
	static u32 tgt_words(int t, u32 wram_bytes)
	{
		switch (t) {
		case T_IO: return 0x2000; case T_PAL: return 0x800; case T_TILE: return 0x8000; case T_TEXT: return 0x800;
		case T_SPR: return 0x400; case T_WRAM: return wram_bytes / 2; case T_BANK: return 0x8000; case T_CMP2: return 0x8000;
		case T_MATH: return 0x2000; case T_YM2413: return 0x8000; default: return 1;
		}
	}
	void init(u32 rom_bytes, u32 wram_bytes, u64 seed)
	{
		u64 s = seed | 1;
		auto rnd = [&s]() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u16)(s >> 21); };
		rom.assign(rom_bytes / 2, 0);
		for (auto &w : rom) w = rnd();
		for (int t = 0; t < 16; t++) {
			tgtmem[t].assign(tgt_words(t, wram_bytes), 0);
			for (auto &w : tgtmem[t]) w = rnd();
		}
		log.clear();
	}
	u16 peek(int t, offs_t a) const
	{
		if (t == T_ROM) { assert(a < rom.size()); return rom[a]; }
		assert(t > T_NONE && t < T_MAPPER && a < tgtmem[t].size());
		return tgtmem[t][a];
	}
	u16 read(int t, offs_t a, u16 mask)
	{
		const u16 v = peek(t, a);
		if (logging) log.push_back(board_ev{ t, a, 0, v, mask });
		return v;
	}
	void write(int t, offs_t a, u16 d, u16 mask)
	{
		if (logging) log.push_back(board_ev{ t, a, 1, d, mask });
		if (t == T_NONE || t == T_ROM) return;
		assert(a < tgtmem[t].size());
		tgtmem[t][a] = (tgtmem[t][a] & ~mask) | (d & mask);
	}
};

// the reference side: MAME's mapper + MAME's 16B callback, on the board above
struct ref_board : segas16b_state {
	machine_config mc;
	m68000_device cpu;
	shim_region region{ nullptr, 0 };
	shim_share shares[5];
	address_space space, mcu_space;
	sega_315_5195_mapper_device mapper{ mc, "mapper", nullptr, 0 };
	board_mem mem;
	u32 wram_bytes = 0x4000;
	// MCU mode (die trace K20, not in MAME): the first MCU port write locks the registers to the MCU until reset;
	// CPU writes that reach the registers are then ignored. Modelled here on top of MAME's mapper (rtl header);
	// mcu_lock = 1 turns it on (the RTL bench), 0 = MAME as is (ref_selftest checks MAME's own behaviour).
	bool mcu_lock = false, mcu_mode = false;

	shim_share *memshare(const char *n) override
	{
		static const char *const N[5] = { "paletteram", "tileram", "textram", "sprites", "workram" };
		for (int i = 0; i < 5; i++) if (!strcmp(n, N[i])) return &shares[i];
		assert(false);
		return nullptr;
	}
	shim_region *memregion(const char *) override { assert(false); return nullptr; }

	// romboard: MAME's segas16b_rom_board value (1..6)
	void setup(int romboard, u32 rom_bytes, u32 wram, u64 seed)
	{
		wram_bytes = wram;
		mcu_mode = false;
		mem.init(rom_bytes, wram, seed);
		region.b = (u8 *)mem.rom.data();
		region.n = rom_bytes;
		const int st[5] = { T_PAL, T_TILE, T_TEXT, T_SPR, T_WRAM };
		for (int i = 0; i < 5; i++) shares[i].p = mem.tgtmem[st[i]].data();
		mapper.m_cpu.p = &cpu;
		mapper.m_cpuregion.p = &region;
		mapper.m_owner = this;
		mapper.m_mapper.f = [this](sega_315_5195_mapper_device &m, u8 i) { memory_mapper(m, i); };
		space.mapper = &mapper;
		space.rombase = region.b;
		space.width = 16;
		mcu_space.width = 8;
		space.share_tgt = [this](void *p) { for (int i = 0; i < 5; i++) if (shares[i].p == p) return st_of(i); assert(false); return 0; };
		space.handler_tgt = [](const std::string &n) {
			static const std::map<std::string, int> H = {
				{ "segas16b_state::standard_io_r", T_IO }, { "segas16b_state::standard_io_w", T_IO },
				{ "segas16b_state::paletteram_w", T_PAL }, { "segas16b_state::tileram_w", T_TILE },
				{ "segas16b_state::textram_w", T_TEXT }, { "segas16b_state::rom_5704_bank_w", T_BANK },
				{ "segas16b_state::unknown_rgn2_r", T_CMP2 }, { "segas16b_state::unknown_rgn2_w", T_CMP2 },
				{ "segas16b_state::rom_5797_bank_math_r", T_MATH }, { "segas16b_state::rom_5797_bank_math_w", T_MATH },
				{ "segas16b_state::atomicp_sound_w", T_YM2413 } };
			auto it = H.find(n);
			assert(it != H.end());
			return it->second;
		};
		space.board_rd = [this](int t, offs_t a, u16 m) {
			if (mapper.m_open_bus_recurse) return mem.peek(t, a);   // MAME's open-bus fetch: not a board access here
			return mem.read(t, a, m);
		};
		space.board_wr = [this](int t, offs_t a, u16 d, u16 m) { mem.write(t, a, d, m); };
		m_workram.n = wram;
		switch (romboard) {
		case ROM_BOARD_171_5358_SMALL: init_generic_5358_small(); break;
		case ROM_BOARD_171_5358:       init_generic_5358(); break;
		case ROM_BOARD_171_5521:       init_generic_5521(); break;
		case ROM_BOARD_171_5704:       init_generic_5704(); break;
		case ROM_BOARD_171_5797:       init_generic_5797(); break;
		default:                       init_generic(ROM_BOARD_KOREAN); break;
		}
		shim_device_start(mapper, &space);
		mapper.device_start();
		mapper.device_reset();
	}
	static int st_of(int i) { const int st[5] = { T_PAL, T_TILE, T_TEXT, T_SPR, T_WRAM }; return st[i]; }

	void flush() { mapper.machine().scheduler().flush(); }
	u16 cpu_read(offs_t a, u16 mask) { const u16 v = space.read_word(a, mask); flush(); return v; }
	void cpu_write(offs_t a, u16 d, u16 mask)
	{
		const shim_install *i = space.find(space.wr, a & 0xffffff);
		if (!(mcu_mode && (!i || i->tgt == T_MAPPER))) space.write_word(a, d, mask);
		flush();
	}
	u8 mcu_read(offs_t off) { const u8 v = mapper.read(mcu_space, off); flush(); return v; }
	void mcu_write(offs_t off, u8 d) { mcu_mode = mcu_lock; mapper.write(off, d); flush(); }
	u8 snd_read() { const u8 v = mapper.pread(); flush(); return v; }
	void snd_write(u8 d) { mapper.pwrite(d); flush(); }
	void reset() { mcu_mode = false; mapper.device_reset(); flush(); }

	// side-effect-free view of what a read at a would resolve to (bench use: the open-bus word for the RTL side)
	int resolve_rd(offs_t a) const { const shim_install *i = space.find(space.rd, a & 0xffffff); return i ? i->tgt : -1; }
	u16 peek_word(offs_t a) const
	{
		a &= 0xffffff;
		const shim_install *i = space.find(space.rd, a);
		assert(i && i->tgt != T_MAPPER);
		return mem.peek(i->tgt, address_space::local(*i, a));
	}
};
