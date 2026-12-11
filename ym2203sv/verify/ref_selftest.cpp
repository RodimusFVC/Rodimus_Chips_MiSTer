// ref_selftest.cpp -- checks the reference (MAME's own ym2203_device behind verify/shim/, through ref_api) against
// values worked out by hand from MAME's / ymfm's source, so a broken shim or build cannot pass silently.
#include <cstdio>
#include <cstdint>
#include "ref_api.h"

static int fails = 0, checks = 0;
static void chk(const char *what, long long got, long long want)
{
	checks++;
	if (got != want) { fails++; printf("FAIL %s: got %lld want %lld\n", what, got, want); }
}

int main()
{
	ym_ref *r = ym_ref_create(4000000);
	ym_ref_state s;
	ym_ref_bus_state b;
	int32_t out[4], mx;
	chk("stream rate = clock / 12 (OPN_FIDELITY_MED)", ym_ref_stream_rate(r), 333333);
	chk("4 outputs", ym_ref_outputs(r), 4);
	ym_ref_get_state(r, &s);
	chk("power-on prescale 6", s.clock_prescale, 6);
	chk("FM every 6th output sample", s.fm_spo, 6);
	chk("SSG noise state 1", s.noise_state, 1);
	// prescaler: 2E only from 6, 2F -> 2, 2D -> 6
	ym_ref_write(r, 0, 0x2f); ym_ref_get_state(r, &s); chk("2F -> prescale 2", s.clock_prescale, 2); chk("prescale 2: FM every 2nd", s.fm_spo, 2);
	ym_ref_write(r, 0, 0x2e); ym_ref_get_state(r, &s); chk("2E ignored unless 6", s.clock_prescale, 2);
	ym_ref_write(r, 0, 0x2d); ym_ref_write(r, 0, 0x2e); ym_ref_get_state(r, &s); chk("2D then 2E -> 3", s.clock_prescale, 3);
	ym_ref_write(r, 0, 0x2d);
	// busy: 32 x prescale chip clocks (half-clock time units: x 2)
	ym_ref_advance(r, 1001);
	ym_ref_write(r, 0, 0x10); ym_ref_write(r, 1, 0x00);
	ym_ref_get_bus(r, &b); chk("busy end = now + 32 x 6 clocks", b.busy_end, 1001 + 2 * 192);
	chk("status busy", ym_ref_read(r, 0) & 0x80, 0x80);
	ym_ref_advance(r, 1001 + 2 * 192);
	chk("not busy at the end", ym_ref_read(r, 0) & 0x80, 0);
	// timer A: (1024 - 0x3FE) x 12 operators x 6 = 2 x 72 clocks; flag only with enable bit 2; IRQ
	ym_ref_write(r, 0, 0x24); ym_ref_write(r, 1, 0xff);
	ym_ref_write(r, 0, 0x25); ym_ref_write(r, 1, 0x02);
	ym_ref_write(r, 0, 0x27); ym_ref_write(r, 1, 0x05);
	ym_ref_get_bus(r, &b); chk("timer A armed", b.tmr_en[0], 1); chk("timer A expiry", b.tmr_exp[0] - 1001 - 2 * 192, 2 * 144);
	ym_ref_advance(r, b.tmr_exp[0]);
	chk("timer A flag", ym_ref_read(r, 0) & 3, 1);
	ym_ref_get_bus(r, &b); chk("IRQ asserted", b.irq_line, 1);
	ym_ref_write(r, 0, 0x27); ym_ref_write(r, 1, 0x10);
	chk("flag reset by 27 bit 4", ym_ref_read(r, 0) & 3, 0);
	ym_ref_get_bus(r, &b); chk("IRQ released", b.irq_line, 0); chk("timer A stopped (load bit 0)", b.tmr_en[0], 0);
	// SSG registers read back in full; ports: input -> pins, output -> callback
	ym_ref_write(r, 0, 0x01); ym_ref_write(r, 1, 0xff);
	chk("SSG register 1 reads back 8 bits", ym_ref_read(r, 1), 0xff);
	ym_ref_set_port_in(0, 0x5a);
	ym_ref_write(r, 0, 0x0e);
	chk("port A input read", ym_ref_read(r, 1), 0x5a);
	ym_ref_write(r, 0, 0x07); ym_ref_write(r, 1, 0x40);
	ym_ref_write(r, 0, 0x0e); ym_ref_write(r, 1, 0x33);
	ym_ref_get_bus(r, &b); chk("port A write callback", b.port[0], 0x33); chk("port A calls", b.port_calls[0], 1);
	chk("port A output reads the register", ym_ref_read(r, 1), 0x33);
	ym_ref_write(r, 0, 0x30);
	chk("data read above 0x0F = 0", ym_ref_read(r, 1), 0);
	// SSG fixed volume 15 on channel A, tone and noise off: amplitude 31 = 16382 after the averaging settles
	ym_ref_write(r, 0, 0x07); ym_ref_write(r, 1, 0x3f);
	ym_ref_write(r, 0, 0x08); ym_ref_write(r, 1, 0x0f);
	for (int i = 0; i < 8; i++) ym_ref_sample(r, out, &mx);
	chk("SSG A fixed 15 -> 16382", out[0], 16382);
	chk("SSG B silent", out[1], 0);
	chk("divisor 32768", mx, 32768);
	// key on: channel 0 operator 1 (offset 0) attacks; FM is computed on the next FM sample
	ym_ref_write(r, 0, 0x50); ym_ref_write(r, 1, 0x1f);
	ym_ref_write(r, 0, 0x28); ym_ref_write(r, 1, 0x10);
	ym_ref_get_state(r, &s); chk("key-on source set", s.live[0] & 1, 1);
	for (int i = 0; i < 6; i++) ym_ref_sample(r, out, &mx);
	ym_ref_get_state(r, &s);
	chk("operator 0 key on", s.key[0], 1);
	chk("attack rate 62+: attenuation 0 at once, decay after the envelope clock", s.att[0] == 0 && s.egst[0] >= 1, 1);
	chk("other operators still off", s.key[6], 0);
	ym_ref_destroy(r);
	printf("ref_selftest ym2203: %d / %d checks pass\n", checks - fails, checks);
	return fails ? 1 : 0;
}
