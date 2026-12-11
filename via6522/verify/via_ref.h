// via_ref.h — C++ reference for the via6522 lockstep bench: MAME src/devices/machine/6522via.cpp / .h
// (license:BSD-3-Clause, copyright-holders: Peter Trauner, Mathis Rosenhauer), MAME 0.289 source,
// md5 6522via.cpp 434aa9109fc52be3c2b19071c00be138, 6522via.h 608c6a4875b0d59b8a82b1b76cb36108.
//
// Line-for-line transcription of the device (device_start, device_reset, output_irq, set_int, clear_int,
// shift_blocked, shift_clock_level, shift_out, shift_in, the five timer callbacks, input_pa / output_pa / read_pa,
// input_pb / output_pb / read_pb, get_counter1_value, reanchor_counter1, t2_underflow_delay, get_counter2_value,
// counter2_decrement, read, write, write_pa / write_pb / write_ca1 / write_ca2 / write_cb1 / write_cb2). MAME's member
// names, macros and control flow. Only the time base is replaced, mechanically:
//   machine().time()                    -> now (integer phi2 cycles)
//   clocks_to_attotime(n)               -> n
//   clocks_since(t)                     -> now - t (MAME's clocks_since() exists to make exactly this integer exact)
//   attotime_to_clocks(timer->remaining()) -> expire - now
//   emu_timer::adjust(n) / adjust(never) -> expire = now + n / NEVER; a one-shot timer reads NEVER after it fires,
//                                          unless its callback re-adjusted it (MAME execute_timers / schedule_next_period)
//   the scheduler                        -> execute_timers(): every timer due at `now` fires, in MAME's list order
//                                          (expire, then adjust order), before the cycle's bus access.
// That order is MAME's for a 6502 at the VIA clock (System 1): a VIA write that arms a timer aborts the timeslice and
// MAME's 6502 stops right after that access (m6502make.py: icount-- / if (icount <= 0) return after every access),
// so the CPU never runs past a timer expiry. The "hold at 0 until the tick" branches of get_counter1_value /
// get_counter2_value / reanchor_counter1 serve CPUs that do overshoot; here they are unreachable (counted, must be 0).
// Handlers: the read handlers are unset (pins come in through write_pa / write_pb, MAME's "real 6522" path); the
// write handlers record their last value (the bench checks they always equal read_pa() / read_pb() / m_out_*).
//
// RULE-1 (the one change to MAME, marked where it is): a T2CL (T2 latch low) write re-anchors the 8-bit-mode T2
// closed form, as MAME's own reanchor_counter1() does for T1 latch writes. MAME's get_counter2_value() in the
// shift-register T2 modes is a closed form over the time since the last T2CH write that uses the CURRENT T2LL for
// the whole history, so a T2LL write re-derives every past reload with the new latch (its comment states the intent:
// "the low byte reloads from T2LL via $ff"). Hardware cannot re-derive that without a divider; with RULE-1 the new
// latch applies from the next reload. pure_mame_t2_differs counts reads where MAME's unmodified form would differ.
//
// The one integer reading of a MAME expression whose attotime arithmetic is not integer: ACR write leaving PB6
// mode with T2 inactive and the counter at 0xFFFF computes clocks_to_attotime(0xfffe - 0xffff) = clocks_to_attotime
// (u64)-1; MAME's result then depends on the clock (offset 0x0BC6 at 1.789772 MHz; exact at 1 / 2 / 8 MHz). The
// reference takes the integer reading (m_time2 = now + 1), which is MAME's result whenever the clock period is exact.
//
// Bench order per phi2 cycle (cycle()): timers due now, bus access, pins (pa, pb, ca2, cb2, ca1, cb1), then
// device_reset if the RES input is high (the bus is ignored while RES is high). Power-on (power_on()): device_start
// + device_reset, and the pin trackers m_in_* take the pins' current levels (a driver passing its initial levels).
#pragma once
#include <cstdint>
#include <climits>
#include <cstdio>
#include <cstdlib>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int64_t s64;
typedef uint32_t offs_t;

/* Macros for PCR */
#define CA1_LOW_TO_HIGH(c)      (c & 0x01)
#define CA1_HIGH_TO_LOW(c)      (!(c & 0x01))

#define CB1_LOW_TO_HIGH(c)      (c & 0x10)
#define CB1_HIGH_TO_LOW(c)      (!(c & 0x10))

#define CA2_INPUT(c)            (!(c & 0x08))
#define CA2_LOW_TO_HIGH(c)      ((c & 0x0c) == 0x04)
#define CA2_HIGH_TO_LOW(c)      ((c & 0x0c) == 0x00)
#define CA2_IND_IRQ(c)          ((c & 0x0a) == 0x02)

#define CA2_OUTPUT(c)           (c & 0x08)
#define CA2_AUTO_HS(c)          ((c & 0x0c) == 0x08)
#define CA2_HS_OUTPUT(c)        ((c & 0x0e) == 0x08)
#define CA2_PULSE_OUTPUT(c)     ((c & 0x0e) == 0x0a)
#define CA2_FIX_OUTPUT(c)       ((c & 0x0c) == 0x0c)
#define CA2_OUTPUT_LEVEL(c)     ((c & 0x02) >> 1)

#define CB2_INPUT(c)            (!(c & 0x80))
#define CB2_LOW_TO_HIGH(c)      ((c & 0xc0) == 0x40)
#define CB2_HIGH_TO_LOW(c)      ((c & 0xc0) == 0x00)
#define CB2_IND_IRQ(c)          ((c & 0xa0) == 0x20)

#define CB2_OUTPUT(c)           (c & 0x80)
#define CB2_AUTO_HS(c)          ((c & 0xc0) == 0x80)
#define CB2_HS_OUTPUT(c)        ((c & 0xe0) == 0x80)
#define CB2_PULSE_OUTPUT(c)     ((c & 0xe0) == 0xa0)
#define CB2_FIX_OUTPUT(c)       ((c & 0xc0) == 0xc0)
#define CB2_OUTPUT_LEVEL(c)     ((c & 0x20) >> 5)

/* Macros for ACR */
#define PA_LATCH_ENABLE(c)      (c & 0x01)
#define PB_LATCH_ENABLE(c)      (c & 0x02)

#define SR_DISABLED(c)          (!(c & 0x1c))
#define SI_T2_CONTROL(c)        ((c & 0x1c) == 0x04)
#define SI_O2_CONTROL(c)        ((c & 0x1c) == 0x08)
#define SI_EXT_CONTROL(c)       ((c & 0x1c) == 0x0c)
#define SO_T2_RATE(c)           ((c & 0x1c) == 0x10)
#define SO_T2_CONTROL(c)        ((c & 0x1c) == 0x14)
#define SO_O2_CONTROL(c)        ((c & 0x1c) == 0x18)
#define SO_EXT_CONTROL(c)       ((c & 0x1c) == 0x1c)

#define T1_SET_PB7(c)           (c & 0x80)
#define T1_CONTINUOUS(c)        (c & 0x40)
#define T2_COUNT_PB6(c)         (c & 0x20)

/* Interrupt flags */
#define INT_CA2 0x01
#define INT_CA1 0x02
#define INT_SR  0x04
#define INT_CB2 0x08
#define INT_CB1 0x10
#define INT_T2  0x20
#define INT_T1  0x40
#define INT_ANY 0x80

#define CLR_PA_INT()    clear_int(INT_CA1 | ((!CA2_IND_IRQ(m_pcr)) ? INT_CA2: 0))
#define CLR_PB_INT()    clear_int(INT_CB1 | ((!CB2_IND_IRQ(m_pcr)) ? INT_CB2: 0))

#define TIMER1_VALUE    (m_t1ll+(m_t1lh<<8))
#define TIMER2_VALUE    (m_t2ll+(m_t2lh<<8))

#define BIT(x, n)       (((x) >> (n)) & 1)

// T2 runs as an 8-bit timer while it clocks the shift register
static constexpr bool t2_shifter_clocked(u8 acr)
{
	return ((acr & 0x0c) == 0x04) || ((acr & 0x1c) == 0x10);
}

struct via6522_ref {
	enum
	{
		VIA_PB = 0, VIA_PA = 1, VIA_DDRB = 2, VIA_DDRA = 3, VIA_T1CL = 4, VIA_T1CH = 5, VIA_T1LL = 6, VIA_T1LH = 7,
		VIA_T2CL = 8, VIA_T2CH = 9, VIA_SR = 10, VIA_ACR = 11, VIA_PCR = 12, VIA_IFR = 13, VIA_IER = 14, VIA_PANH = 15
	};

	// ---------------- time base (bench side) ----------------
	static constexpr s64 NEVER = INT64_MAX;
	struct emu_timer {
		s64 m_expire = NEVER; u64 seq = 0; int id = 0;
		s64 expire() const { return m_expire; }
		bool is_never() const { return m_expire == NEVER; }
	};
	s64 now = 0;
	u64 seqctr = 0;
	bool side_effects_disabled = false;
	void adjust(emu_timer &t, s64 clocks) { t.m_expire = now + clocks; t.seq = ++seqctr; }
	void adjust_never(emu_timer &t) { t.m_expire = NEVER; t.seq = ++seqctr; }
	s64 remaining(const emu_timer &t) const { return (now >= t.m_expire) ? 0 : t.m_expire - now; }
	u64 clocks_since(s64 start) const { return u64(now - start); }

	// ---------------- MAME state ----------------
	int m_in_cb1;
	int m_in_cb2;
	uint8_t m_acr;

	uint8_t m_in_a;
	int m_in_ca1;
	int m_in_ca2;
	uint8_t m_out_a;
	int m_out_ca2;
	uint8_t m_ddr_a;
	uint8_t m_latch_a;

	uint8_t m_in_b;
	uint8_t m_out_b;
	int m_out_cb1;
	int m_out_cb2;
	uint8_t m_ddr_b;
	uint8_t m_latch_b;

	uint8_t m_t1cl;
	uint8_t m_t1ch;
	uint8_t m_t1ll;
	uint8_t m_t1lh;
	uint8_t m_t2cl;
	uint8_t m_t2ch;
	bool m_shift_done;
	uint16_t m_t1_value;
	uint16_t m_t2_start;
	uint8_t m_t2ll;
	uint8_t m_t2lh;

	uint8_t m_sr;
	uint8_t m_pcr;
	uint8_t m_ier;
	uint8_t m_ifr;

	emu_timer m_t1;
	s64 m_time1;
	uint8_t m_t1_active;
	int m_t1_pb7;
	emu_timer m_t2;
	s64 m_time2;
	s64 m_t2_load;
	uint8_t m_t2_active;
	emu_timer m_ca2_timer;
	emu_timer m_cb2_timer;           // allocated with an empty delegate in MAME: firing it does nothing

	emu_timer m_shift_timer;
	emu_timer m_shift_irq_timer;
	uint8_t m_shift_counter;

	// ---------------- handlers (bench side) ----------------
	u8 cb_out_a = 0xff, cb_out_b = 0xff;
	int cb_ca2 = 1, cb_cb1 = 1, cb_cb2 = 1, cb_irq = 0;
	void m_out_a_handler(u8 d) { cb_out_a = d; }
	void m_out_b_handler(u8 d) { cb_out_b = d; }
	void m_ca2_handler(int s) { cb_ca2 = s; }
	void m_cb1_handler(int s) { cb_cb1 = s; }
	void m_cb2_handler(int s) { cb_cb2 = s; }
	void m_irq_handler(int s) { cb_irq = s; }

	// ---------------- bench-side observation (not MAME) ----------------
	u64 unreach_t1_hold = 0, unreach_t1_reanchor = 0, unreach_t2_hold = 0;
	u64 t2_time_future = 0;              // ACR PB6 -> timer, inactive, counter 0xFFFF (the integer-reading case)
	u64 pure_mame_t2_differs = 0;        // RULE-1: reads / ACR uses where MAME's unmodified closed form differs
	u64 rule1_reanchors = 0;
	uint16_t mame_t2_start; s64 mame_t2_load;   // shadow of MAME's closed-form anchor without RULE-1
	int fired_mask = 0;                  // timers fired in the last execute_timers (bit = id)
	u64 shift_tick_rearmed_due_irq = 0;  // shift_in re-arming m_shift_irq_timer while it is due now (order-sensitive)
	u64 obs_shift[8] = {}, obs_srirq[8] = {};   // shifts / SR interrupts by ACR shift mode

	via6522_ref() {
		m_t1.id = 0; m_t2.id = 1; m_ca2_timer.id = 2; m_cb2_timer.id = 3; m_shift_timer.id = 4; m_shift_irq_timer.id = 5;
		constructor();
	}

	void constructor()
	{
		m_in_cb1 = 0; m_in_cb2 = 0; m_acr = 0;
		m_in_a = 0xff; m_in_ca1 = 0; m_in_ca2 = 0; m_in_b = 0xff; m_pcr = 0;
	}

	//-------------------------------------------------
	//  device_start - device-specific startup
	//-------------------------------------------------
	void device_start()
	{
		m_t1ll = 0xf3; /* via at 0x9110 in vic20 show these values */
		m_t1lh = 0xb5; /* ports are not written by kernel! */
		m_t2ll = 0xff; /* taken from vice */
		m_t2lh = 0xff;

		m_time1 = now;
		m_time2 = now;
		m_t2_load = now;

		adjust_never(m_t1); adjust_never(m_t2); adjust_never(m_ca2_timer); adjust_never(m_cb2_timer);
		adjust_never(m_shift_timer); adjust_never(m_shift_irq_timer);       // timer_alloc: not enabled

		// zerofill other
		m_out_a = 0;
		m_out_ca2 = 0;
		m_ddr_a = 0;
		m_latch_a = 0;
		m_out_b = 0;
		m_out_cb1 = 0;
		m_out_cb2 = 0;
		m_ddr_b = 0;
		m_latch_b = 0;

		// TODO: initial counter state unknown, but definitely not zero.
		m_t1cl = 0xff;
		m_t1ch = 0xff;
		m_t2cl = 0xff;
		m_t2ch = 0xff;
		m_shift_done = true;
		m_t1_value = 0;
		m_t2_start = 0xffff;

		m_sr = 0;
		m_pcr = 0;
		m_acr = 0;
		m_ier = 0;
		m_ifr = 0;

		m_t1_active = 0;
		m_t1_pb7 = 0;
		m_t2_active = 0;
		m_shift_counter = 0;

		mame_t2_start = m_t2_start; mame_t2_load = m_t2_load;
	}

	//-------------------------------------------------
	//  device_reset - device-specific reset
	//-------------------------------------------------
	void device_reset()
	{
		m_out_a = 0;
		m_out_ca2 = 1;
		m_ddr_a = 0;
		m_latch_a = 0;

		m_out_b = 0;
		m_out_cb1 = 1;
		m_out_cb2 = 1;
		m_ddr_b = 0;
		m_latch_b = 0;

		m_pcr = 0;
		m_acr = 0;
		m_ier = 0;
		// reset clears IFR and IER and disables interrupting from the chip (SY6522
		// data sheet, RES pin; W65C22S data sheet 3.9): keep only INT_ANY, so that
		// output_irq() releases /IRQ if it was asserted
		m_ifr &= INT_ANY;
		output_irq();

		m_t1_active = 0;
		m_t1_pb7 = 1;
		m_t2_active = 0;
		m_shift_done = true;

		output_pa();
		output_pb();
		m_ca2_handler(m_out_ca2);
		m_cb1_handler(m_out_cb1);
		m_cb2_handler(m_out_cb2);

		adjust_never(m_t1);
		adjust_never(m_t2);
		adjust_never(m_ca2_timer);
		adjust_never(m_cb2_timer);
		adjust_never(m_shift_timer);
		adjust_never(m_shift_irq_timer);
	}

	void output_irq()
	{
		if (m_ier & m_ifr & 0x7f)
		{
			if ((m_ifr & INT_ANY) == 0)
			{
				m_ifr |= INT_ANY;
				m_irq_handler(1);
			}
		}
		else
		{
			if (m_ifr & INT_ANY)
			{
				m_ifr &= ~INT_ANY;
				m_irq_handler(0);
			}
		}
	}

	void set_int(int data)
	{
		if (!(m_ifr & data))
		{
			m_ifr |= data;
			output_irq();
		}
	}

	void clear_int(int data)
	{
		if (m_ifr & data)
		{
			m_ifr &= ~data;
			output_irq();
		}
	}

	bool shift_blocked() const
	{
		return m_shift_done && !(SO_T2_RATE(m_acr) || SI_EXT_CONTROL(m_acr) || SO_EXT_CONTROL(m_acr));
	}

	bool shift_clock_level() const
	{
		return (SI_EXT_CONTROL(m_acr) || SO_EXT_CONTROL(m_acr) || SR_DISABLED(m_acr)) ? bool(m_in_cb1) : bool(m_out_cb1);
	}

	void shift_out()
	{
		// Only shift out msb on falling edge
		if (!shift_clock_level())
		{
			obs_shift[(m_acr >> 2) & 7]++;                                       // bench
			m_out_cb2 = (m_sr >> 7) & 1;
			m_sr =  (m_sr << 1) | m_out_cb2;
			m_shift_counter = (m_shift_counter - 1) & 7;

			m_cb2_handler(m_out_cb2);

			if (m_shift_counter == 0 && SO_EXT_CONTROL(m_acr))
			{
				m_shift_done = true;
				obs_srirq[7]++;                                                  // bench
				set_int(INT_SR); // IRQ on last falling edge for external clock (mode 7)
			}
		}
		else // Check for INT condition, eg the last and raising edge of the 15-0 falling/raising edges
		{
			if (!SO_T2_RATE(m_acr)) // The T2 continuous shifter doesn't do interrupts (mode 4)
			{
				if (m_shift_counter == 0 && (SO_O2_CONTROL(m_acr) || SO_T2_CONTROL(m_acr)))
				{
					m_shift_done = true;
					obs_srirq[(m_acr >> 2) & 7]++;                                   // bench
					set_int(INT_SR); // IRQ on last raising edge for internal clock (mode 5-6)
				}
			}
		}
	}

	void shift_in()
	{
		// Only shift in data on raising edge
		if (shift_clock_level())
		{
			obs_shift[(m_acr >> 2) & 7]++;                                       // bench
			m_sr =  (m_sr << 1) | (m_in_cb2 & 1);
			m_shift_counter = (m_shift_counter - 1) & 7;

			if (m_shift_counter == 0 && !SR_DISABLED(m_acr))
			{
				m_shift_done = true;
				if (SI_EXT_CONTROL(m_acr))
				{
					// Set IRQ immediately for external shifter clock.  PCI PowerMacs rely on this timing,
					// including the Pippin.
					obs_srirq[3]++;                                                  // bench
					set_int(INT_SR);
				}
				else
				{
					obs_srirq[(m_acr >> 2) & 7]++;                                   // bench (IRQ follows next cycle)
					if (m_shift_irq_timer.expire() == now) shift_tick_rearmed_due_irq++;   // bench: order-sensitive case
					adjust(m_shift_irq_timer, 1); // clocks_to_attotime(2)/2: delay IRQ 2 edges for internal shift INs (mode 1-2)
				}
			}
		}
	}

	void shift_irq_tick()
	{
		// This timer event is a delayed IRQ for improved cycle accuracy
		set_int(INT_SR);  // triggered from shift_in or shift_out on the last rising edge
		adjust_never(m_shift_irq_timer); // Not needed really...
	}

	void shift_tick()
	{
		// CB1 parks once the eight bits are done while T2 keeps running
		if (!shift_blocked())
		{
			m_out_cb1 ^= 1;
			m_cb1_handler(m_out_cb1);

			if (SO_T2_RATE(m_acr) || SO_T2_CONTROL(m_acr) || SO_O2_CONTROL(m_acr))
			{
				shift_out();
			}
			else if (SI_T2_CONTROL(m_acr) || SI_O2_CONTROL(m_acr))
			{
				shift_in();
			}
		}

		if (SO_T2_RATE(m_acr) || SO_T2_CONTROL(m_acr) || SI_T2_CONTROL(m_acr))
		{
			adjust(m_shift_timer, m_t2ll + 2);
		}
		else if ((SI_O2_CONTROL(m_acr) || SO_O2_CONTROL(m_acr)) && !m_shift_done)
		{
			adjust(m_shift_timer, 1);
		}
		else
		{
			adjust_never(m_shift_timer);
		}
	}

	void t1_tick()
	{
		// PB7 toggles on timeout in one-shot mode too, only while PB7 output is enabled
		if (T1_CONTINUOUS(m_acr))
		{
			// A latch of 0 still toggles PB7, every 2 cycles. The Ensoniq Mirage
			// relies on this to generate its MIDI clock.
			if (T1_SET_PB7(m_acr))
				m_t1_pb7 = !m_t1_pb7;
			adjust(m_t1, TIMER1_VALUE + 2);
		}
		else
		{
			if (T1_SET_PB7(m_acr))
				m_t1_pb7 = !m_t1_pb7;
			m_t1_active = 0;
		}

		if (T1_SET_PB7(m_acr))
		{
			output_pb();
		}

		set_int(INT_T1);
	}

	void t2_tick()
	{
		m_t2_active = 0;
		m_time2 = now;

		set_int(INT_T2);
	}

	void ca2_tick()
	{
		m_out_ca2 = 1;
		m_ca2_handler(m_out_ca2);
	}

	uint8_t input_pa()
	{
		// HACK: port a in the real 6522 does not mask off the output pins, but you can't trust handlers.
		// (m_in_a_handler is unset: pins come in through write_pa)
		return (m_out_a | ~m_ddr_a) & m_in_a;
	}

	void output_pa()
	{
		uint8_t pa = (m_out_a & m_ddr_a) | ~m_ddr_a;
		m_out_a_handler(pa);
	}

	uint8_t read_pa() const
	{
		return (m_out_a & m_ddr_a) | ~m_ddr_a;
	}

	uint8_t input_pb()
	{
		uint8_t pb = m_in_b & ~m_ddr_b;

		/// (m_in_b_handler is unset)

		pb |= m_out_b & m_ddr_b;

		if (T1_SET_PB7(m_acr))
			pb = (pb & 0x7f) | (m_t1_pb7 << 7);

		return pb;
	}

	void output_pb()
	{
		uint8_t pb = (m_out_b & m_ddr_b) | ~m_ddr_b;

		if (T1_SET_PB7(m_acr))
			pb = (pb & 0x7f) | (m_t1_pb7 << 7);

		m_out_b_handler(pb);
	}

	uint8_t read_pb() const
	{
		uint8_t pb = (m_out_b & m_ddr_b) | ~m_ddr_b;

		if (T1_SET_PB7(m_acr))
			pb = (pb & 0x7f) | (m_t1_pb7 << 7);

		return pb;
	}

	uint16_t get_counter1_value()
	{
		// reloads in one-shot mode too: latch .. 1, 0, $ffff, latch
		// hold at 0 until t1_tick has set the interrupt flag
		if (m_t1_active && (m_t1.expire() <= now))
		{
			unreach_t1_hold++;
			return 0;
		}

		const u32 period = TIMER1_VALUE + 2;
		const u64 elapsed = clocks_since(m_time1);
		const s64 e = elapsed ? s64(elapsed - 1) : 0;
		const s64 v = (m_t1_value == 0xffff) ? -1 : s64(m_t1_value);

		if (e <= v)
			return u16(v - e);
		if (e == v + 1)
			return 0xffff;

		const u32 phase = u32(u64(e - v - 2) % period);

		return (phase <= u32(TIMER1_VALUE)) ? (TIMER1_VALUE - phase) : 0xffff;
	}

	void reanchor_counter1()
	{
		const bool underflow_due = m_t1_active && (m_t1.expire() <= now);
		if (underflow_due) unreach_t1_reanchor++;
		const uint16_t value = underflow_due ? 0xffff : get_counter1_value();

		m_time1 = now - 1;
		m_t1_value = value;
	}

	uint32_t t2_underflow_delay() const
	{
		if (!t2_shifter_clocked(m_acr))
			return TIMER2_VALUE + 2;

		return (m_t2_start & 0xff) + (m_t2_start >> 8) * (m_t2ll + 2) + 2;
	}

	// the 8-bit-mode closed form of get_counter2_value(), for an anchor (start, load); uf = the low byte is in its
	// $ff-after-underflow state (bench helper, same arithmetic as MAME's branch)
	uint16_t counter2_8bit(uint16_t start, s64 load, bool *uf = nullptr) const
	{
		const u32 lo0 = start & 0xff;
		const u32 hi0 = start >> 8;
		const u64 elapsed = clocks_since(load);
		const u64 t = elapsed ? elapsed - 1 : 0;

		if (uf) *uf = false;
		if (t <= lo0)
			return (hi0 << 8) | u32(lo0 - t);

		const u32 period = m_t2ll + 2;
		const u64 since = t - (lo0 + 1);
		const u32 hi = (hi0 - 1 - u32(since / period)) & 0xff;
		const u32 r = u32(since % period);

		if (uf) *uf = (r == 0);
		return (hi << 8) | (r ? ((m_t2ll - (r - 1)) & 0xff) : 0xff);
	}

	uint16_t get_counter2_value()
	{
		if (T2_COUNT_PB6(m_acr))
		{
			return m_t2cl | (m_t2ch << 8);
		}

		// 8-bit mode: the low byte reloads from T2LL via $ff, the high byte borrows
		if (t2_shifter_clocked(m_acr))
		{
			const u32 lo0 = m_t2_start & 0xff;
			const u32 hi0 = m_t2_start >> 8;
			const u64 elapsed = clocks_since(m_t2_load);
			const u64 t = elapsed ? elapsed - 1 : 0;

			uint16_t val;
			if (t <= lo0)
				val = (hi0 << 8) | u32(lo0 - t);
			else
			{
				const u32 period = m_t2ll + 2;
				const u64 since = t - (lo0 + 1);
				const u32 hi = (hi0 - 1 - u32(since / period)) & 0xff;
				const u32 r = u32(since % period);

				val = (hi << 8) | (r ? ((m_t2ll - (r - 1)) & 0xff) : 0xff);
			}
			if (!side_effects_disabled && counter2_8bit(mame_t2_start, mame_t2_load) != val) pure_mame_t2_differs++;
			return val;
		}

		if (m_t2_active && !m_t2.is_never())
		{
			// hold at 0 until t2_tick sets IFR: Mac OS reads T2CH, then IFR, and
			// skips T2CL if the high byte is zero
			const u64 remaining_ = u64(remaining(m_t2));
			if (!remaining_) unreach_t2_hold++;
			return remaining_ ? u16(remaining_ - 1) : 0;
		}

		return (0x10000 - (clocks_since(m_time2) & 0xffff) - 1);
	}

	void counter2_decrement()
	{
		if (!T2_COUNT_PB6(m_acr))
			return;

		// count down on T2CL
		if (m_t2cl-- != 0)
			return;

		// borrow from T2CH
		if (m_t2ch-- != 0)
			return;

		// underflow causes only one interrupt between T2CH writes
		if (m_t2_active)
		{
			m_t2_active = 0;

			set_int(INT_T2);
		}
	}

	// RULE-1 (not in MAME): MAME's reanchor_counter1() pattern for the 8-bit T2 closed form, on T2LL writes
	void reanchor_counter2_8bit()
	{
		bool uf;
		const uint16_t v = counter2_8bit(m_t2_start, m_t2_load, &uf);
		if (!uf)
		{
			m_t2_start = v;
			m_t2_load = now - 1;
		}
		else
		{
			// $ff after an underflow cannot be a start value: anchor one cycle earlier at (hi + 1):00
			m_t2_start = u16((((v >> 8) + 1) & 0xff) << 8);
			m_t2_load = now - 2;
		}
		rule1_reanchors++;
	}

	/*-------------------------------------------------
	    via_r - CPU interface for VIA read
	-------------------------------------------------*/
	u8 read(offs_t offset)
	{
		int val = 0;
		offset &= 0xf;

		switch (offset)
		{
		case VIA_PB:
			/* update the input */
			if (PB_LATCH_ENABLE(m_acr) != 0)
			{
				val = m_latch_b;
			}
			else
			{
				val = input_pb();
			}

			if (!side_effects_disabled)
			{
				CLR_PB_INT();
			}
			break;

		case VIA_PA:
			/* update the input */
			if (PA_LATCH_ENABLE(m_acr) != 0)
			{
				val = m_latch_a;
			}
			else
			{
				val = input_pa();
			}

			if (!side_effects_disabled)
			{
				CLR_PA_INT();

				if (m_out_ca2 && (CA2_PULSE_OUTPUT(m_pcr) || CA2_AUTO_HS(m_pcr)))
				{
					m_out_ca2 = 0;
					m_ca2_handler(m_out_ca2);
				}

				if (CA2_PULSE_OUTPUT(m_pcr))
					adjust(m_ca2_timer, 1);
			}

			break;

		case VIA_PANH:
			/* update the input */
			if (PA_LATCH_ENABLE(m_acr) != 0)
			{
				val = m_latch_a;
			}
			else
			{
				val = input_pa();
			}
			break;

		case VIA_DDRB:
			val = m_ddr_b;
			break;

		case VIA_DDRA:
			val = m_ddr_a;
			break;

		case VIA_T1CL:
			if (!side_effects_disabled)
			{
				clear_int(INT_T1);
			}
			val = get_counter1_value() & 0xFF;
			break;

		case VIA_T1CH:
			val = get_counter1_value() >> 8;
			break;

		case VIA_T1LL:
			val = m_t1ll;
			break;

		case VIA_T1LH:
			val = m_t1lh;
			break;

		case VIA_T2CL:
			if (!side_effects_disabled)
			{
				clear_int(INT_T2);
			}
			val = get_counter2_value() & 0xff;
			break;

		case VIA_T2CH:
			val = get_counter2_value() >> 8;
			break;

		case VIA_SR:
			val = m_sr;
			if (!side_effects_disabled)
			{
				// an access mid-shift neither restarts the count nor moves the clock
				if (!(SI_EXT_CONTROL(m_acr) || SO_EXT_CONTROL(m_acr)))
				{
					if ((m_ifr & INT_SR) || (m_shift_done && !SR_DISABLED(m_acr)))
					{
						m_shift_counter = 8;
						m_shift_done = false;
					}
				}
				else
				{
					m_shift_counter = 8;
					m_shift_done = false;
				}

				clear_int(INT_SR);
				if (SI_O2_CONTROL(m_acr) || SO_O2_CONTROL(m_acr))
				{
					if (m_shift_timer.is_never())
						adjust(m_shift_timer, 2);
				}
				else if (SI_T2_CONTROL(m_acr) || SO_T2_CONTROL(m_acr))
				{
					if (m_shift_timer.is_never())
						adjust(m_shift_timer, m_t2ll + 2);
				}
				else if (!SO_T2_RATE(m_acr))
				{
					adjust_never(m_shift_timer);
				}
			}
			break;

		case VIA_PCR:
			val = m_pcr;
			break;

		case VIA_ACR:
			val = m_acr;
			break;

		case VIA_IER:
			val = m_ier | 0x80;
			break;

		case VIA_IFR:
			val = m_ifr;
			break;
		}

		return val;
	}

	/*-------------------------------------------------
	    via_w - CPU interface for VIA write
	-------------------------------------------------*/
	void write(offs_t offset, u8 data)
	{
		offset &= 0x0f;

		switch (offset)
		{
		case VIA_PB:
			m_out_b = data;

			if (m_ddr_b != 0)
			{
				output_pb();
			}

			CLR_PB_INT();

			if (m_out_cb2 && (CB2_PULSE_OUTPUT(m_pcr) || CB2_AUTO_HS(m_pcr)))
			{
				m_out_cb2 = 0;
				m_cb2_handler(m_out_cb2);
			}

			if (CB2_PULSE_OUTPUT(m_pcr))
			{
				adjust(m_cb2_timer, 1);
			}
			break;

		case VIA_PA:
			m_out_a = data;

			if (m_ddr_a != 0)
			{
				output_pa();
			}

			CLR_PA_INT();

			if (m_out_ca2 && (CA2_PULSE_OUTPUT(m_pcr) || CA2_AUTO_HS(m_pcr)))
			{
				m_out_ca2 = 0;
				m_ca2_handler(m_out_ca2);
			}

			if (CA2_PULSE_OUTPUT(m_pcr))
			adjust(m_ca2_timer, 1);

			break;

		case VIA_PANH:
			m_out_a = data;

			if (m_ddr_a != 0)
			{
				output_pa();
			}

			break;

		case VIA_DDRB:
			if (data != m_ddr_b)
			{
				m_ddr_b = data;

				output_pb();
			}
			break;

		case VIA_DDRA:
			if (m_ddr_a != data)
			{
				m_ddr_a = data;

				output_pa();
			}
			break;

		case VIA_T1CL:
		case VIA_T1LL:
			reanchor_counter1();
			m_t1ll = data;
			break;

		case VIA_T1LH:
			reanchor_counter1();
			m_t1lh = data;
			clear_int(INT_T1);
			break;

		case VIA_T1CH:
			m_t1ch = m_t1lh = data;
			m_t1cl = m_t1ll;

			clear_int(INT_T1);

			m_t1_pb7 = T1_SET_PB7(m_acr) ? 0 : 1;

			if (T1_SET_PB7(m_acr))
			{
				output_pb();
			}

			m_time1 = now;
			m_t1_value = TIMER1_VALUE;
			adjust(m_t1, TIMER1_VALUE + 2);
			m_t1_active = 1;
			break;

		case VIA_T2CL:
			reanchor_counter2_8bit();                    // RULE-1 (not in MAME)
			m_t2ll = data;
			break;

		case VIA_T2CH:
			m_t2ch = m_t2lh = data;
			m_t2cl = m_t2ll;

			clear_int(INT_T2);

			if (!T2_COUNT_PB6(m_acr))
			{
				m_t2_start = TIMER2_VALUE;
				m_t2_load = now;
				mame_t2_start = m_t2_start; mame_t2_load = m_t2_load;
				adjust(m_t2, t2_underflow_delay());
				m_t2_active = 1;
			}
			else
			{
				adjust_never(m_t2);
				m_t2_active = 1;
				m_time2 = now;
			}
			break;

		case VIA_SR:
			m_sr = data;

			m_shift_counter = 8;
			m_shift_done = SR_DISABLED(m_acr);

			clear_int(INT_SR);
			if (SO_O2_CONTROL(m_acr) || SI_O2_CONTROL(m_acr))
			{
				if (m_shift_timer.is_never())
					adjust(m_shift_timer, 2);
			}
			else if (SO_T2_RATE(m_acr) || SO_T2_CONTROL(m_acr) || SI_T2_CONTROL(m_acr))
			{
				if (m_shift_timer.is_never())
					adjust(m_shift_timer, m_t2ll + 2);
			}
			else
			{
				adjust_never(m_shift_timer); // In case we change mode before counter expire
			}
			break;

		case VIA_PCR:
			m_pcr = data;

			if (CA2_FIX_OUTPUT(data) && m_out_ca2 != CA2_OUTPUT_LEVEL(data))
			{
				m_out_ca2 = CA2_OUTPUT_LEVEL(data);
				m_ca2_handler(m_out_ca2);
			}

			if (CB2_FIX_OUTPUT(data) && m_out_cb2 != CB2_OUTPUT_LEVEL(data))
			{
				m_out_cb2 = CB2_OUTPUT_LEVEL(data);
				m_cb2_handler(m_out_cb2);
			}
			break;

		case VIA_ACR:
			{
				uint16_t counter2 = get_counter2_value();
				bool t2_was_pb6 = bool(T2_COUNT_PB6(m_acr));
				if (!PA_LATCH_ENABLE(m_acr) && PA_LATCH_ENABLE(data))
					m_latch_a = input_pa();
				if (!PB_LATCH_ENABLE(m_acr) && PB_LATCH_ENABLE(data))
					m_latch_b = input_pb();
				m_acr = data;

				output_pb();

				if (SR_DISABLED(m_acr) || SI_EXT_CONTROL(m_acr) || SO_EXT_CONTROL(m_acr))
				{
					adjust_never(m_shift_timer);
					if (SR_DISABLED(m_acr) && !m_out_cb1)
					{
						m_out_cb1 = 1;
						m_cb1_handler(m_out_cb1);
					}
				}
				else if ((SO_T2_RATE(m_acr) || SO_T2_CONTROL(m_acr) || SI_T2_CONTROL(m_acr))
						&& m_shift_timer.is_never())
				{
					// CB1 edges follow the low byte's underflows, starting one period late
					adjust(m_shift_timer, (counter2 & 0xff) + 3);
				}

				// the counter carries its value across a clock source change
				if (bool(T2_COUNT_PB6(m_acr)) != t2_was_pb6)
				{
					if (T2_COUNT_PB6(m_acr))
					{
						counter2 = (counter2 - 1) & 0xffff;
						m_t2cl = counter2 & 0xff;
						m_t2ch = counter2 >> 8;
						adjust_never(m_t2);
					}
					else if (m_t2_active)
					{
						// the new clock source takes effect one cycle after the write
						adjust(m_t2, counter2 + 2);
					}
					else
					{
						if (0xfffe - counter2 < 0) t2_time_future++;
						m_time2 = now - (0xfffe - counter2);  // integer reading: see the header
					}
				}

				if (SI_T2_CONTROL(m_acr) || SI_O2_CONTROL(m_acr) || SI_EXT_CONTROL(m_acr))
				{
					m_out_cb2 = 1;
					m_cb2_handler(m_out_cb2);
				}
			}
			break;

		case VIA_IER:
			if (data & 0x80)
			{
				m_ier |= data & 0x7f;
			}
			else
			{
				m_ier &= ~(data & 0x7f);
			}

			output_irq();
			break;

		case VIA_IFR:
			clear_int(data & 0x7f);
			break;
		}
	}

	void set_pa_line(int line, int state)
	{
		if (state)
			m_in_a |= (1 << line);
		else
			m_in_a &= ~(1 << line);
	}

	void write_pa(u8 data)
	{
		m_in_a = data;
	}

	void write_ca1(int state)
	{
		if (m_in_ca1 != state)
		{
			m_in_ca1 = state;

			if ((m_in_ca1 && CA1_LOW_TO_HIGH(m_pcr)) || (!m_in_ca1 && CA1_HIGH_TO_LOW(m_pcr)))
			{
				if (PA_LATCH_ENABLE(m_acr))
				{
					m_latch_a = input_pa();
				}

				set_int(INT_CA1);

				if (!m_out_ca2 && CA2_AUTO_HS(m_pcr))
				{
					m_out_ca2 = 1;
					m_ca2_handler(m_out_ca2);
				}
			}
		}
	}

	void write_ca2(int state)
	{
		if (m_in_ca2 != state)
		{
			m_in_ca2 = state;

			if (CA2_INPUT(m_pcr))
			{
				if ((m_in_ca2 && CA2_LOW_TO_HIGH(m_pcr)) || (!m_in_ca2 && CA2_HIGH_TO_LOW(m_pcr)))
				{
					set_int(INT_CA2);
				}
			}
		}
	}

	void set_pb_line(int line, int state)
	{
		if (state)
			m_in_b |= (1 << line);
		else
		{
			if (line == 6 && BIT(m_in_b, 6))
				counter2_decrement();

			m_in_b &= ~(1 << line);
		}
	}

	void write_pb(u8 data)
	{
		if (!BIT(data, 6) && BIT(m_in_b, 6))
			counter2_decrement();

		m_in_b = data;
	}

	void write_cb1(int state)
	{
		if (m_in_cb1 != state)
		{
			m_in_cb1 = state;

			if ((m_in_cb1 && CB1_LOW_TO_HIGH(m_pcr)) || (!m_in_cb1 && CB1_HIGH_TO_LOW(m_pcr)))
			{
				if (PB_LATCH_ENABLE(m_acr))
				{
					m_latch_b = input_pb();
				}
				set_int(INT_CB1);

				if (!m_out_cb2 && CB2_AUTO_HS(m_pcr))
				{
					m_out_cb2 = 1;
					m_cb2_handler(1);
				}
			}

			// The shifter shift is not controlled by PCR
			if (SO_EXT_CONTROL(m_acr))
			{
				shift_out();
			}
			else if (SI_EXT_CONTROL(m_acr) || SR_DISABLED(m_acr))
			{
				shift_in();
			}
		}
	}

	void write_cb2(int state)
	{
		if (m_in_cb2 != state)
		{
			m_in_cb2 = state;

			if (CB2_INPUT(m_pcr))
			{
				if ((m_in_cb2 && CB2_LOW_TO_HIGH(m_pcr)) || (!m_in_cb2 && CB2_HIGH_TO_LOW(m_pcr)))
				{
					set_int(INT_CB2);
				}
			}
		}
	}

	// ---------------- scheduler (bench side) ----------------
	// MAME execute_timers(): fire every timer due at `now`, list order = (expire, adjust order); a timer is
	// one-shot (NEVER after firing) unless its callback re-adjusts it.
	void execute_timers()
	{
		fired_mask = 0;
		for (;;) {
			emu_timer *ts[6] = {&m_t1, &m_t2, &m_ca2_timer, &m_cb2_timer, &m_shift_timer, &m_shift_irq_timer};
			emu_timer *due = nullptr;
			for (emu_timer *t : ts)
				if (t->m_expire <= now && (!due || t->m_expire < due->m_expire || (t->m_expire == due->m_expire && t->seq < due->seq)))
					due = t;
			if (!due) break;
			if (due->m_expire < now) { fprintf(stderr, "via_ref: timer %d overdue (%lld < %lld)\n", due->id, (long long)due->m_expire, (long long)now); exit(4); }
			due->m_expire = NEVER;                   // one-shot: never after firing unless re-adjusted below
			fired_mask |= 1 << due->id;
			switch (due->id) {
				case 0: t1_tick(); break;
				case 1: t2_tick(); break;
				case 2: ca2_tick(); break;
				case 3: break;                       // m_cb2_timer: empty delegate
				case 4: shift_tick(); break;
				case 5: shift_irq_tick(); break;
			}
		}
	}

	// ---------------- bench interface ----------------
	struct Pins { u8 pa = 0xff, pb = 0xff; int ca1 = 0, ca2 = 0, cb1 = 0, cb2 = 0; };

	// power-on: device_start + device_reset; the pin trackers take the current pin levels (no edge at release)
	void power_on(const Pins &p)
	{
		cb_out_a = 0xff; cb_out_b = 0xff; cb_ca2 = 1; cb_cb1 = 1; cb_cb2 = 1; cb_irq = 0;   // lines at power-on
		constructor();
		device_start();
		device_reset();
		m_in_a = p.pa; m_in_b = p.pb; m_in_ca1 = p.ca1; m_in_ca2 = p.ca2; m_in_cb1 = p.cb1; m_in_cb2 = p.cb2;
	}

	// first half of a phi2 cycle: advance time, fire due timers; then peek() gives the bus read value
	void begin_cycle()
	{
		now++;
		execute_timers();
	}

	u8 peek(int rs)
	{
		side_effects_disabled = true;
		u8 v = read(rs);
		side_effects_disabled = false;
		return v;
	}

	// second half: bus access (ignored while res), pins in the fixed order, device_reset while res
	int do_access(bool res, bool cs, bool rw, int rs, u8 din)
	{
		int rd = -1;
		if (!res && cs) {
			if (rw) rd = read(rs);
			else write(rs, din);
		}
		return rd;
	}
	void do_pins(const Pins &p)
	{
		write_pa(p.pa);
		write_pb(p.pb);
		write_ca2(p.ca2);
		write_cb2(p.cb2);
		write_ca1(p.ca1);
		write_cb1(p.cb1);
	}
	int end_cycle(bool res, bool cs, bool rw, int rs, u8 din, const Pins &p)
	{
		int rd = do_access(res, cs, rw, rs, din);
		do_pins(p);
		if (res) device_reset();
		return rd;
	}

	// value the T1 counter reads at the next cycle, as a 17-bit number (0x1FFFF = the $ffff underflow state);
	// bench helper for the per-cycle compare with the RTL's counter (same arithmetic as get_counter1_value)
	u32 counter1_next17() const { return counter1_17(now + 1); }
	u32 counter1_17(s64 at) const
	{
		const s64 L = TIMER1_VALUE;
		const s64 e = at - m_time1 - 1;             // elapsed is >= 1 whenever the bench asks
		const s64 v = (m_t1_value == 0xffff) ? -1 : s64(m_t1_value);
		if (e <= v) return u32(v - e);
		if (e == v + 1) return 0x1ffff;
		const s64 phase = (e - v - 2) % (L + 2);
		return (phase <= L) ? u32(L - phase) : 0x1ffff;
	}
	// 8-bit-mode T2 value at the next cycle as hi:lo9 (lo9 0x1FF = the $ff underflow state)
	u32 counter2_8bit_next() const { return counter2_8bit_17(now + 1); }
	u32 counter2_8bit_17(s64 at) const
	{
		const u32 lo0 = m_t2_start & 0xff, hi0 = m_t2_start >> 8;
		const s64 t = at - m_t2_load - 1;
		if (t <= s64(lo0)) return (hi0 << 9) | u32(lo0 - t);
		const u32 period = m_t2ll + 2;
		const u64 since = u64(t) - (lo0 + 1);
		const u32 hi = (hi0 - 1 - u32(since / period)) & 0xff;
		const u32 r = u32(since % period);
		return (hi << 9) | (r ? ((m_t2ll - (r - 1)) & 0xff) : 0x1ff);
	}
	// free-running T2 value (m_time2 form) at the next cycle
	u16 counter2_free_next() const { return u16(0x10000 - (u64((now + 1) - m_time2) & 0xffff) - 1); }
	// timer register as the RTL keeps it: cycles to the expiry counted from the next cycle + 1, 0 = never
	u32 timer_reg(const emu_timer &t) const { return t.is_never() ? 0 : u32(t.m_expire - now); }
};
