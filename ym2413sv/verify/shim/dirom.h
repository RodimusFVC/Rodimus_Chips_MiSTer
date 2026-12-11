// dirom.h -- stand-in for MAME's device_rom_interface (only the Y8950 / YMF278B devices in ymopl.h use it; the
// YM2413 does not). Inert: reads return 0, writes are dropped.
#ifndef SHIM_DIROM_H
#define SHIM_DIROM_H

template <int AddrWidth, int DataWidth = 0, int AddrShift = 0> class device_rom_interface
{
public:
	class rom_space
	{
	public:
		void write_byte(offs_t, u8) {}
	};
	device_rom_interface(const machine_config &, device_t &) {}
	virtual ~device_rom_interface() = default;
	u8 read_byte(offs_t) { return 0; }
	rom_space &space() { return m_space; }
	virtual void rom_bank_pre_change() {}
	rom_space m_space;
};

#endif
