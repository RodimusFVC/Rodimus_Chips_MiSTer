// ref_selftest.cpp -- checks the reference (MAME's ym3526_device / ym3812_device / y8950_device built from verify/mame/ behind
// verify/shim/) against values worked out by hand from MAME's / ymfm's source, so the bench is known to drive and
// read it correctly (writes, reads, samples, timers, IRQ, time) before anything is compared with the RTL.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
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

	// 16. Y8950 (y8950_device: ymfm y8950 = OPL + adpcm_b_engine). Values from ymfm_opl.cpp y8950::* and
	//     ymfm_adpcm.cpp adpcm_b_channel::*.
	{
		static uint8_t mem[1 << 21];
		for (int i = 0; i < (1 << 21); i++) mem[i] = uint8_t(i * 7 + 3);
		struct Op { int we; uint32_t a; int d; };
		static std::vector<Op> ops;
		static std::vector<int> iow;
		static int ioin[2] = { 0x0a, 0x5c };
		ops.clear(); iow.clear();
		ym_ref_set_hooks([](int i) { return uint8_t(ioin[i]); }, [](int i, uint8_t d) { iow.push_back(i * 256 + d); },
		                 [](uint32_t a) { if (!ym_ref_peeking()) ops.push_back({ 0, a, 0 }); return mem[a]; },
		                 [](uint32_t a, uint8_t d) { ops.push_back({ 1, a, d }); mem[a] = d; });
		ym_ref_ab_state ab;
		r = fresh(2, 4000000);
		CHECK(ym_ref_stream_rate(r) == 55555 && ym_ref_outputs(r) == 1, "Y8950 rate %u", ym_ref_stream_rate(r));
		// power-on: status = BRDY only (no | 0x06); ADPCM-B limit 0xFFFF, step 127, address 0 (not latched)
		CHECK(ym_ref_read_y(r, 0, 0) == 0x08, "Y8950 status %02x", ym_ref_read_y(r, 0, 0));
		CHECK(ym_ref_read_y(r, 1, 0) == 0xff, "Y8950 data at 00");
		ym_ref_get_ab(r, &ab);
		CHECK(ab.status == 0x02 && ab.step == 127 && ab.curaddress == 0 && ab.regs[0x0c] == 0xff && ab.regs[0x0d] == 0xff, "Y8950 ADPCM power-on");
		// ADPCM-B / port writes do not reach the FM engine (no modified mark); 08 does (low bits to ADPCM-B reg 1 | 0x80)
		smp(r);
		wr(r, 0x07, 0x00); wr(r, 0x12, 0x80); wr(r, 0x10, 0xff); wr(r, 0x11, 0xff);
		ym_ref_get_state(r, &s);
		CHECK(s.modified == 0 && s.regs[0x12] == 0 && s.ab_regs[0x0b] == 0x80 && s.ab_regs[9] == 0xff && s.ab_regs[10] == 0xff, "ADPCM writes: FM modified %x", s.modified);
		wr(r, 0x08, 0xcf);
		ym_ref_get_state(r, &s);
		CHECK(s.modified == 0x1ff && s.regs[8] == 0xc0 && s.ab_regs[1] == 0x8f, "08 split: FM %02x ADPCM %02x", s.regs[8], s.ab_regs[1]);
		wr(r, 0x08, 0x00);
		// CPU-driven playback, delta-N 0xFFFF, level 0x80: START -> status PLAYING | BRDY
		wr(r, 0x07, 0x80);
		ym_ref_get_ab(r, &ab);
		CHECK(ab.status == 0x16 && ab.curaddress == 0xffffffffu, "START: status %x cur %x", ab.status, ab.curaddress);
		CHECK(ym_ref_read_y(r, 0, 0) == 0x09, "START status read %02x", ym_ref_read_y(r, 0, 0));
		wr(r, 0x0f, 0x7f);                                   // CPU byte: BRDY drops
		CHECK(ym_ref_read_y(r, 0, 0) == 0x01, "after CPU byte %02x", ym_ref_read_y(r, 0, 0));
		smp(r);                                              // position 0xFFFF, no step
		ym_ref_get_ab(r, &ab);
		CHECK(ab.position == 0xffff && ab.nibbles == 0, "sample 1: pos %x", ab.position);
		smp(r);                                              // carry, no nibble yet; fetch takes the CPU byte, BRDY
		ym_ref_get_ab(r, &ab);
		CHECK(ab.position == 0xfffe && ab.nibbles == 2 && ab.buffer == 0x7f000000u && (ab.status & 2), "sample 2: buffer %08x", ab.buffer);
		// nibble 7: delta (2 * 7 + 1) * 127 / 8 = 238; step 127 * 153 / 64 = 303; output (238 * 0xFFFD >> 16) * 128 >> 11 = 14
		int32_t o = smp(r);
		ym_ref_get_ab(r, &ab);
		CHECK(ab.accumulator == 238 && ab.output == 238 && ab.prev_output == 0 && ab.step == 303 && ab.nibbles == 1, "nibble 7: acc %d step %d", ab.accumulator, ab.step);
		CHECK(o == 14, "ADPCM output %d", o);
		// nibble F: delta -(15 * 303 / 8) = -568 -> -330; drained: accumulator 0, step 127, EOS, internal playing off
		smp(r);
		ym_ref_get_ab(r, &ab);
		CHECK(ab.output == -330 && ab.accumulator == 0 && ab.step == 127 && (ab.status & 0x01) && !(ab.status & 0x10), "nibble F: out %d status %x", ab.output, ab.status);
		CHECK(ym_ref_read_y(r, 0, 0) == 0x19, "EOS status read %02x", ym_ref_read_y(r, 0, 0));
		wr(r, 0x04, 0x10);                                   // 04 bit 4: clears EOS (and masks it)
		ym_ref_get_ab(r, &ab);
		CHECK(!(ab.status & 1), "EOS cleared by 04 bit 4: %x", ab.status);
		wr(r, 0x04, 0x00);
		CHECK(ym_ref_read_y(r, 0, 0) == 0x09, "status after EOS clear %02x", ym_ref_read_y(r, 0, 0));
		// a status read clears flags hidden by their masks: timer A 0xFF with mask 6 set, expire, read, unmask
		wr(r, 0x02, 0xff); wr(r, 0x04, 0x41);
		for (int k = 0; k < 6; k++) smp(r);
		ym_ref_get_state(r, &s);
		CHECK((s.status & 0x40) && !(ym_ref_peek_y(r, 0, 0) & 0x40), "masked flag A set %02x", s.status);
		ym_ref_read_y(r, 0, 0);
		ym_ref_get_state(r, &s);
		CHECK(!(s.status & 0x40), "status read cleared masked flag A: %02x", s.status);
		wr(r, 0x04, 0x00);
		ym_ref_get_state(r, &s);
		CHECK(!(s.status & 0x40) && s.irq_state == 0, "unmasked: flag A gone");
		// ROM, start unit 2 (byte 0x40), MEMDATA, no START: data-port reads at 0F = memory with two dummy bytes (the
		// CPU data register, 0 after reset); 09 reads 0xFF; MAME's own map reads 0xFF at 0F
		ym_ref_reset(r);
		ops.clear();
		wr(r, 0x08, 0x01); wr(r, 0x09, 0x02); wr(r, 0x0a, 0x00); wr(r, 0x0b, 0xff); wr(r, 0x0c, 0xff); wr(r, 0x07, 0x20);
		ym_ref_write(r, 0, 0x0f);
		CHECK(ym_ref_peek_y(r, 1, 1) == 0xff, "MAME map at 0F");
		uint8_t p1 = ym_ref_peek_y(r, 1, 0), p2 = ym_ref_peek_y(r, 1, 0);
		ym_ref_get_ab(r, &ab);
		CHECK(p1 == 0 && p2 == 0 && ab.curaddress == 0xffffffffu && ops.empty(), "peek: no side effects");
		int rd[6];
		for (int k = 0; k < 6; k++) rd[k] = ym_ref_read_y(r, 1, 0);
		CHECK(rd[0] == 0 && rd[1] == 0 && rd[2] == 0xc3 && rd[3] == 0xca && rd[4] == 0xd1 && rd[5] == 0xd8, "0F reads %02x %02x %02x %02x %02x %02x", rd[0], rd[1], rd[2], rd[3], rd[4], rd[5]);
		CHECK(ops.size() == 6 && ops[0].a == 0x40 && ops[5].a == 0x45 && !ops[0].we, "memory reads %zu", ops.size());
		ym_ref_write(r, 0, 0x09);
		CHECK(ym_ref_read_y(r, 1, 0) == 0xff && ops.size() == 6, "09 not readable");
		// ports: I/O direction 0x05, data 0xFF -> I/O write 0x05; keyboard out; reads of 05 / 19 / 1A
		wr(r, 0x18, 0xf5); wr(r, 0x19, 0xff); wr(r, 0x06, 0x5a);
		CHECK(iow.size() == 2 && iow[0] == 0x005 && iow[1] == 0x15a, "port writes");
		ym_ref_write(r, 0, 0x05);
		int kb = ym_ref_read_y(r, 1, 0);
		ym_ref_write(r, 0, 0x19);
		int io = ym_ref_read_y(r, 1, 0);
		ym_ref_write(r, 0, 0x1a);
		int pcm = ym_ref_read_y(r, 1, 0);
		CHECK(kb == 0x5c && io == 0x0a && pcm == 0x00, "port reads %02x %02x %02x", kb, io, pcm);
		// /IC (device_reset): ADPCM-B registers and channel reset, I/O direction kept
		ym_ref_reset(r);
		ym_ref_get_ab(r, &ab);
		CHECK(ab.io_ddr == 0x05 && ab.regs[2] == 0 && ab.regs[0x0c] == 0xff && ab.status == 0x02 && ab.curaddress == 0, "reset: ddr %x", ab.io_ddr);
		// record to RAM (1-bit DRAM: 4-byte units), start 0, stop 0: bytes 0..3 written, the 4th write hits the end:
		// EOS, address back to latching
		ops.clear();
		wr(r, 0x08, 0x00); wr(r, 0x07, 0x60);
		for (int k = 0; k < 4; k++) wr(r, 0x0f, 0x10 + k);
		ym_ref_get_ab(r, &ab);
		CHECK(ops.size() == 4 && ops[3].we && ops[3].a == 3 && ops[3].d == 0x13 && mem[2] == 0x12, "record writes %zu", ops.size());
		CHECK((ab.status & 1) && ab.curaddress == 0xffffffffu, "record end: status %x", ab.status);
		ym_ref_destroy(r);
		ym_ref_set_hooks(nullptr, nullptr, nullptr, nullptr);
	}

	printf("ref_selftest: %d / %d checks passed\n", g_pass, g_pass + g_fail);
	return g_fail ? 1 : 0;
}
