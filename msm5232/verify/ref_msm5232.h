// ref_msm5232.h -- the reference: MAME's own msm5232.cpp / msm5232.h (verify/mame/, unmodified), compiled behind
// verify/shim/ (emu.h stand-in; msm_access.h is force-included first and opens private / protected for reading the
// state). Include this in exactly one translation unit. Build flags: -include shim/msm_access.h -Ishim -Imame.
#pragma once
#include "emu.h"
#include "msm5232.cpp"

// one output sample, exactly as MAME's sound system asks for it (stream brought up to date every sample)
inline void ref_sample(msm5232_device &d) { d.sound_stream_update(d.m_s); }

// MAME's device lifecycle for a new machine: constructor, set_capacitors (machine config), device_start, device_reset
inline msm5232_device *ref_create(u32 clock, const double cap[8])
{
	static machine_config mc;
	msm5232_device *d = new msm5232_device(mc, "msm", nullptr, clock);
	d->set_capacitors(cap[0], cap[1], cap[2], cap[3], cap[4], cap[5], cap[6], cap[7]);
	d->device_start();
	d->device_reset();
	return d;
}
