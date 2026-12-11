// ref_selftest.cpp — via_ref.h (the MAME transcription) against values derived by hand from MAME 6522via.cpp.
// g++ only. Every expected number below was worked out from MAME's source text (timer delays, closed forms,
// side effects), not from running the reference. usage: ref_selftest  (exit 1 on any failure)
#include "via_ref.h"
#include <cstdio>
#include <vector>

static int checks = 0, fails = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef via6522_ref::Pins Pins;
enum { RD = 1, WR = 2 };

struct Sim {
	via6522_ref r;
	Pins p;
	Sim() { r.now = 0; r.power_on(p); }
	// one phi2 cycle; returns the read value (or -1)
	int cyc(int op = 0, int rs = 0, int d = 0, bool res = false) {
		r.begin_cycle();
		u8 pk = r.peek(rs);
		int v = r.end_cycle(res, op != 0, op == RD, rs, u8(d), p);
		if (op == RD && v != pk) { fails++; printf("FAIL: read %d != peek %d at cycle %lld\n", v, pk, (long long)r.now); }
		return v;
	}
	int rd(int rs) { return cyc(RD, rs); }
	void wr(int rs, int d) { cyc(WR, rs, d); }
	void idle(int n = 1) { while (n--) cyc(); }
	// value a read at the next cycle would return (no side effects)
	int pk(int rs) { via6522_ref c = r; c.begin_cycle(); return c.peek(rs); }
	long long now() const { return (long long)r.now; }
};

static void power_on()
{
	Sim s;
	CHECK(s.r.read_pa() == 0xff && s.r.read_pb() == 0xff, "port outputs FF after power-on");
	CHECK(s.r.m_out_ca2 == 1 && s.r.m_out_cb1 == 1 && s.r.m_out_cb2 == 1 && s.r.cb_irq == 0, "CA2/CB1/CB2 high, IRQ off");
	// T1: m_time1 = 0, m_t1_value = 0, latch B5F3 -> 0, FFFF, B5F3, B5F2, B5F1
	CHECK(s.rd(4) == 0x00, "T1CL cycle 1 = 00");
	CHECK(s.rd(5) == 0xff, "T1CH cycle 2 = FF (FFFF)");
	CHECK(s.rd(4) == 0xf3, "T1CL cycle 3 = F3 (reload B5F3)");
	CHECK(s.rd(5) == 0xb5, "T1CH cycle 4 = B5 (B5F2)");
	CHECK(s.rd(4) == 0xf1, "T1CL cycle 5 = F1");
	// T2 inactive, ACR 0: free form FFFF - (t - 0)
	CHECK(s.rd(8) == 0xf9, "T2CL cycle 6 = F9 (FFF9)");
	CHECK(s.rd(9) == 0xff, "T2CH cycle 7 = FF");
	CHECK(s.rd(13) == 0x00, "IFR 00");
	CHECK(s.rd(14) == 0x80, "IER reads 80");
	CHECK(s.rd(6) == 0xf3 && s.rd(7) == 0xb5, "T1 latch F3 / B5 (device_start)");
	CHECK(s.rd(11) == 0 && s.rd(12) == 0 && s.rd(10) == 0 && s.rd(3) == 0 && s.rd(2) == 0, "ACR PCR SR DDRA DDRB 0");
}

static void t1_one_shot()
{
	Sim s;
	s.wr(14, 0xc0);                // c1 IER: T1
	s.wr(6, 3);                    // c2 T1LL = 3
	s.wr(5, 0);                    // c3 T1CH: L = 3, tick at c3 + 5 = c8
	CHECK(s.rd(4) == 3, "c4 T1 = 3");
	CHECK(s.rd(4) == 2, "c5 T1 = 2");
	CHECK(s.rd(4) == 1, "c6 T1 = 1");
	CHECK(s.rd(4) == 0, "c7 T1 = 0");
	CHECK(s.r.cb_irq == 0, "no IRQ before c8");
	CHECK(s.rd(13) == 0xc0, "c8 IFR = C0 (T1 fired before the read)");
	CHECK(s.r.cb_irq == 1, "IRQ after c8");
	CHECK(s.rd(5) == 0x00, "c9 T1CH = 00 (reload 0003)");
	CHECK(s.rd(4) == 2, "c10 T1CL = 02, clears T1");
	CHECK(s.r.cb_irq == 0 && s.pk(13) == 0x00, "IRQ off after the T1CL read");
	s.idle(2);                     // c11, c12
	CHECK(s.pk(4) == 0xff, "c13 T1 = FFFF (one-shot keeps reloading)");
	s.idle(1);                     // c13: no second tick in one-shot mode
	CHECK(s.pk(13) == 0x00 && s.pk(4) == 3, "c14: no IFR, T1 = 3");
}

static void t1_free_run_pb7()
{
	Sim s;
	s.wr(11, 0xc0);                // c1 ACR: continuous + PB7
	s.wr(6, 2);                    // c2 T1LL = 2
	CHECK(s.r.read_pb() == 0xff, "PB7 = t1_pb7 = 1 after reset");
	s.wr(5, 0);                    // c3 T1CH: PB7 low; ticks at c7, c11, c15
	const int exp[] = {0x7f, 0x7f, 0x7f, 0x7f, 0xff, 0xff, 0xff, 0xff, 0x7f, 0x7f, 0x7f, 0x7f, 0xff};   // after c3..c15
	CHECK(s.r.read_pb() == exp[0], "PB after c3");
	for (int c = 4; c <= 15; c++) { s.idle(); CHECK(s.r.read_pb() == exp[c - 3], "PB after c%d = %02x (got %02x)", c, exp[c - 3], s.r.read_pb()); }
	CHECK((s.pk(13) & 0x40) == 0x40, "T1 flag set");
	CHECK(s.rd(0) == 0xff, "c16 IRB: PB7 from T1 (high since c15)");
	// latch 0: a tick every 2 cycles
	Sim z;
	z.wr(11, 0xc0); z.wr(6, 0); z.wr(5, 0);  // c3: ticks c5, c7, c9
	int pb7[7];
	for (int c = 4; c <= 10; c++) { z.idle(); pb7[c - 4] = z.r.read_pb() >> 7; }
	CHECK(pb7[0] == 0 && pb7[1] == 1 && pb7[2] == 1 && pb7[3] == 0 && pb7[4] == 0 && pb7[5] == 1 && pb7[6] == 1,
	      "latch 0: PB7 toggles every 2 cycles (%d%d%d%d%d%d%d)", pb7[0], pb7[1], pb7[2], pb7[3], pb7[4], pb7[5], pb7[6]);
}

static void t1_latch_writes()
{
	// a latch write re-anchors: the count goes on, the new latch applies from the next reload
	Sim s;
	s.wr(6, 5); s.wr(5, 0);        // c2: L = 5 -> c3: 5, c4: 4, ...
	s.idle(1);                     // c3
	s.wr(6, 9);                    // c4 T1LL = 9 (counter 4 now)
	CHECK(s.rd(4) == 3, "c5 = 3 after the latch write");
	CHECK(s.rd(4) == 2 && s.rd(4) == 1 && s.rd(4) == 0, "c6..c8 = 2 1 0");
	CHECK(s.rd(5) == 0xff, "c9 = FFFF");
	CHECK(s.rd(4) == 9, "c10 = new latch 9");
	// latch FFFF: m_t1_value = 0xffff reads as -1, so the count starts one cycle late (FFFF, FFFF, FFFE)
	Sim q;
	q.wr(6, 0xff); q.wr(5, 0xff);  // c2
	CHECK(q.rd(4) == 0xff, "L=FFFF c3 low = FF");
	CHECK(q.rd(5) == 0xff, "L=FFFF c4 high = FF (FFFF again)");
	CHECK(q.rd(4) == 0xfe, "L=FFFF c5 low = FE");
	CHECK(q.r.m_t1.expire() == 2 + 0xffff + 2, "L=FFFF tick at c2 + 0x10001");
}

static void t2_one_shot()
{
	Sim s;
	s.wr(14, 0xa0);                // c1 IER T2
	s.wr(8, 5);                    // c2 T2LL
	s.wr(9, 0);                    // c3 T2CH: tick at c3 + 7 = c10
	for (int c = 4; c <= 9; c++) CHECK(s.rd(8) == 9 - c, "c%d T2 = %d", c, 9 - c);
	CHECK(s.rd(13) == 0xa0, "c10 IFR = A0");
	CHECK(s.rd(8) == 0xfe, "c11 T2CL = FE (free from FFFF at c10)");
	CHECK(s.rd(9) == 0xff, "c12 T2CH = FF");
	CHECK(s.pk(13) == 0x00, "T2CL read cleared T2");
}

static void t2_pb6()
{
	Sim s;
	s.wr(11, 0x20);                // c1 PB6 count
	s.wr(8, 2);                    // c2
	s.wr(9, 0);                    // c3 T2CH: counter 0002, active
	s.wr(14, 0xa0);                // c4
	s.p.pb = 0xbf; s.idle();       // c5 falling: 0001
	s.p.pb = 0xff; s.idle();       // c6
	CHECK(s.pk(8) == 1, "PB6 count 1");
	s.p.pb = 0xbf; s.idle();       // c7: 0000
	s.p.pb = 0xff; s.idle();
	CHECK(s.pk(13) == 0x00 && s.pk(8) == 0, "count 0, no IRQ yet");
	s.p.pb = 0xbf; s.idle();       // c9: FFFF + IRQ
	CHECK(s.pk(13) == 0xa0 && s.r.cb_irq == 1, "underflow IRQ");
	s.p.pb = 0xff;
	CHECK(s.rd(9) == 0xff, "T2CH = FF");
	CHECK(s.rd(8) == 0xff, "T2CL = FF, clears T2");
	s.p.pb = 0xbf; s.idle();       // FFFE, no IRQ (one per T2CH write)
	s.p.pb = 0xff; s.idle();
	CHECK(s.pk(13) == 0x00 && s.pk(8) == 0xfe, "second underflow pass: FFFE, no IRQ");
}

static void t2_8bit_and_rule1()
{
	// ACR 04 (SI under T2): T2 is 8-bit. T2LL 2, T2CH 1 at c3: 0102, 0101, 0100, 00FF, 0002, 0001, 0000, FFFF ...
	const int seq[] = {0x0102, 0x0101, 0x0100, 0x00ff, 0x0002, 0x0001, 0x0000, 0xffff, 0xff02, 0xff01, 0xff00, 0xfeff};
	{
		Sim s;
		s.wr(11, 0x04); s.wr(8, 2); s.wr(9, 1);   // c3
		CHECK(s.r.m_t2.expire() == 3 + 2 + 1 * 4 + 2, "8-bit T2 tick at c3 + lo + hi * (LL + 2) + 2 = c11");
		for (int c = 4; c <= 15; c++) {
			int v = s.pk(8) | (s.pk(9) << 8);
			CHECK(v == seq[c - 4], "8-bit c%d = %04x (got %04x)", c, seq[c - 4], v);
			s.idle();
		}
		CHECK((s.pk(13) & 0x20) == 0x20, "T2 flag set at c11");
	}
	{
		// RULE-1: T2LL = 5 written at c8 (counter 0002): 0001, 0000, FFFF, FF05, FF04 (MAME's unmodified form: 0004 at c9)
		Sim s;
		s.wr(11, 0x04); s.wr(8, 2); s.wr(9, 1);   // c3
		s.idle(4);                                // c4..c7
		s.wr(8, 5);                               // c8
		const int r1[] = {0x0001, 0x0000, 0xffff, 0xff05, 0xff04};
		for (int c = 9; c <= 13; c++) {
			int v = s.pk(8) | (s.pk(9) << 8);
			CHECK(v == r1[c - 9], "RULE-1 c%d = %04x (got %04x)", c, r1[c - 9], v);
			s.idle();
		}
		CHECK(s.r.counter2_8bit(s.r.mame_t2_start, s.r.mame_t2_load) != (s.pk(8) | (s.pk(9) << 8)), "pure MAME form differs");
	}
	{
		// RULE-1 in the $ff-after-underflow state: T2LL = 5 at c11 (counter FFFF): FF05, FF04
		Sim s;
		s.wr(11, 0x04); s.wr(8, 2); s.wr(9, 1);
		s.idle(7);                                // c4..c10
		s.wr(8, 5);                               // c11
		CHECK((s.pk(8) | (s.pk(9) << 8)) == 0xff05, "RULE-1 uf: c12 = FF05");
		s.idle();
		CHECK((s.pk(8) | (s.pk(9) << 8)) == 0xff04, "RULE-1 uf: c13 = FF04");
	}
}

static void sr_o2_out()
{
	Sim s;
	s.wr(11, 0x18);                // c1 SO under O2 (shift timer stays idle)
	s.wr(10, 0xa5);                // c2 SR: timer +2 -> c4
	CHECK(s.r.m_shift_timer.expire() == 4, "first O2 tick at c4");
	const int cb2[] = {1, 0, 1, 0, 0, 1, 0, 1};
	for (int c = 3; c <= 20; c++) {
		s.idle();
		int want_cb1 = (c >= 4 && c <= 18 && (c % 2 == 0)) ? 0 : 1;
		CHECK(s.r.m_out_cb1 == want_cb1, "O2 out: CB1 after c%d = %d", c, want_cb1);
		if (c >= 4 && c <= 18 && c % 2 == 0) CHECK(s.r.m_out_cb2 == cb2[(c - 4) / 2], "O2 out: CB2 bit after c%d", c);
		if (c == 18) CHECK((s.r.m_ifr & 0x04) == 0, "no SR IRQ at the 8th falling edge");
	}
	CHECK(s.pk(13) == 0x04, "SR IRQ on the last rising edge (c19)");
	CHECK(s.r.m_shift_timer.is_never() && s.rd(10) == 0xa5, "stopped, SR rotated back to A5");
}

static void sr_o2_in()
{
	Sim s;
	s.wr(11, 0x08);                // c1 SI under O2: CB2 output parked high
	CHECK(s.r.m_out_cb2 == 1, "SI mode: CB2 out = 1");
	s.rd(10);                      // c2 SR read: done (from reset) -> restart, timer +2 -> c4
	const int bits = 0x3c;
	for (int c = 3; c <= 20; c++) {
		// the rising edges (c5, c7, ..., c19) sample m_in_cb2, set by the previous cycle's pins
		int k = (c + 1 - 5) / 2;                 // shift index of the edge at c+1
		s.p.cb2 = ((c + 1) % 2 == 1 && k >= 0 && k < 8) ? (bits >> (7 - k)) & 1 : 0;
		s.idle();
		if (c == 19) CHECK((s.r.m_ifr & 0x04) == 0 && (s.pk(13) & 0x04), "SR flag at c20, not c19 (one cycle after the 8th shift, MAME 2-edge delay)");
	}
	CHECK(s.rd(10) == bits, "shifted in 3C (got %02x)", s.r.m_sr);
}

static void sr_t2_out()
{
	Sim s;
	s.wr(8, 1);                    // c1 T2LL = 1 -> shift period 3
	s.wr(9, 0);                    // c2 T2CH: tick c5; counter 1 at c3
	s.wr(11, 0x14);                // c3 SO under T2: counter2 = 1 -> first CB1 edge at c3 + 1 + 3 = c7
	CHECK(s.r.m_shift_timer.expire() == 7, "first T2 shift edge at c7");
	s.wr(10, 0x80);                // c4
	int shifts = 0;
	for (int c = 5; c <= 56; c++) {
		s.idle();
		bool fall = c >= 7 && (c - 7) % 6 == 0 && c <= 49;
		if (fall) { CHECK(s.r.m_out_cb1 == 0 && s.r.m_out_cb2 == (shifts == 0 ? 1 : 0), "T2 out: shift %d at c%d", shifts, c); shifts++; }
		if (c == 51) CHECK((s.r.m_ifr & 0x7f) == 0x20, "after c51: only the T2 flag");
	}
	CHECK(shifts == 8 && (s.pk(13) & 0x04), "8 shifts, SR flag at c52");
	CHECK(!s.r.m_shift_timer.is_never(), "T2 shift timer keeps running after done");
}

static void sr_ext_and_disabled()
{
	// mode 0 (disabled): CB1 rising edges still shift CB2 in (MAME)
	Sim s;
	s.wr(10, 0x00);                // c1
	s.p.cb2 = 1;
	s.p.cb1 = 1; s.idle();         // rising: 01
	s.p.cb1 = 0; s.idle();         // falling: nothing (CB1 flag, PCR 0 = negative edge)
	s.p.cb1 = 1; s.idle();         // 03
	CHECK(s.rd(10) == 0x03, "mode 0: CB1 rising edges shift in (got %02x)", s.r.m_sr);
	CHECK((s.pk(13) & 0x14) == 0x10, "mode 0: CB1 flag only, no SR flag");
	// mode 7 (SO under CB1): falling edges shift out, IRQ on the 8th
	Sim e;
	e.wr(11, 0x1c); e.wr(10, 0x81);
	for (int k = 0; k < 8; k++) {
		e.p.cb1 = 1; e.idle();
		e.p.cb1 = 0; e.idle();
		CHECK(e.r.m_out_cb2 == ((0x81 >> (7 - k)) & 1), "mode 7 shift %d", k);
		CHECK(((e.pk(13) & 0x04) != 0) == (k == 7), "mode 7 SR flag only after the 8th falling edge (k %d)", k);
	}
	// mode 3 (SI under CB1): rising edges shift in, IRQ immediately on the 8th
	Sim i;
	i.wr(11, 0x0c); i.rd(10);
	for (int k = 0; k < 8; k++) {
		i.p.cb2 = (0xc5 >> (7 - k)) & 1;
		i.p.cb1 = 1; i.idle();
		CHECK(((i.pk(13) & 0x04) != 0) == (k == 7), "mode 3 SR flag at once on the 8th rising edge (k %d)", k);
		i.p.cb1 = 0; i.idle();
	}
	CHECK(i.rd(10) == 0xc5, "mode 3 shifted in C5 (got %02x)", i.r.m_sr);
}

static void ca2_cb2_outputs()
{
	Sim s;
	s.wr(12, 0x0a);                // c1 CA2 pulse
	s.wr(1, 0x12);                 // c2 ORA write: CA2 low, back high at c3
	CHECK(s.r.m_out_ca2 == 0, "CA2 pulse low after c2");
	s.idle();
	CHECK(s.r.m_out_ca2 == 1, "CA2 high after c3");
	s.rd(1);
	CHECK(s.r.m_out_ca2 == 0, "ORA read pulses too");
	s.idle();
	CHECK(s.r.m_out_ca2 == 1, "high again");
	s.wr(15, 0x34);
	CHECK(s.r.m_out_ca2 == 1, "ORA no-handshake write: no pulse");

	Sim b;                         // CB2 pulse: MAME's CB2 timer has an empty delegate, CB2 stays low until CB1
	b.wr(12, 0xa0);
	b.wr(0, 0x01);
	b.idle(3);
	CHECK(b.r.m_out_cb2 == 0, "CB2 'pulse' stays low (MAME)");
	b.p.cb1 = 1; b.idle();
	CHECK(b.r.m_out_cb2 == 0, "CB1 rising, negative-edge PCR: still low");
	b.p.cb1 = 0; b.idle();
	CHECK(b.r.m_out_cb2 == 1 && (b.pk(13) & 0x10), "CB1 falling (active): CB2 high, CB1 flag");

	Sim h;                         // CA2 handshake
	h.wr(12, 0x08);
	h.rd(1);
	CHECK(h.r.m_out_ca2 == 0, "CA2 handshake low after ORA read");
	h.idle(2);
	CHECK(h.r.m_out_ca2 == 0, "stays low");
	h.p.ca1 = 1; h.idle();
	CHECK(h.r.m_out_ca2 == 0, "CA1 rising (inactive edge): low");
	h.p.ca1 = 0; h.idle();
	CHECK(h.r.m_out_ca2 == 1 && h.pk(13) == 0x02, "CA1 falling: CA2 high, CA1 flag");
	h.rd(1);
	CHECK(h.r.m_out_ca2 == 0 && h.pk(13) == 0x00, "ORA read: CA1 flag cleared, CA2 low");

	Sim f;                         // fixed outputs
	f.wr(12, 0xcc);
	CHECK(f.r.m_out_ca2 == 0 && f.r.m_out_cb2 == 0, "PCR CC: CA2 CB2 low");
	f.wr(12, 0xee);
	CHECK(f.r.m_out_ca2 == 1 && f.r.m_out_cb2 == 1, "PCR EE: CA2 CB2 high");
}

static void irq_logic()
{
	Sim s;
	s.wr(14, 0x82);                // CA1 enabled
	s.p.ca1 = 1; s.idle();
	s.p.ca1 = 0; s.idle();
	CHECK(s.r.cb_irq == 1 && s.rd(13) == 0x82, "CA1 IRQ, IFR 82");
	s.wr(13, 0x02);
	CHECK(s.r.cb_irq == 0 && s.pk(13) == 0x00, "IFR write clears");
	CHECK(s.rd(14) == 0x82, "IER reads 82");
	s.wr(14, 0x02);
	CHECK(s.rd(14) == 0x80, "IER bit cleared");
	s.p.ca1 = 1; s.idle();
	s.p.ca1 = 0; s.idle();
	CHECK(s.r.cb_irq == 0 && s.pk(13) == 0x02, "flag without IRQ when disabled");
	s.wr(14, 0x82);
	CHECK(s.r.cb_irq == 1 && s.pk(13) == 0x82, "enabling a set flag raises IRQ");
	// CA2 independent interrupt: an ORA read keeps the CA2 flag
	Sim c;
	c.wr(12, 0x02);
	c.p.ca2 = 1; c.idle();
	c.p.ca2 = 0; c.idle();
	CHECK(c.pk(13) == 0x01, "CA2 negative edge flag");
	c.rd(1);
	CHECK(c.pk(13) == 0x01, "independent: ORA read keeps CA2 flag");
	c.wr(12, 0x00);
	c.rd(1);
	CHECK(c.pk(13) == 0x00, "non-independent: ORA read clears CA2 flag");
	// positive-edge CA2 / CB2 inputs
	Sim p;
	p.wr(12, 0x44);
	p.p.ca2 = 1; p.p.cb2 = 1; p.idle();
	CHECK(p.pk(13) == 0x09, "CA2 + CB2 positive edges");
}

static void latching()
{
	Sim s;
	s.wr(11, 0x01);
	s.p.pa = 0x55; s.idle();
	s.p.ca1 = 1; s.idle();
	s.p.ca1 = 0; s.idle();         // active edge: latch 55
	s.p.pa = 0xaa; s.idle();
	CHECK(s.rd(1) == 0x55, "IRA latched 55");
	CHECK(s.rd(15) == 0x55, "IRA no-handshake latched 55");
	s.wr(11, 0x00);
	CHECK(s.rd(1) == 0xaa, "latch off: live AA");
	s.wr(11, 0x01);                // enabling latches the current input
	s.p.pa = 0x0f; s.idle();
	CHECK(s.rd(1) == 0xaa, "enable captured AA");
	s.wr(11, 0x00);
	s.wr(3, 0xf0);
	s.wr(1, 0x30);
	CHECK(s.r.read_pa() == 0x3f, "PA out = (ORA & DDRA) | ~DDRA = 3F");
	CHECK(s.rd(1) == 0x0f, "PA read: output bits AND the pins (in 0F) = 0F");
	s.p.pa = 0xff; s.idle();
	CHECK(s.rd(1) == 0x3f, "PA read with pins high = 3F");
	// port B: output bits read ORB
	Sim b;
	b.wr(2, 0x0f);
	b.p.pb = 0xa0;
	b.wr(0, 0x05);
	CHECK(b.rd(0) == 0xa5, "IRB = pins for inputs, ORB for outputs");
	CHECK(b.r.read_pb() == 0xf5, "PB out = F5");
	// CB1 latch includes PB7 from T1 (ACR 0x82)
	Sim l;
	l.wr(11, 0x82);
	l.wr(6, 0x50); l.wr(5, 0x00);  // T1CH: PB7 low
	l.p.cb1 = 1; l.idle();
	l.p.cb1 = 0; l.idle();         // latch: pins FF, PB7 = 0 -> 7F
	CHECK(l.rd(0) == 0x7f, "CB1 latch with PB7 = 0 (got %02x)", l.r.m_latch_b);
}

static void device_reset_pin()
{
	Sim s;
	s.wr(14, 0xff); s.wr(12, 0xcc); s.wr(11, 0xdc); s.wr(6, 0x10); s.wr(5, 0x00);
	s.p.ca1 = 1; s.idle(); s.p.ca1 = 0; s.idle();
	CHECK(s.r.cb_irq == 1, "IRQ before RES");
	int t1_before = s.pk(4);
	s.cyc(0, 0, 0, true);          // RES
	CHECK(s.r.cb_irq == 0 && s.pk(13) == 0 && s.pk(14) == 0x80 && s.pk(11) == 0 && s.pk(12) == 0, "RES clears IFR IER ACR PCR");
	CHECK(s.r.m_out_ca2 == 1 && s.r.m_out_cb1 == 1 && s.r.m_out_cb2 == 1 && s.r.read_pb() == 0xff, "RES: outputs high");
	CHECK(s.r.m_t1.is_never() && s.r.m_shift_timer.is_never(), "RES stops the timers");
	CHECK(s.pk(4) == ((t1_before - 1) & 0xff) && s.pk(6) == 0x10, "RES leaves the T1 count running and the latch");
}

int main()
{
	power_on();
	t1_one_shot();
	t1_free_run_pb7();
	t1_latch_writes();
	t2_one_shot();
	t2_pb6();
	t2_8bit_and_rule1();
	sr_o2_out();
	sr_o2_in();
	sr_t2_out();
	sr_ext_and_disabled();
	ca2_cb2_outputs();
	irq_logic();
	latching();
	device_reset_pin();
	printf("ref_selftest: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
