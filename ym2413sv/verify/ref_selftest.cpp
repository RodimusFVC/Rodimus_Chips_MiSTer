// ref_selftest.cpp -- checks the reference (MAME's ym2413_device built from verify/mame/ behind verify/shim/)
// against values worked out by hand from MAME's / ymfm's source, so the bench is known to drive and read it
// correctly before anything is compared with the RTL.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include "ref_api.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...) do { if (cond) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void wr(ym_ref *r, int reg, int val) { ym_ref_write(r, 0, reg); ym_ref_write(r, 1, val); }
static void smp(ym_ref *r, int32_t out[2]) { int32_t mx[2]; float f[2]; ym_ref_sample(r, out, mx, f); }

int main()
{
	const uint8_t *def = ym_ref_ymfm_default_instruments();
	ym_ref_state s;
	int32_t out[2], mx[2];
	float f[2];

	// 1. stream: clock / (prescale 4 * 18 operators), integer division; 2 outputs
	{
		ym_ref *r = ym_ref_create(5000000, def);
		CHECK(ym_ref_stream_rate(r) == 69444, "rate 5 MHz = %u", ym_ref_stream_rate(r));
		CHECK(ym_ref_outputs(r) == 2, "outputs %u", ym_ref_outputs(r));
		ym_ref_destroy(r);
		r = ym_ref_create(3579545, def);
		CHECK(ym_ref_stream_rate(r) == 49715, "rate 3.58 MHz = %u", ym_ref_stream_rate(r));
		ym_ref_destroy(r);
	}

	// 2. power-on state (constructor + device_reset)
	ym_ref *r = ym_ref_create(5000000, def);
	ym_ref_get_state(r, &s);
	{
		bool regs0 = true;
		for (int i = 0; i < 0x40; i++) regs0 &= (s.regs[i] == 0);
		CHECK(regs0, "regs not zero after reset");
		CHECK(memcmp(s.instdata, def, 0x90) == 0, "instrument data not the region");
		bool ops = true;
		for (int op = 0; op < 18; op++) ops &= (s.att[op] == 0x3ff && s.egst[op] == 4 && s.phase[op] == 0 && s.key[op] == 0 && s.live[op] == 0);
		CHECK(ops, "operator power-on state");
		CHECK(s.env_counter == 0 && s.noise == 1 && s.am_counter == 0 && s.pm_counter == 0 && s.lfo_am == 0, "counters");
		CHECK(s.active == 0x1ff && s.modified == 0x1ff && s.prepare_count == 0 && s.clock_prescale == 4, "engine: active %x modified %x", s.active, s.modified);
		CHECK(s.address == 0, "address");
	}

	// 3. first sample, nothing written: prepare (reset's mode write marked everything modified), all quiet
	ym_ref_sample(r, out, mx, f);
	ym_ref_get_state(r, &s);
	CHECK(out[0] == 0 && out[1] == 0 && mx[0] == 32768 && mx[1] == 32768, "silent sample %d %d / %d %d", out[0], out[1], mx[0], mx[1]);
	CHECK(s.env_counter == 4 && s.modified == 0 && s.prepare_count == 0 && s.active == 0, "after sample 1: env %u mod %x pc %u act %x", s.env_counter, s.modified, s.prepare_count, s.active);
	CHECK(s.am_counter == 1 && s.pm_counter == 1 && s.lfo_am == 0, "lfo after 1");
	// noise: lfsr <<= 1; bit0 = bit23 ^ bit9 ^ bit8 ^ bit1 of the shifted value: 1 -> 2 | 1 = 3
	CHECK(s.noise == 3, "noise after 1 = %x", s.noise);

	// 4. address writes do not mark the engine modified; data writes do (any address, also >= 0x40)
	ym_ref_write(r, 0, 0x45);
	ym_ref_get_state(r, &s);
	CHECK(s.address == 0x45 && s.modified == 0, "address write");
	ym_ref_write(r, 1, 0x99);
	ym_ref_get_state(r, &s);
	CHECK(s.modified == 0x1ff, "data write to 0x45 marks modified");
	wr(r, 0x3f, 0x5a);
	ym_ref_get_state(r, &s);
	CHECK(s.regs[0x3f] == 0x5a && s.modified == 0x1ff, "0x3f goes through the mode-write path and is stored");
	smp(r, out);

	// 5. key on: custom instrument, AR 15 (rate 60 + KSR(9 >> 2) = 62: instant attack), TL 63 on the modulator,
	//    MULT 1 (x1), EG type 1, SL 0, block 4, fnum 0x100
	const int cust[8] = { 0x21, 0x21, 0x3f, 0x00, 0xf0, 0xf0, 0x00, 0x00 };
	for (int i = 0; i < 8; i++) wr(r, i, cust[i]);
	wr(r, 0x30, 0x00);           // instrument 0, volume 0
	wr(r, 0x10, 0x00);           // fnum low
	wr(r, 0x20, 0x19);           // key on, block 4, fnum bit 8
	smp(r, out);
	ym_ref_get_state(r, &s);
	// phase step = ((0x100 << 3) << 4 >> 2) * 2 >> 1 = 0x2000
	CHECK(s.phase[0] == 0x2000 && s.phase[1] == 0x2000, "phase after key-on sample: %x %x", s.phase[0], s.phase[1]);
	CHECK(s.egst[1] == 3 && s.att[1] == 0 && s.key[1] == 1, "carrier: attack 62 -> att 0 -> decay -> sustain (SL 0): st %d att %x", s.egst[1], s.att[1]);
	CHECK(s.c_eg_rate[1][1] == 62, "attack rate %d", s.c_eg_rate[1][1]);
	// carrier: index 8, sin 0x443, env 0 -> power[0x43] = (0x2a8 | 0x400) << 2 = 6816, >> 4 = 426, >> 5 = 13;
	// 13 * 128 / 9 = 184
	CHECK(out[0] == 184 && out[1] == 0, "key-on sample out %d %d", out[0], out[1]);
	// modulator: sin 0x443 + (504 << 2) = 0xc23 -> power[0x23] = 7432 >> 12 = 1 -> feedback_in
	CHECK(s.fbin[0] == 1, "modulator value %d", s.fbin[0]);
	smp(r, out);
	ym_ref_get_state(r, &s);
	// next: carrier index 16 + (fb1 = 1) >> 1 = 16, sin 0x34e -> power[0x4e] = 6616 >> 3 = 827 >> 5 = 25 -> 355
	CHECK(out[0] == 355, "second sample out %d", out[0]);
	CHECK(s.fb0[0] == 0 && s.fb1[0] == 1 && s.fbin[0] == 3, "feedback pipe %d %d %d", s.fb0[0], s.fb1[0], s.fbin[0]);

	// 6. key off -> release (EG type 1, sustain off: RR from the instrument = 0 -> rate 0: holds)
	wr(r, 0x20, 0x09);
	smp(r, out);
	ym_ref_get_state(r, &s);
	CHECK(s.egst[0] == 4 && s.egst[1] == 4 && s.key[1] == 0, "release");
	CHECK(s.c_eg_rate[1][4] == 0, "release rate %d", s.c_eg_rate[1][4]);
	// sustain bit on: release rate becomes RS = 20
	wr(r, 0x20, 0x29);
	smp(r, out);
	ym_ref_get_state(r, &s);
	CHECK(s.c_eg_rate[1][4] == 20, "RS rate %d", s.c_eg_rate[1][4]);

	// 7. DEPRESS: key on while att < 0x200 -> state 0, att + 1 per sample (rate 48) up to 0x200, then attack
	ym_ref_get_state(r, &s);
	int att0 = s.att[1];
	CHECK(att0 < 0x200, "att before depress %x", att0);
	wr(r, 0x20, 0x19);
	smp(r, out);
	ym_ref_get_state(r, &s);
	CHECK(s.egst[1] == 0 && s.att[1] == att0 + 1, "depress: st %d att %x (was %x)", s.egst[1], s.att[1], att0);
	CHECK(s.c_eg_rate[1][0] == 48, "DP rate %d", s.c_eg_rate[1][0]);
	int n = 1;
	while (s.egst[1] == 0 && n < 2000) { smp(r, out); ym_ref_get_state(r, &s); n++; }
	// the switch happens inside clock_envelope after the increment: start_attack (rate 62 -> att 0); the attack ->
	// decay -> sustain moves come at the start of the next clock_envelope
	CHECK(n == 0x200 - att0 && s.egst[1] == 1 && s.att[1] == 0, "depress took %d samples (expect %d), st %d att %x", n, 0x200 - att0, s.egst[1], s.att[1]);
	smp(r, out);
	ym_ref_get_state(r, &s);
	CHECK(s.egst[1] == 3 && s.att[1] == 0, "attack -> decay -> sustain one sample later: st %d", s.egst[1]);
	CHECK((s.phase[1] & 0xfffff) == 0x4000, "phase restarted at the depress->attack switch (+2 steps since): %x", s.phase[1]);

	// 8. rhythm key mapping: 0x0E bit5 = rhythm, bit4 BD (ops 12, 13), bit3 SD (15), bit2 TOM (16), bit1 TC (17), bit0 HH (14)
	{
		const int bits[5] = { 0x10, 0x08, 0x04, 0x02, 0x01 };
		const uint32_t ops[5] = { (1u << 12) | (1u << 13), 1u << 15, 1u << 16, 1u << 17, 1u << 14 };
		for (int k = 0; k < 5; k++)
		{
			wr(r, 0x0e, 0x20 | bits[k]);
			ym_ref_get_state(r, &s);
			uint32_t got = 0;
			for (int op = 0; op < 18; op++) if (s.live[op] & 2) got |= 1u << op;
			CHECK(got == ops[k], "rhythm bit %x -> ops %x (expect %x)", bits[k], got, ops[k]);
		}
		wr(r, 0x0e, 0x1f);
		ym_ref_get_state(r, &s);
		uint32_t got = 0;
		for (int op = 0; op < 18; op++) if (s.live[op] & 2) got |= 1u << op;
		CHECK(got == 0, "rhythm disabled clears rhythm key-ons (%x)", got);
		wr(r, 0x0e, 0x00);
	}

	// 9. device_reset keeps the address latch, envelope counter, LFOs, noise, prepare counter, active mask
	{
		ym_ref_write(r, 0, 0x33);
		ym_ref_get_state(r, &s);
		ym_ref_state a = s;
		ym_ref_reset(r);
		ym_ref_get_state(r, &s);
		bool regs0 = true;
		for (int i = 0; i < 0x40; i++) regs0 &= (s.regs[i] == 0);
		CHECK(regs0 && s.address == 0x33 && s.env_counter == a.env_counter && s.noise == a.noise && s.am_counter == a.am_counter &&
		      s.pm_counter == a.pm_counter && s.lfo_am == a.lfo_am && s.prepare_count == a.prepare_count && s.active == a.active,
		      "device_reset scope");
		CHECK(s.modified == 0x1ff && s.att[1] == 0x3ff && s.egst[1] == 4 && s.phase[1] == 0 && s.fb1[0] == 0 && s.fbin[0] == 0, "device_reset resets ops / channels");
	}

	// 10. prepare every 4097 samples without writes
	{
		smp(r, out);   // prepares (reset marked modified)
		ym_ref_get_state(r, &s);
		CHECK(s.prepare_count == 0, "pc %u", s.prepare_count);
		for (int k = 0; k < 4096; k++) smp(r, out);
		ym_ref_get_state(r, &s);
		CHECK(s.prepare_count == 4096, "pc after 4096 = %u", s.prepare_count);
		smp(r, out);
		ym_ref_get_state(r, &s);
		CHECK(s.prepare_count == 0, "pc after 4097 = %u", s.prepare_count);
	}

	// 11. LFOs against the formulas written out independently
	{
		ym_ref_destroy(r);
		r = ym_ref_create(5000000, def);
		uint32_t amc = 0, pmc = 0, lfsr = 1;
		bool ok = true;
		int lfo_max = 0;
		for (int k = 0; k < 3 * 13440 + 77; k++)
		{
			smp(r, out);
			ym_ref_get_state(r, &s);
			uint32_t a = amc;
			amc = (a >= 13439) ? 0 : a + 1;
			int am = int((a < 6720) ? a : (13503 - a)) >> 7;
			pmc = (pmc + 1) & 0xffff;
			lfsr = (lfsr << 1) | (((lfsr >> 22) ^ (lfsr >> 8) ^ (lfsr >> 7) ^ lfsr) & 1);
			ok &= (s.am_counter == amc && s.lfo_am == am && s.pm_counter == pmc && (s.noise & 0xffffff) == (lfsr & 0xffffff));
			if (am > lfo_max) lfo_max = am;
		}
		CHECK(ok, "LFO / noise sequence");
		CHECK(lfo_max == 52, "AM LFO peak %d", lfo_max);
	}

	// 12. stale active mask: a channel that has gone quiet keeps its output path until the next prepare, and its
	//     feedback_in freezes once it is masked
	{
		// fast release: EG type 1, RR 15 -> release rate 60 + KSR; modulator TL 0, feedback 7
		const int c2[8] = { 0x21, 0x21, 0x00, 0x07, 0xff, 0xff, 0x0f, 0x0f };
		for (int i = 0; i < 8; i++) wr(r, i, c2[i]);
		wr(r, 0x30, 0x00);
		wr(r, 0x10, 0x80);
		wr(r, 0x20, 0x1f);
		for (int k = 0; k < 50; k++) smp(r, out);
		ym_ref_get_state(r, &s);
		CHECK(s.active & 1, "channel 0 active while keyed");
		wr(r, 0x20, 0x0f);       // key off
		for (int k = 0; k < 4000; k++) smp(r, out);
		ym_ref_get_state(r, &s);
		CHECK(s.att[0] == 0x3ff && s.att[1] == 0x3ff && (s.active & 1), "quiet but still active until the periodic prepare (att %x %x act %x)", s.att[0], s.att[1], s.active);
		int16_t fz = s.fbin[0];
		for (int k = 0; k < 200; k++) smp(r, out);
		ym_ref_get_state(r, &s);
		CHECK(!(s.active & 1) && s.fbin[0] == fz && s.fb0[0] == fz && s.fb1[0] == fz, "masked after the periodic prepare (act %x), feedback frozen", s.active);
	}

	ym_ref_destroy(r);
	printf("ref_selftest: %d passed, %d failed\n", g_pass, g_fail);
	return g_fail ? 1 : 0;
}
