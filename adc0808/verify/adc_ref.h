// adc_ref.h — C++ reference for the adc0808 lockstep bench: MAME src/devices/machine/adc0808.cpp / .h
// (Dirk Best, BSD-3-Clause), source md5 adc0808.cpp 0914fb1b622960419c70b740f2ff8f4f, adc0808.h b5d95af5c1f772ec130f3826c2ffb3d6.
//
// Line-for-line transcription of device_start, update_state, data_r, address_w, start_w, eoc_r,
// address_offset_start_w and address_data_start_w. The member names, the state enum (same order) and the control
// flow are MAME's. Only the timer is replaced, mechanically:
//   m_cycle_timer->adjust(attotime::never)              -> timer = 0
//   m_cycle_timer->adjust(attotime::from_hz(clock()))   -> timer = DIV      (one ADC clock, in fabric clocks)
//   m_cycle_timer->adjust(attotime::from_ticks(64, clock())) -> timer = 64 * DIV
// and device_start's periodic timer from time zero (its first callback is IDLE -> adjust(never)) -> timer = 0.
// Callbacks: m_eoc_cb is observed through eoc_r(); m_eoc_ff_cb drives eoc_ff (the board's flip-flop, as the RTL's
// eoc_ff output); m_in_cb[n] reads in[n]. Omitted: logerror / VERBOSE, save state.
//
// clock(): one fabric clock in the RTL's fixed order — timer step (update_state when it reaches 0), data_r,
// start_w(start level), address_w on ale, address_offset_start_w on aos.
#pragma once
#include <cstdint>
typedef uint8_t u8; typedef uint32_t offs_t;

struct adc0808_ref {
	enum state : int
	{
		STATE_IDLE,
		STATE_CONVERSION_START,
		STATE_CONVERSION_READY,
		STATE_CONVERSION_RUNNING
	};
	state m_state;

	// state
	int m_start;
	int m_address;
	uint8_t m_sar;
	bool m_eoc;

	// bench side
	int DIV;
	uint32_t timer;          // fabric clocks to the next update_state, 0 = never
	int eoc_ff;
	u8 in[8];

	explicit adc0808_ref(int div) : DIV(div) { for (auto &v : in) v = 0xff; device_start(); }

	void timer_never() { timer = 0; }
	void timer_hz()    { timer = DIV; }
	void timer_ticks(int n) { timer = uint32_t(n) * DIV; }
	void m_eoc_cb(int) { }
	void m_eoc_ff_cb(int state) { eoc_ff = state; }
	u8 m_in_cb(int n) { return in[n]; }

	void device_start()
	{
		m_state = STATE_IDLE;
		m_start = 0; m_address = 0; m_sar = 0xff; m_eoc = 1;   // constructor initialisers
		eoc_ff = 0;
		timer_never();                                         // periodic timer, first callback: IDLE -> never
	}

	void update_state()
	{
		switch (m_state)
		{
			case STATE_IDLE:
				timer_never();
				return;

			// ready; beginning to run conversion cycle
			case STATE_CONVERSION_READY:
				m_state = STATE_CONVERSION_RUNNING;

				m_sar = m_in_cb(m_address);
				m_eoc = 0;
				m_eoc_cb(m_eoc);

				// the conversion takes 8 steps per 8 cycles
				timer_ticks(64);
				return;

			// start; mark ourselves as ready for conversion 1 cycle later
			case STATE_CONVERSION_START:
				m_state = STATE_CONVERSION_READY;
				timer_hz();
				return;

			// end of conversion cycle
			case STATE_CONVERSION_RUNNING:
			{
				m_state = STATE_IDLE;
				m_sar = m_in_cb(m_address);

				m_eoc = 1;
				m_eoc_cb(m_eoc);
				m_eoc_ff_cb(1);

				// eoc is delayed by one cycle
				timer_never();
				break;
			}
		}
	}

	u8 data_r()
	{
		// oe connected to flip-flop clear
		m_eoc_ff_cb(0);
		return m_sar;
	}

	void address_w(u8 data)
	{
		m_address = data & 7;
	}

	void start_w(int state)
	{
		if (m_start == state)
			return;

		if (state && !m_start)
		{
			m_state = STATE_CONVERSION_START;
			timer_hz();
		}
		else if (!state && m_start)
		{
			timer_hz();
		}

		m_start = state;
	}

	int eoc_r()
	{
		return m_eoc;
	}

	void address_offset_start_w(offs_t offset, u8 /*data*/)
	{
		start_w(1);
		address_w(offset);
		start_w(0);
	}

	void address_data_start_w(u8 data)
	{
		start_w(1);
		address_w(data);
		start_w(0);
	}

	// one fabric clock (the RTL's order)
	void clock(bool reset, int start, bool ale, bool aos, bool rd, int addr)
	{
		if (reset) { device_start(); return; }
		if (timer != 0 && --timer == 0) update_state();
		if (rd) data_r();
		start_w(start ? 1 : 0);
		if (ale) address_w(addr);
		if (aos) address_offset_start_w(addr, 0);
	}
};
