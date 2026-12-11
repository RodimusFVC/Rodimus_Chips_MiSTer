// dirom.h -- stand-in for MAME's device_rom_interface (the Y8950 device in ymopl.h uses it for its ADPCM-B memory;
// the YM3526 / YM3812 do not). read_byte() and space().write_byte() go to the bench hooks shim_rom_read /
// shim_rom_write (emu.h); with no hook set, reads return 0 and writes are dropped. AddrWidth 21 = 2 MB, the address is
// masked to it as MAME's address space does.
#ifndef SHIM_DIROM_H
#define SHIM_DIROM_H

template <int AddrWidth, int DataWidth = 0, int AddrShift = 0> class device_rom_interface
{
public:
	static constexpr offs_t MASK = (offs_t(1) << AddrWidth) - 1;
	class rom_space
	{
	public:
		void write_byte(offs_t a, u8 d) { if (shim_rom_write()) shim_rom_write()(a & MASK, d); }
		u8 read_byte(offs_t a) { return shim_rom_read() ? shim_rom_read()(a & MASK) : 0; }
	};
	device_rom_interface(const machine_config &, device_t &) {}
	virtual ~device_rom_interface() = default;
	u8 read_byte(offs_t a) { return shim_rom_read() ? shim_rom_read()(a & MASK) : 0; }
	rom_space &space(int = 0) { return m_space; }   // ym2203sv: YM2608 calls space(0) (never built here)
	virtual void rom_bank_pre_change() {}
	rom_space m_space;
};

#endif
