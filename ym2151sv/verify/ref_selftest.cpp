// ref_selftest.cpp -- checks the reference (MAME's ym2151_device built from verify/mame/ behind verify/shim/) against
// values worked out by hand from MAME's / ymfm's source, so the bench is known to drive and read it correctly (writes,
// reads, busy, /IC, output port, samples, timers, IRQ, time) before anything is compared with the RTL.
// Adapted from ym3526sv/verify/ref_selftest.cpp (ours).
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "ref_api.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...) do { if (cond) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int64_t g_t = 0;      // bench time, half chip clocks
static int64_t g_samples = 0;
// one register write (address then data) at the next odd time
static void wr(ym_ref *r, int reg, int val) { g_t += 2; ym_ref_advance(r, g_t | 1); ym_ref_write(r, 0, reg); ym_ref_write(r, 1, val); }
// one sample: the tick at the next multiple of 64 chip clocks
static void smp2(ym_ref *r, int32_t *lr)
{
	int32_t mx;
	float f[2];
	g_samples++;
	g_t = 128 * g_samples;
	ym_ref_advance(r, g_t);
	ym_ref_sample(r, lr, &mx, f);
}
static ym_ref *fresh(uint32_t clock) { g_t = 0; g_samples = 0; return ym_ref_create(clock); }

int main()
{
	ym_ref_state s;
	ym_ref_bus_state b;
	int32_t lr[2];

	// 1. stream: clock / (prescale 2 * 32 operators), integer division; 2 outputs
	{
		ym_ref *r = fresh(3579545);
		CHECK(ym_ref_stream_rate(r) == 55930, "rate 3.58 MHz = %u", ym_ref_stream_rate(r));
		CHECK(ym_ref_outputs(r) == 2, "outputs %u", ym_ref_outputs(r));
		ym_ref_destroy(r);
		r = fresh(4000000);
		CHECK(ym_ref_stream_rate(r) == 62500, "rate 4 MHz = %u", ym_ref_stream_rate(r));
		ym_ref_destroy(r);
	}

	// 2. power-on state (constructor + device_start + device_reset)
	ym_ref *r = fresh(3579545);
	ym_ref_get_state(r, &s);
	{
		bool regs0 = true;
		for (int i = 0; i < 0x100; i++) regs0 &= (s.regs[i] == ((i >= 0x20 && i < 0x28) ? 0xc0 : 0));
		CHECK(regs0, "regs after reset (0 except 0x20-0x27 = 0xC0)");
		bool ops = true;
		for (int op = 0; op < 32; op++) ops &= (s.att[op] == 0x3ff && s.egst[op] == 4 && s.phase[op] == 0 && s.key[op] == 0 && s.live[op] == 0);
		CHECK(ops, "operator power-on state");
		CHECK(s.env_counter == 0 && s.noise_lfsr == 1 && s.lfo_counter == 0 && s.noise_counter == 0 && s.noise_state == 0 && s.lfo_am == 0, "counters");
		CHECK(s.active == 0xff && s.modified == 0xff && s.prepare_count == 0 && s.clock_prescale == 2, "engine: active %x modified %x", s.active, s.modified);
		CHECK(s.status == 0 && s.irq_mask == 0x03 && s.irq_state == 0 && s.timer_running[0] == 0 && s.timer_running[1] == 0, "status / irq mask / timers");
		CHECK(s.tmr_en[0] == 0 && s.tmr_en[1] == 0 && s.irq_line == 0, "shim timers disarmed, irq low");
		CHECK(s.address == 0 && s.reset_state == 1 && s.busy_end == 0, "address / reset state / busy");
		bool nw = true;
		for (int i = 0; i < 256; i++) nw &= (s.nwave_full[i] == 0);
		CHECK(nw, "noise LFO waveform empty");
	}
	// 3. reads: A0 = 1 status, A0 = 0 0xFF
	CHECK(ym_ref_read(r, 1) == 0x00, "status read %02x", ym_ref_read(r, 1));
	CHECK(ym_ref_read(r, 0) == 0xff, "A0 = 0 read %02x", ym_ref_read(r, 0));

	// 4. first sample, nothing written: prepare (reset's mode write), all quiet
	{
		smp2(r, lr);
		ym_ref_get_state(r, &s);
		CHECK(lr[0] == 0 && lr[1] == 0, "silent sample %d %d", lr[0], lr[1]);
		CHECK(s.env_counter == 1 && s.modified == 0 && s.prepare_count == 0 && s.active == 0 && s.total_clocks == 1, "after sample 1: env %u mod %x pc %u act %x", s.env_counter, s.modified, s.prepare_count, s.active);
		// noise: two LFSR steps per sample: 1 -> 3 -> 7 (bit 0 = bit 17 ^ bit 14 ^ 1 of the shifted value);
		// counter (frequency 0 ^ 0x1F = 31) 0 -> 2; LFO rate 0: counter += 0x10
		CHECK(s.noise_lfsr == 7 && s.noise_counter == 2 && s.noise_state == 0, "noise after 1: lfsr %x cnt %u", s.noise_lfsr, s.noise_counter);
		CHECK(s.lfo_counter == 0x10 && s.lfo_am == 0, "lfo after 1: %x", s.lfo_counter);
		// the noise waveform entry one ahead of the LFO index (0) = LFSR bits 24:17 (0)
		CHECK(s.nwave_full[1] == 0, "noise wave entry");
		// envelope counter: +1, skipping sub-count 3: 1, 2, 4, 5, 6, 8
		smp2(r, lr); ym_ref_get_state(r, &s); CHECK(s.env_counter == 2, "env 2: %u", s.env_counter);
		smp2(r, lr); ym_ref_get_state(r, &s); CHECK(s.env_counter == 4, "env 3: %u", s.env_counter);
		smp2(r, lr); smp2(r, lr); smp2(r, lr); ym_ref_get_state(r, &s); CHECK(s.env_counter == 8, "env 6: %u", s.env_counter);
		CHECK(s.prepare_count == 5, "prepare count %u", s.prepare_count);
	}

	// 5. address writes do not mark the engine modified nor set busy; data writes do (any address)
	g_t += 2; ym_ref_advance(r, g_t | 1);
	ym_ref_write(r, 0, 0xf7);
	ym_ref_get_state(r, &s);
	CHECK(s.address == 0xf7 && s.modified == 0 && s.busy_end == 0, "address write");
	int64_t tw = g_t | 1;
	ym_ref_write(r, 1, 0x99);
	ym_ref_get_state(r, &s);
	CHECK(s.modified == 0xff && s.regs[0xf7] == 0x99, "data write marks modified");
	// busy: 32 * prescale 2 = 64 chip clocks from the write
	CHECK(s.busy_end == tw + 128, "busy end %lld vs %lld", (long long)s.busy_end, (long long)(tw + 128));
	ym_ref_advance(r, tw + 127);
	CHECK(ym_ref_read(r, 1) == 0x80, "busy read %02x", ym_ref_read(r, 1));
	ym_ref_advance(r, tw + 128);
	CHECK(ym_ref_read(r, 1) == 0x00, "busy over %02x", ym_ref_read(r, 1));
	g_t = tw + 128;

	// 6. register 0x19: AM depth (bit 7 = 0) at 0x19, PM depth (bit 7 = 1) at 0x1A; a write to 0x1A is not stored
	wr(r, 0x19, 0x45); wr(r, 0x19, 0xa3); wr(r, 0x1a, 0x11);
	ym_ref_get_state(r, &s);
	CHECK(s.regs[0x19] == 0x45 && s.regs[0x1a] == 0xa3, "AMD / PMD %02x %02x", s.regs[0x19], s.regs[0x1a]);
	wr(r, 0x19, 0x00); wr(r, 0x19, 0x80);

	// 7. key on register 0x08: channel bits 2:0, operator mask bits 6:3 -> m_op[0..3] = offsets ch, ch+16, ch+8, ch+24
	wr(r, 0x08, 0x05 | (0x5 << 3));
	ym_ref_get_state(r, &s);
	CHECK(s.live[5] == 1 && s.live[21] == 0 && s.live[13] == 1 && s.live[29] == 0, "key on sources %d %d %d %d", s.live[5], s.live[21], s.live[13], s.live[29]);
	wr(r, 0x08, 0x05);

	// 8. output port: a write to 0x1B sends data >> 6 to the port
	wr(r, 0x1b, 0xc3);
	ym_ref_get_bus(r, &b);
	CHECK(b.port == 3 && b.port_calls == 1, "port %d calls %llu", b.port, (unsigned long long)b.port_calls);
	wr(r, 0x1b, 0x41);
	ym_ref_get_bus(r, &b);
	CHECK(b.port == 1 && b.port_calls == 2, "port %d", b.port);

	// 9. /IC low: writes ignored (no store, no busy, no port); release: chip reset (port kept, address kept)
	{
		g_t += 2; ym_ref_advance(r, g_t | 1);
		ym_ref_get_state(r, &s);
		int64_t be = s.busy_end;
		ym_ref_ic(r, 0);
		ym_ref_write(r, 0, 0x30);
		ym_ref_write(r, 1, 0x55);
		ym_ref_write(r, 0, 0x1b);
		ym_ref_write(r, 1, 0x80);
		ym_ref_get_state(r, &s);
		ym_ref_get_bus(r, &b);
		CHECK(s.regs[0x30] == 0 && s.regs[0x1b] == 0x41 && s.address == 0x1b && s.busy_end == be && b.port == 1 && s.reset_state == 0, "writes during /IC low");
		ym_ref_ic(r, 1);
		ym_ref_get_state(r, &s);
		ym_ref_get_bus(r, &b);
		CHECK(s.regs[0x1b] == 0 && s.regs[0x20] == 0xc0 && s.address == 0x1b && b.port == 1 && s.reset_state == 1 && s.modified == 0xff, "reset on /IC rise");
		bool lv = true;
		for (int op = 0; op < 32; op++) lv &= (s.live[op] == 0);
		CHECK(lv, "key sources cleared");
		CHECK(s.lfo_counter != 0 && s.env_counter == 8, "LFO / envelope counter kept");
	}

	// 10. timer A: value 0x3FF -> (1024 - 1023) * 32 * 2 = 64 chip clocks; flag only with enable (0x14 bit 2)
	{
		wr(r, 0x10, 0xff); wr(r, 0x11, 0x03);
		g_t += 2; ym_ref_advance(r, g_t | 1);
		int64_t t0 = g_t | 1;
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x05);
		ym_ref_get_state(r, &s);
		CHECK(s.timer_running[0] == 1 && s.tmr_en[0] == 1 && s.tmr_exp[0] == t0 + 128, "timer A armed exp %lld", (long long)(s.tmr_exp[0] - t0));
		ym_ref_advance(r, t0 + 127);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 0 && b.irq_line == 0, "no flag yet");
		ym_ref_advance(r, t0 + 128);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 1 && b.irq_line == 1 && b.irq_state == 1 && b.tmr_exp[0] == t0 + 256, "flag A, IRQ, re-armed: %02x %lld", b.status, (long long)(b.tmr_exp[0] - t0));
		CHECK((ym_ref_read(r, 1) & 0x7f) == 0x01, "status %02x", ym_ref_read(r, 1));
		// reset flag A (bit 4) keeping the timer: 0x15
		g_t = t0 + 129;
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x15);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 0 && b.irq_line == 0 && b.timer_running[0] == 1 && b.tmr_exp[0] == t0 + 256, "flag reset, timer running");
		// enable off: the next expiry sets no flag but still re-arms
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x01);
		ym_ref_advance(r, t0 + 257);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 0 && b.timer_running[0] == 1 && b.tmr_exp[0] == t0 + 384, "expiry without enable");
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x00);
		ym_ref_get_bus(r, &b);
		CHECK(b.timer_running[0] == 0 && b.tmr_en[0] == 0, "timer A stopped");
		g_t = t0 + 257;
	}

	// 11. timer B: value 0xFF -> 16 * 1 - (samples & 15) samples of 64 chip clocks
	{
		ym_ref_get_bus(r, &b);
		int ph = b.total_clocks & 15;
		wr(r, 0x12, 0xff);
		int64_t t0 = g_t | 1;
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x0a);
		ym_ref_get_bus(r, &b);
		CHECK(b.timer_running[1] == 1 && b.tmr_exp[1] == t0 + 2 * 64 * (16 - ph), "timer B period %lld (phase %d)", (long long)(b.tmr_exp[1] - t0) / 2, ph);
		int64_t e = b.tmr_exp[1];
		ym_ref_advance(r, e);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 2 && b.irq_line == 1 && b.tmr_exp[1] == e + 2 * 64 * 16, "flag B, re-armed full period");
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x20);
		ym_ref_get_bus(r, &b);
		CHECK((b.status & 3) == 0 && b.irq_line == 0 && b.timer_running[1] == 0, "flag B reset, timer B stopped");
		g_t = e;
	}

	// 12. CSM: timer A expiry with 0x14 bit 7 sets the CSM key-on source of every operator and marks all modified
	{
		ym_ref_destroy(r);
		r = fresh(3579545);
		smp2(r, lr);
		wr(r, 0x10, 0xff); wr(r, 0x11, 0x03);
		int64_t t0 = (g_t + 2) | 1;
		g_t += 2; ym_ref_advance(r, t0);
		ym_ref_write(r, 0, 0x14); ym_ref_write(r, 1, 0x81);
		ym_ref_advance(r, t0 + 128);
		ym_ref_get_state(r, &s);
		bool csm = true;
		for (int op = 0; op < 32; op++) csm &= (s.live[op] == 4);
		CHECK(csm && s.modified == 0xff && (s.status & 3) == 0, "CSM key-on sources, no flag (enable off)");
		g_t = t0 + 128;
		// the next sample prepares: key on (attack) and clears the CSM source
		g_samples = (g_t + 127) / 128 - 1;
		smp2(r, lr);
		ym_ref_get_state(r, &s);
		bool ka = true;
		for (int op = 0; op < 32; op++) ka &= (s.live[op] == 0 && s.key[op] == 1);
		CHECK(ka, "CSM key on");
	}

	// 13. a note: channel 0, algorithm 7 (all carriers), m_op[0] (offset 0): MUL 1, TL 0, AR 31; KC 0x4A (A4)
	//     phase step = table[8 << 6] >> (4 ^ 7) = 65984 >> 3 = 8248; outputs from the hand-computed sine / power
	//     tables then the YM3012 round trip: 426, 826, 1224, 1616 on both outputs
	{
		ym_ref_destroy(r);
		r = fresh(3579545);
		smp2(r, lr);
		wr(r, 0x28, 0x4a); wr(r, 0x40, 0x01); wr(r, 0x60, 0x00); wr(r, 0x80, 0x1f); wr(r, 0x20, 0xc7); wr(r, 0x08, 0x08);
		g_samples = (g_t + 127) / 128;
		const int32_t exp[4] = { 426, 826, 1224, 1616 };
		for (int n = 0; n < 4; n++)
		{
			smp2(r, lr);
			CHECK(lr[0] == exp[n] && lr[1] == exp[n], "note sample %d: %d %d (expected %d)", n, lr[0], lr[1], exp[n]);
		}
		ym_ref_get_state(r, &s);
		CHECK(s.c_phase_step[0] == 8248 && s.phase[0] == 4 * 8248 && s.att[0] == 0, "phase step %u phase %u att %u", s.c_phase_step[0], s.phase[0], s.att[0]);
		// right output off (0x20 bit 7): left only
		wr(r, 0x20, 0x47);
		g_samples = (g_t + 127) / 128;
		smp2(r, lr);
		CHECK(lr[0] != 0 && lr[1] == 0, "left only %d %d", lr[0], lr[1]);
	}

	// 14. YM3012 round trip: 10-bit mantissa (8 channels of full scale overflow the 16-bit range: clamp)
	{
		ym_ref_destroy(r);
		r = fresh(3579545);
		smp2(r, lr);
		for (int c = 0; c < 8; c++)
		{
			wr(r, 0x28 + c, 0x4a); wr(r, 0x20 + c, 0xc7);
			for (int k = 0; k < 4; k++) { int o = c + 8 * k; wr(r, 0x40 + o, 0x01); wr(r, 0x60 + o, 0); wr(r, 0x80 + o, 0x1f); }
			wr(r, 0x08, c | 0x78);
		}
		g_samples = (g_t + 127) / 128;
		int32_t mx = 0, mn = 0;
		for (int n = 0; n < 400; n++)
		{
			smp2(r, lr);
			if (lr[0] > mx) mx = lr[0];
			if (lr[0] < mn) mn = lr[0];
			int32_t v = lr[0] < 0 ? -lr[0] - 1 : lr[0];
			int drop = v >= 16384 ? 6 : v >= 8192 ? 5 : v >= 4096 ? 4 : v >= 2048 ? 3 : v >= 1024 ? 2 : v >= 512 ? 1 : 0;
			if (lr[0] != 32767 && lr[0] != -32768)
				CHECK((lr[0] & ((1 << drop) - 1)) == 0, "mantissa %d", lr[0]);
		}
		CHECK(mx == 32767 && mn == -32768, "clamp %d %d", mx, mn);
	}

	ym_ref_destroy(r);
	printf("RESULT %s: %d / %d checks\n", g_fail ? "FAIL" : "PASS", g_pass, g_pass + g_fail);
	return g_fail ? 1 : 0;
}
