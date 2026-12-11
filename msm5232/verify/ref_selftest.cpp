// ref_selftest.cpp -- checks the reference (MAME's own msm5232.cpp behind verify/shim/) against values worked out by
// hand from the source, so a broken shim cannot pass silently.
#include "ref_msm5232.h"

static int fails = 0, checks = 0;
static void chk(const char *what, long long got, long long want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %lld want %lld\n", what, got, want); }
}

int main()
{
	const double cap[8] = { 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6, 1e-6 };
	msm5232_device *d = ref_create(2000000, cap);
	chk("rate = clock / 16", d->m_rate, 125000);
	chk("UpdateStep = 65536 * rate / clock", d->m_UpdateStep, 4096);
	chk("noise step = 512 * clock / rate", d->m_noise_step, 8192);
	chk("11 outputs", d->m_outs, 11);
	// after device_reset: pitch 0 written (ROM 506, 7), key off without ARM -> release, noise rng 1
	chk("reset pitch", d->m_voi[3].pitch, 0);
	chk("reset TG period 506 * 2048", d->m_voi[3].TG_count_period, 506 * 2048);
	chk("reset TG_out16 bit 7", d->m_voi[3].TG_out16, 0x80);
	chk("reset TG_out2 bit 4", d->m_voi[3].TG_out2, 0x10);
	chk("reset sect release", d->m_voi[3].eg_sect, 2);
	chk("reset noise rng", d->m_noise_rng, 1);
	ref_sample(*d);
	chk("release at eg 0 -> idle", d->m_voi[3].eg_sect, -1);
	// first attack sample from eg 0 at rate index 0: Q = (int)(32768 / (870 / (2e6 / 2119040) * 1e-6)) = 35548519,
	// counter 0 - Q -> n = Q / 125000 + 1 = 285, counter = 125000 - (Q mod 125000) = 125000 - 48519
	d->write(0x00, 0x80 | 0x21);
	chk("key on -> attack", d->m_voi[0].eg_sect, 0);
	chk("pitch 0x21 TG period 301 * 2048", d->m_voi[0].TG_count_period, 301 * 2048);
	chk("pitch 0x21 TG_out8 bit 4", d->m_voi[0].TG_out8, 0x10);
	ref_sample(*d);
	chk("attack eg after 1 sample", d->m_voi[0].eg, 285);
	chk("attack counter after 1 sample", d->m_voi[0].counter, 125000 - 48519);
	chk("egvol = eg / 16", d->m_voi[0].egvol, 285 / 16);
	// ARM 0: decay once eg >= 26214
	int n = 0;
	while (d->m_voi[0].eg_sect == 0 && n < 10000) { ref_sample(*d); n++; }
	chk("attack -> decay at VT", d->m_voi[0].eg >= 26214 && d->m_voi[0].eg < 26214 + 400, 1);
	// key off with ARM 0 -> release
	d->write(0x00, 0x00);
	chk("key off -> release", d->m_voi[0].eg_sect, 2);
	// control with ARM: key off -> decay; ARM set while in decay -> attack
	d->write(0x0c, 0x10);
	chk("arm stored", d->m_voi[1].eg_arm, 0x10);
	d->write(0x01, 0x80 | 0x10); d->write(0x01, 0x00);
	chk("key off with ARM -> decay", d->m_voi[1].eg_sect, 1);
	d->write(0x0c, 0x1f);
	chk("ARM set in decay -> attack", d->m_voi[1].eg_sect, 0);
	chk("control1 EN masks", d->m_EN_out16[0] & d->m_EN_out2[0], 0xffffffffLL);
	// noise: one LFSR step every 8 samples (8192 / 65536); from 1: 1 ^ 0x24000 = 0x24001 >> 1 = 0x12000 (bit 16 set)
	msm5232_device *e = ref_create(2000000, cap);
	for (int i = 0; i < 7; i++) ref_sample(*e);
	chk("noise before step", e->m_noise_rng, 1);
	ref_sample(*e);
	chk("noise after 8 samples", e->m_noise_rng, 0x12000);
	chk("noise level change counted", e->m_noise_clocks, 1);
	chk("noise output 1.0", e->m_s.m_flt[10] == 1.0f, 1);
	// noise mode key: data >= 0xd8, pitch kept
	e->write(0x05, 0xdf);
	chk("noise mode", e->m_voi[5].mode, 1);
	chk("noise mode keeps pitch", e->m_voi[5].pitch, 0);
	// GATE = control2 bit 5 ? voice 7 key bit : 0
	e->write(0x0d, 0x20);
	e->write(0x07, 0x80 | 0x30);
	chk("gate on", e->m_gate, 1);
	chk("gate callback", e->m_gate_handler_cb.m_state, 1);
	e->write(0x0d, 0x00);
	chk("gate off with control2", e->m_gate, 0);
	// 440 Hz claim of the source: at 2119040 Hz, pitch 0x21, the 8' output has period 2119040 / 440 / 16 samples
	msm5232_device *f = ref_create(2119040, cap);
	f->write(0x0c, 0x02);                 // group 1 8' on
	f->write(0x08, 0x00);
	f->write(0x00, 0x80 | 0x21);
	for (int i = 0; i < 3000; i++) ref_sample(*f);   // let the envelope rise (and decay a little)
	int last = 0, first_edge = -1, edges = 0, s;
	for (s = 0; s < 301 * 8 + 1; s++) {
		ref_sample(*f);
		const int o = f->m_s.m_int[2] > 0;
		if (s > 0 && o && !last) { if (first_edge < 0) first_edge = s; edges++; }
		last = o;
	}
	chk("8' output: 8 rising edges in 8 x 301 samples (440 Hz)", edges, 8);
	printf("ref_selftest msm5232: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
