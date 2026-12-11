// ALPHA-8201 wrapper oracle: MAME's UNMODIFIED alpha8201.cpp driving the
// UNMODIFIED cpu/hmcs40 core. The MCU's R0-R3 / D callbacks are routed back into
// the wrapper's own private handlers via pointers captured in device_add_mconfig.
#ifndef WRAP_ORACLE_H
#define WRAP_ORACLE_H
#include "emu.h"
#include "alpha8201.h"
#include "oracle.h"

class wrap_oracle : public alpha_8201_device, public shim_host
{
public:
	wrap_oracle();
	void begin();
	void step() { m_mcuo.step(); }              // exactly one MCU instruction
	hmcs40_oracle &mcu() { return m_mcuo; }

	long n_rd = 0, n_wr = 0, n_wd = 0;
	u8   host_rd_r(int i) override { n_rd++; return (this->*shim_cb<alpha_8201_device>::rd)(i); }
	void host_wr_r(int i, u8 d) override { n_wr++; (this->*shim_cb<alpha_8201_device>::wr)(i, d); }
	void host_wr_d(u16 d) override { n_wd++; (this->*shim_cb<alpha_8201_device>::wd)(d); }

private:
	hmcs40_oracle m_mcuo;
};
#endif
