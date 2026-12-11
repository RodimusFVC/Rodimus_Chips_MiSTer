// ref_selftest.cpp -- checks the generated reference (ref_ta7630.h = MAME's own code) against values worked out by hand
// from ta7630.cpp, so a broken extraction or shim cannot pass silently. device_start: dB starts at 0 with a 1.5 dB step
// growing by 0.125 dB per entry; m_vol_ctrl[15 - i] = 10^(-dB_i / 20).
#include <cmath>
#include <cstdio>
#include "ref_ta7630.h"

static int fails = 0, checks = 0;
static void chk(const char *what, double got, double want, double tol)
{
	checks++;
	if (std::fabs(got - want) > tol) { fails++; printf("FAIL %s: got %.9f want %.9f\n", what, got, want); }
}

int main()
{
	machine_config mc;
	ta7630_device t(mc, "ta7630", nullptr, 0);
	t.device_start();
	chk("vol 15 = 0 dB", t.m_vol_ctrl[15], 1.0, 0);
	chk("vol 14 = -1.5 dB", t.m_vol_ctrl[14], std::pow(10.0, -1.5 / 20), 1e-12);
	chk("vol 13 = -3.125 dB", t.m_vol_ctrl[13], std::pow(10.0, -3.125 / 20), 1e-12);
	chk("vol 12 = -4.875 dB", t.m_vol_ctrl[12], std::pow(10.0, -4.875 / 20), 1e-12);
	chk("vol 0 = -35.625 dB", t.m_vol_ctrl[0], std::pow(10.0, -35.625 / 20), 1e-12);
	chk("vol 7 = -15.5 dB", t.m_vol_ctrl[7], std::pow(10.0, -15.5 / 20), 1e-12);   // i = 8: 8 x 1.5 + 0.125 x 28
	device_sound_interface d(11);
	t.set_device_volume(&d, 0x1f);                   // value & 0xf = 15 -> gain 1.0 on every output
	chk("device vol 1F all outputs", d.gain[0] + d.gain[10], 2.0, 0);
	t.set_device_volume(&d, 0x03);
	chk("device vol 3 output 0", d.gain[0], (float)t.m_vol_ctrl[3], 0);
	chk("device vol 3 output 10", d.gain[10], (float)t.m_vol_ctrl[3], 0);
	t.set_channel_volume(&d, 4, 0x2e);               // channel 4 only, value & 0xf = 14
	chk("channel 4 vol 14", d.gain[4], (float)t.m_vol_ctrl[14], 0);
	chk("channel 3 untouched", d.gain[3], (float)t.m_vol_ctrl[3], 0);
	chk("gain stored as float", d.gain[4], (double)(float)std::pow(10.0, -1.5 / 20), 0);
	printf("ref_selftest ta7630: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
