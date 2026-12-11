#include "wrap_oracle.h"
static machine_config s_wrap_mconfig;

wrap_oracle::wrap_oracle()
	: alpha_8201_device(s_wrap_mconfig, "alpha8201_oracle", nullptr, 384000)
{
}

void wrap_oracle::begin()
{
	// alpha_8201_device's ctor built required_device m_mcu; wire it to our CPU oracle.
	auto *rd = static_cast<required_device<hmcs40_cpu_device> *>(shim_last_reqdev());
	rd->m_dev = &m_mcuo;

	// MAME's order: every device_start() first, then every device_reset(). The CPU's
	// reset_io() writes D and R0-R3, and those writes MUST reach the wrapper -- so the
	// callbacks are captured and routed BEFORE the CPU is reset.
	device_add_mconfig(s_wrap_mconfig);   // captures the private handler pointers
	m_mcuo.begin(false);                  // install memory + device_start(), NO reset yet
	m_mcuo.ports().host = this;           // route R0-R3 / D into the wrapper
	device_start();                       // wrapper: zerofill + alloc 1KB shared RAM
	device_reset();                       // wrapper: m_bus = 0, MCU INT0 = CLEAR_LINE
	m_mcuo.reset_now();                   // CPU reset_io() -> D/R writes land in the wrapper
}
