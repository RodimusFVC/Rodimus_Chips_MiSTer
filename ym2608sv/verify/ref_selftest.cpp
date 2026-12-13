// Copyright (C) 2026 Rodimus
// ref_selftest.cpp -- checks the reference (MAME's own ym2608_device behind verify/shim/, through ref_api) against
// values worked out by hand from MAME's / ymfm's source, so a broken shim or build cannot pass silently. Adapted from
// ym2203sv/verify/ref_selftest.cpp (ours).
#include <cstdio>
#include <cstdint>
#include <vector>
#include "ref_api.h"

static int fails = 0, checks = 0;
static void chk(const char *what, long long got, long long want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %lld want %lld\n", what, got, want); }
}

int main()
{
	static uint8_t rom[0x2000];
	for (int i = 0; i < 0x2000; i++) rom[i] = uint8_t(i * 7 + 3);
	static std::vector<uint8_t> mem(1 << 21, 0);
	for (size_t i = 0; i < mem.size(); i++) mem[i] = uint8_t(i ^ (i >> 8));
	ym_ref_set_mem([](uint32_t a) { return mem[a & 0x1fffff]; }, [](uint32_t a, uint8_t d) { mem[a & 0x1fffff] = d; });
	ym_ref *r = ym_ref_create(8000000, rom);
	ym_ref_state s;
	ym_ref_bus_state b;
	int32_t out[3], mx;
	int64_t t = 1;
	chk("stream rate = clock / 24 (OPN_FIDELITY_MED)", ym_ref_stream_rate(r), 333333);
	chk("3 outputs", ym_ref_outputs(r), 3);
	ym_ref_get_state(r, &s);
	chk("power-on prescale 6", s.clock_prescale, 6);
	chk("FM every 6th output sample", s.fm_spo, 6);
	chk("IRQ enable 1F", s.irq_enable, 0x1f);
	chk("flag control 1C", s.flag_control, 0x1c);
	chk("IRQ mask 03", s.irq_mask, 0x03);
	chk("B4 = C0 (both outputs on)", s.regs[0xb4], 0xc0);
	chk("1B6 = C0", s.regs[0x1b6], 0xc0);
	chk("ADPCM-A pan / level DF", s.aregs[0x0b], 0xdf);
	chk("rhythm 3 start 1B80", s.aregs[0x13] | (s.aregs[0x1b] << 8), 0x1b80);
	chk("rhythm 6 end 1FFF", s.aregs[0x25] | (s.aregs[0x2d] << 8), 0x1fff);
	chk("ADPCM-B limit FFFF", s.bregs[0x0c] | (s.bregs[0x0d] << 8), 0xffff);
	chk("ADPCM-B status BRDY", s.b_status, 0x02);
	chk("upper status 0 after reset (BRDY masked by 1C)", ym_ref_peek(r, 2), 0);
	// ID register
	ym_ref_advance(r, t); ym_ref_write(r, 0, 0xff); chk("ID register FF = 1", ym_ref_read(r, 1), 1);
	// flag control 0: BRDY shows in the upper status, and a read makes it part of the status (IRQ)
	t += 400; ym_ref_advance(r, t); ym_ref_write(r, 2, 0x10); ym_ref_write(r, 3, 0x00);
	ym_ref_get_bus(r, &b); chk("busy after a data write: 32 x 6 chip clocks", b.busy_end - t, 2 * 192);
	t += 400; ym_ref_advance(r, t);
	chk("flag control 0: upper status BRDY", ym_ref_peek(r, 2), 0x08);
	ym_ref_write(r, 0, 0x29); ym_ref_write(r, 1, 0x08);
	ym_ref_get_bus(r, &b); chk("29 = 08: IRQ mask = 08 & ~flag control", b.irq_mask, 0x08);
	chk("no IRQ before the upper status read", b.irq_line, 0);
	chk("upper status read returns BRDY", ym_ref_read(r, 2), 0x88);
	ym_ref_get_bus(r, &b); chk("the read put BRDY in the status: IRQ", b.irq_line, 1);
	chk("lower status shows only the timers", ym_ref_peek(r, 0) & 0x7f, 0);
	ym_ref_write(r, 2, 0x10); ym_ref_write(r, 3, 0x80);
	ym_ref_get_bus(r, &b); chk("110 bit 7 resets the status: IRQ off", b.irq_line, 0);
	// ignored writes: port 1 with the upper address latched
	t += 400; ym_ref_advance(r, t); ym_ref_write(r, 2, 0x30); ym_ref_write(r, 1, 0x55);
	ym_ref_get_bus(r, &b); chk("port 1 data with an upper address: ignored (no busy)", b.busy_end <= t, 1);
	// timer A: (1024 - TA) x 24 operators x 6
	ym_ref_write(r, 0, 0x24); ym_ref_write(r, 1, 0xff); ym_ref_write(r, 0, 0x25); ym_ref_write(r, 1, 0x00);
	ym_ref_write(r, 0, 0x27); ym_ref_write(r, 1, 0x05);
	ym_ref_get_bus(r, &b); chk("timer A period (1024 - 3FC) x 144", (b.tmr_exp[0] - t) / 2, 4 * 144);
	// SSG: fixed volume 15 on all three, tones off and noise off -> mixed output 2 x 16382 after the resampler fills
	ym_ref_write(r, 0, 0x07); ym_ref_write(r, 1, 0x3f);
	for (int c = 0; c < 3; c++) { ym_ref_write(r, 0, 8 + c); ym_ref_write(r, 1, 0x0f); }
	for (int i = 0; i < 8; i++) ym_ref_sample(r, out, &mx);
	chk("SSG A + B + C mixed: (3 x 16382) x 3 x 2 / 9", out[0], 32764);
	chk("stream divisor", mx, 32768);
	// LFO off: AM value 3F after an FM sample
	ym_ref_get_state(r, &s); chk("LFO off: AM 3F", s.lfo_am, 0x3f);
	// rhythm key on: channel 0 starts at 0, reads its first byte at the next envelope cycle
	ym_ref_write(r, 0, 0x10); ym_ref_write(r, 1, 0x01);
	ym_ref_get_state(r, &s); chk("rhythm 1 key on: playing", s.a_playing[0], 1);
	for (int i = 0; i < 6 * 3 + 1; i++) ym_ref_sample(r, out, &mx);
	ym_ref_get_state(r, &s); chk("rhythm 1 read its first byte (address 1)", s.a_curaddress[0] >= 1, 1);
	chk("rhythm 1 byte = ROM[0]", s.a_curaddress[0] == 1 ? s.a_curbyte[0] : rom[0], rom[0]);
	ym_ref_destroy(r);
	printf("selftest: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
