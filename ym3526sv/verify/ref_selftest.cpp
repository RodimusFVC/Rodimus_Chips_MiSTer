// ref_selftest.cpp -- checks the reference (MAME's ym3526_device / ym3812_device built from verify/mame/ behind
// verify/shim/) against values worked out by hand from MAME's / ymfm's source, so the bench is known to drive and
// read it correctly (writes, reads, samples, timers, IRQ, time) before anything is compared with the RTL.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "ref_api.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...) do { if (cond) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int64_t g_t = 0;      // bench time, half chip clocks
static int64_t g_samples = 0;
static void wr(ym_ref *r, int reg, int val) { g_t += 2; ym_ref_advance(r, g_t | 1); ym_ref_write(r, 0, reg); ym_ref_write(r, 1, val); }
// one sample: the tick at the next multiple of 72 chip clocks
static int32_t smp(ym_ref *r)
{
	int32_t out, mx;
	float f;
	g_samples++;
	g_t = 144 * g_samples;
	ym_ref_advance(r, g_t);
	ym_ref_sample(r, &out, &mx, &f);
	return out;
}
static ym_ref *fresh(int type, uint32_t clock) { g_t = 0; g_samples = 0; return ym_ref_create(type, clock); }

int main()
{
	ym_ref_state s;

	// 1. stream: clock / (prescale 4 * 18 operators), integer division; 1 output (OPL / OPL2)
	{
		ym_ref *r = fresh(0, 3000000);
		CHECK(ym_ref_stream_rate(r) == 41666, "rate 3 MHz = %u", ym_ref_stream_rate(r));
		CHECK(ym_ref_outputs(r) == 1, "outputs %u", ym_ref_outputs(r));
		ym_ref_destroy(r);
		r = fresh(1, 3579545);
		CHECK(ym_ref_stream_rate(r) == 49715, "rate 3.58 MHz = %u", ym_ref_stream_rate(r));
		ym_ref_destroy(r);
	}

	// 2. power-on state (constructor + device_reset)
	ym_ref *r = fresh(0, 3000000);
	ym_ref_get_state(r, &s);
	{
		bool regs0 = true;
		for (int i = 0; i < 0x100; i++) regs0 &= (s.regs[i] == 0);
		CHECK(regs0, "regs not zero after reset");
		bool ops = true;
		for (int op = 0; op < 18; op++) ops &= (s.att[op] == 0x3ff && s.egst[op] == 4 && s.phase[op] == 0 && s.key[op] == 0 && s.live[op] == 0);
		CHECK(ops, "operator power-on state");
		CHECK(s.env_counter == 0 && s.noise == 1 && s.am_counter == 0 && s.pm_counter == 0 && s.lfo_am == 0, "counters");
		CHECK(s.active == 0x1ff && s.modified == 0x1ff && s.prepare_count == 0 && s.clock_prescale == 4, "engine: active %x modified %x", s.active, s.modified);
		CHECK(s.status == 0 && s.irq_mask == 0x60 && s.irq_state == 0 && s.timer_running[0] == 0 && s.timer_running[1] == 0, "status / irq mask / timers");
		CHECK(s.tmr_en[0] == 0 && s.tmr_en[1] == 0 && s.irq_line == 0, "shim timers disarmed, irq low");
		CHECK(s.address == 0, "address");
	}
	// 3. reads: status | 0x06; A0 = 1 reads 0xFF
	CHECK(ym_ref_read(r, 0) == 0x06, "status read %02x", ym_ref_read(r, 0));
	CHECK(ym_ref_read(r, 1) == 0xff, "data read %02x", ym_ref_read(r, 1));

	// 4. first sample, nothing written: prepare (reset's mode write marked everything modified), all quiet
	{
		int32_t o = smp(r);
		ym_ref_get_state(r, &s);
		CHECK(o == 0, "silent sample %d", o);
		CHECK(s.env_counter == 4 && s.modified == 0 && s.prepare_count == 0 && s.active == 0 && s.total_clocks == 1, "after sample 1: env %u mod %x pc %u act %x", s.env_counter, s.modified, s.prepare_count, s.active);
		CHECK(s.am_counter == 1 && s.pm_counter == 1 && s.lfo_am == 0, "lfo after 1");
		// noise: lfsr <<= 1; bit0 = bit23 ^ bit9 ^ bit8 ^ bit1 of the shifted value: 1 -> 2 | 1 = 3
		CHECK(s.noise == 3, "noise after 1 = %x", s.noise);
	}

	// 5. address writes do not mark the engine modified; data writes do (any address)
	g_t += 2; ym_ref_advance(r, g_t | 1);
	ym_ref_write(r, 0, 0xf7);
	ym_ref_get_state(r, &s);
	CHECK(s.address == 0xf7 && s.modified == 0, "address write");
	ym_ref_write(r, 1, 0x99);
	ym_ref_get_state(r, &s);
	CHECK(s.modified == 0x1ff && s.regs[0xf7] == 0x99, "data write to 0xf7 stored, marks modified");
	smp(r);

	// 6. additive channel 0, carrier only: MULT 8 (x8), AR 15, TL 0, block 7, fnum 0x100:
	//    phase step = ((0x100 << 2) << 7 >> 2) * 16 >> 1 = 0x40000; keycode = 7 << 1 | fnum bit 9 = 14, KSR off: >> 2 = 3,
	//    attack rate 60 + 3 = 63 >= 62 -> attenuation 0 at the key on. Modulator AR 0: stays at 0x3ff (silent).
	wr(r, 0x23, 0x08); wr(r, 0x43, 0x00); wr(r, 0x63, 0xf0); wr(r, 0x83, 0x00);
	wr(r, 0x20, 0x00); wr(r, 0x40, 0x00); wr(r, 0x60, 0x00); wr(r, 0x80, 0x00);
	wr(r, 0xc0, 0x01); wr(r, 0xa0, 0x00); wr(r, 0xb0, 0x3d);
	{
		ym_ref_get_state(r, &s);
		CHECK(s.live[3] == 1 && s.live[0] == 1 && s.key[3] == 0, "key-on source set at the write, key state at the next prepare");
		int32_t o = smp(r);
		ym_ref_get_state(r, &s);
		CHECK(s.c_phase_step[3] == 0x40000, "phase step %x", s.c_phase_step[3]);
		// same sample: attack -> decay (attenuation 0) -> sustain (SL 0: attenuation >= 0)
		CHECK(s.c_eg_rate[3][1] == 63 && s.att[3] == 0 && s.egst[3] == 3 && s.key[3] == 1, "instant attack: rate %d att %x st %d", s.c_eg_rate[3][1], s.att[3], s.egst[3]);
		CHECK(s.phase[3] == 0x40000, "phase after key-on sample %x", s.phase[3]);
		// phase index 0x100: abs_sin(~0x100 & 0xff = 0xff) = 0 -> volume X(0x3fa) = 0x1fe8 = 8168, >> 1 = 4084;
		// roundtrip_fp: top bit 11 -> exponent 4 -> 3 low bits cleared: 4080
		CHECK(o == 4080, "output %d (expect 4080)", o);
		o = smp(r);   // phase 0x200: abs_sin(0) = 0x859, negative half
		ym_ref_get_state(r, &s);
		CHECK(s.phase[3] == 0x80000 && s.att[3] == 0 && s.egst[3] == 3, "sustain, DR 0 / RR 0 hold attenuation 0: phase %x st %d", s.phase[3], s.egst[3]);
		// 0x859 + 0 -> attenuation_to_volume(0x859) = s_power_table[0x59] >> 8 = X(0x245) = 0x1914 >> 8 = 25, negative: -25 >> 1 = -13
		CHECK(o == -13, "output %d (expect -13)", o);
		o = smp(r);   // phase 0x300: negative peak -8168 >> 1 = -4084; roundtrip rounds towards -inf: -4088
		CHECK(o == -4088, "output %d (expect -4088)", o);
	}
	// 7. modulator delay (MODULATOR_DELAY): channel 0 in FM mode, the carrier is modulated by the previous sample's
	//    modulator output (feedback[1]); check the feedback pipe moves one sample per clock
	{
		ym_ref_get_state(r, &s);
		int16_t fin = s.fbin[0];
		smp(r);
		ym_ref_get_state(r, &s);
		CHECK(s.fb1[0] == fin, "feedback[1] = previous feedback_in");
	}

	// 8. KSL bit swap: register 0x40 bits 7:6 = 01 -> op_ksl 2 (x4); block 7 fnum 0x100 -> fnum_to_atten[4] = 40, - 0
	wr(r, 0x43, 0x40 | 0x05);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_total_level[3] == 5 * 8 + (40 << 2), "KSL 01 -> x4: total level %u", s.c_total_level[3]);
	wr(r, 0x43, 0x80 | 0x05);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_total_level[3] == 5 * 8 + (40 << 1), "KSL 10 -> x2: total level %u", s.c_total_level[3]);
	// 9. note select (0x08 bit 6) picks fnum bit 8 for the keycode: fnum 0x100 -> keycode 15, KSR on (0x20 bit 4)
	wr(r, 0x23, 0x18); wr(r, 0x08, 0x40);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_eg_rate[3][4] == 0 && s.c_eg_rate[3][1] == 63, "rates with RR 0 / AR 15");
	wr(r, 0x83, 0x01);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_eg_rate[3][4] == 4 + 15, "release rate 4 + KSR 15 = %d", s.c_eg_rate[3][4]);
	wr(r, 0x08, 0x00);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_eg_rate[3][4] == 4 + 14, "note select 0: keycode 14 -> %d", s.c_eg_rate[3][4]);
	// sustain level 15 means 31
	wr(r, 0x83, 0xf1);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_eg_sustain[3] == (31u << 5), "SL 15 = %u", s.c_eg_sustain[3]);
	ym_ref_destroy(r);

	// 10. timer A: 0x02 = 0xff -> period 1024 - 4 * 255 = 4 samples = 4 * 72 chip clocks; load (0x04 bit 0)
	r = fresh(0, 3000000);
	smp(r);
	wr(r, 0x02, 0xff);
	int64_t tw = g_t | 1;
	wr(r, 0x04, 0x01);
	tw = g_t | 1;
	ym_ref_get_state(r, &s);
	CHECK(s.timer_running[0] == 1 && s.tmr_en[0] == 1 && s.tmr_exp[0] == tw + 2 * 4 * 72, "timer A armed: exp %lld vs %lld", (long long)s.tmr_exp[0], (long long)(tw + 2 * 288));
	ym_ref_advance(r, tw + 2 * 288 - 1);
	CHECK(ym_ref_read(r, 0) == 0x06, "before expiry: %02x", ym_ref_read(r, 0));
	ym_ref_advance(r, tw + 2 * 288);
	ym_ref_get_state(r, &s);
	CHECK(ym_ref_read(r, 0) == 0xc6 && s.irq_line == 1 && s.irq_state == 1, "at expiry: status %02x irq %d", ym_ref_read(r, 0), s.irq_line);
	CHECK(s.tmr_en[0] == 1 && s.tmr_exp[0] == tw + 4 * 288, "timer A re-armed from the expiry: %lld", (long long)s.tmr_exp[0]);
	// a load write while running does not restart it
	g_t = tw + 2 * 288 + 10;
	ym_ref_advance(r, g_t | 1);
	ym_ref_write(r, 0, 0x04); ym_ref_write(r, 1, 0x01);
	ym_ref_get_state(r, &s);
	CHECK(s.tmr_exp[0] == tw + 4 * 288, "load while running keeps the schedule");
	// mask timer A + reset its flag (0x04 bit 6): status bits hidden, IRQ off
	ym_ref_write(r, 1, 0x41);
	ym_ref_get_state(r, &s);
	CHECK(ym_ref_read(r, 0) == 0x06 && s.irq_line == 0 && s.status == 0, "masked + reset: %02x status %02x", ym_ref_read(r, 0), s.status);
	// next expiry sets the flag inside, still masked
	ym_ref_advance(r, tw + 4 * 288);
	ym_ref_get_state(r, &s);
	CHECK(s.status == 0x40 && ym_ref_read(r, 0) == 0x06 && s.irq_line == 0, "masked flag: status %02x read %02x", s.status, ym_ref_read(r, 0));
	// unmask (bit 6 = 0, bit 0 = 1): the flag shows and raises IRQ
	g_t = tw + 4 * 288 + 20;
	ym_ref_advance(r, g_t | 1);
	ym_ref_write(r, 1, 0x01);
	ym_ref_get_state(r, &s);
	CHECK(ym_ref_read(r, 0) == 0xc6 && s.irq_line == 1, "unmasked: %02x", ym_ref_read(r, 0));
	// IRQ reset (bit 7): register keeps its other bits, flags cleared, timers untouched
	ym_ref_write(r, 1, 0x80);
	ym_ref_get_state(r, &s);
	CHECK(s.regs[4] == 0x81 && ym_ref_read(r, 0) == 0x06 && s.irq_line == 0 && s.tmr_en[0] == 1, "irq reset: reg %02x read %02x", s.regs[4], ym_ref_read(r, 0));
	// stop (load 0)
	ym_ref_write(r, 1, 0x00);
	ym_ref_get_state(r, &s);
	CHECK(s.tmr_en[0] == 0 && s.timer_running[0] == 0, "timer A stopped");

	// 11. timer B: period 16 * (256 - v) samples minus (total samples & 15) at the load
	for (int k = 0; k < 9; k++) smp(r);   // 1 + 9 + (writes do not count) samples so far
	ym_ref_get_state(r, &s);
	int tc = s.total_clocks;
	wr(r, 0x03, 0xfe);
	wr(r, 0x04, 0x02);
	tw = g_t | 1;
	ym_ref_get_state(r, &s);
	CHECK(s.tmr_en[1] == 1 && s.tmr_exp[1] == tw + 2 * 72 * (16 * 2 - (tc & 15)), "timer B: exp %lld vs %lld (tc %d)", (long long)s.tmr_exp[1], (long long)(tw + 144 * (32 - (tc & 15))), tc);
	ym_ref_advance(r, s.tmr_exp[1]);
	ym_ref_get_state(r, &s);
	CHECK(ym_ref_read(r, 0) == 0xa6 && s.irq_line == 1, "timer B flag: %02x", ym_ref_read(r, 0));
	CHECK(s.tmr_exp[1] == tw + 2 * 72 * (16 * 2 - (tc & 15)) + 2 * 72 * 32, "timer B re-arm without the adjustment");
	// reset flag B only (bit 5)
	g_t = s.tmr_exp[1] - (s.tmr_exp[1] & 1) + 2;
	ym_ref_advance(r, g_t | 1);
	ym_ref_write(r, 0, 0x04); ym_ref_write(r, 1, 0x22);
	ym_ref_get_state(r, &s);
	CHECK(ym_ref_read(r, 0) == 0x06 && s.irq_line == 0 && s.tmr_en[1] == 1, "flag B reset: %02x", ym_ref_read(r, 0));

	// 12. device_reset: status 0, IRQ low, timers stopped, registers 0, address kept
	ym_ref_write(r, 1, 0x02);
	ym_ref_write(r, 0, 0x55);
	ym_ref_reset(r);
	ym_ref_get_state(r, &s);
	CHECK(s.tmr_en[1] == 0 && s.timer_running[1] == 0 && s.regs[3] == 0 && s.address == 0x55 && s.modified == 0x1ff, "reset: timers / regs / address");
	ym_ref_destroy(r);

	// 13. CSM: 0x08 bit 7 + timer A expiry keys every operator on (key-on source bit 2), cleared at the next prepare
	r = fresh(0, 3000000);
	smp(r);
	wr(r, 0x08, 0x80);
	wr(r, 0x02, 0xff);
	wr(r, 0x04, 0x01);
	tw = g_t | 1;
	smp(r);
	ym_ref_advance(r, tw + 2 * 288);
	ym_ref_get_state(r, &s);
	{
		bool all = true;
		for (int op = 0; op < 18; op++) all &= (s.live[op] == 4 && s.key[op] == 0);
		CHECK(all && s.modified == 0x1ff, "CSM key-on sources: live %x mod %x", s.live[0], s.modified);
	}
	while (g_t < tw + 2 * 288) smp(r);
	ym_ref_get_state(r, &s);
	{
		bool all = true;
		for (int op = 0; op < 18; op++) all &= (s.live[op] == 0 && s.key[op] == 1 && s.egst[op] == 1);
		CHECK(all, "CSM: keyed on at the prepare, source cleared: live %x key %d st %d", s.live[0], s.key[0], s.egst[0]);
	}
	wr(r, 0x19, 0x00);   // any data write: next prepare sees no key-on source -> release
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.key[5] == 0 && s.egst[5] == 4, "CSM key off at the next prepare: key %d st %d", s.key[5], s.egst[5]);
	ym_ref_destroy(r);

	// 14. rhythm key-ons: 0xBD bit 5 + BD (bit 4) -> ops 12 + 15; HH (bit 0) -> op 13; SD (bit 3) -> op 16;
	//     TOM (bit 2) -> op 14; TC (bit 1) -> op 17. Without bit 5 the rhythm sources are all 0.
	r = fresh(0, 3000000);
	wr(r, 0xbd, 0x3f);
	ym_ref_get_state(r, &s);
	CHECK(s.live[12] == 2 && s.live[15] == 2 && s.live[13] == 2 && s.live[16] == 2 && s.live[14] == 2 && s.live[17] == 2 && s.live[11] == 0, "rhythm all");
	wr(r, 0xbd, 0x21);
	ym_ref_get_state(r, &s);
	CHECK(s.live[13] == 2 && s.live[12] == 0 && s.live[16] == 0 && s.live[14] == 0 && s.live[17] == 0, "rhythm HH only");
	wr(r, 0xbd, 0x1f);
	ym_ref_get_state(r, &s);
	CHECK(s.live[13] == 0 && s.live[12] == 0, "rhythm bits without enable");
	// AM / PM depth: lfo_am = triangle >> (9 - 2 * depth)
	wr(r, 0xbd, 0x80);
	for (int k = 0; k < 200; k++) smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.lfo_am == ((s.am_counter - 1) >> 7), "AM depth 1: %d at counter %d", s.lfo_am, s.am_counter);
	wr(r, 0xbd, 0x00);
	for (int k = 0; k < 900; k++) smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.lfo_am == ((s.am_counter - 1) >> 9), "AM depth 0: %d at counter %d", s.lfo_am, s.am_counter);
	ym_ref_destroy(r);

	// 15. OPL2 waveform select: needs 0x01 bit 5; YM3526 ignores 0xE0-0xF5
	r = fresh(1, 3579545);
	wr(r, 0xe0, 0x03);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_waveform[0] == 0, "OPL2 without WSE: waveform %d", s.c_waveform[0]);
	wr(r, 0x01, 0x20);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_waveform[0] == 3, "OPL2 with WSE: waveform %d", s.c_waveform[0]);
	wr(r, 0xe0, 0x06);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_waveform[0] == 2, "OPL2 only 2 bits: waveform %d", s.c_waveform[0]);
	CHECK(ym_ref_read(r, 0) == 0x06, "OPL2 status %02x", ym_ref_read(r, 0));
	ym_ref_destroy(r);
	r = fresh(0, 3000000);
	wr(r, 0x01, 0x20); wr(r, 0xe0, 0x03);
	smp(r);
	ym_ref_get_state(r, &s);
	CHECK(s.c_waveform[0] == 0, "YM3526: one waveform");
	ym_ref_destroy(r);

	printf("ref_selftest: %d / %d checks passed\n", g_pass, g_pass + g_fail);
	return g_fail ? 1 : 0;
}
