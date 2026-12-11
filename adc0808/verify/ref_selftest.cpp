// ref_selftest.cpp — checks adc_ref.h against timings derived by hand from MAME adc0808.cpp (no Verilator needed):
//   g++ -std=c++17 -O2 -Wall -Wextra -o ref_selftest ref_selftest.cpp && ./ref_selftest
// Clock k = the k-th call of clock() after the event at clock 0. Expected, per MAME's timer:
//   start rising at 0 -> START; READY at DIV; RUNNING (sar = in, EOC 0) at 2 DIV; end (sar = in, EOC 1, FF 1) at 66 DIV.
#include "adc_ref.h"
#include <cstdio>
#include <cstdlib>

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

struct Pins { int start = 0; bool ale = false, aos = false, rd = false; int addr = 0; };

static void run_to(adc0808_ref &r, long &now, long until, Pins hold = Pins())
{
	while (now < until) { r.clock(false, hold.start, false, false, false, 0); now++; }
}

static void t_basic(int D)
{
	adc0808_ref r(D);
	r.in[3] = 0x5a;
	long now = 0;
	r.clock(false, 0, false, true, false, 3); now = 0;                 // aos at clock 0
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_START, "D%d basic: START after aos", D);
	CHECK(r.m_address == 3 && r.m_start == 0, "D%d basic: address 3, start low after aos", D);
	run_to(r, now, D - 1);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_START, "D%d basic: still START at DIV-1", D);
	run_to(r, now, D);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_READY, "D%d basic: READY at DIV", D);
	CHECK(r.eoc_r() == 1, "D%d basic: EOC high before RUNNING", D);
	run_to(r, now, 2 * D - 1);
	CHECK(r.eoc_r() == 1, "D%d basic: EOC high at 2DIV-1", D);
	run_to(r, now, 2 * D);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_RUNNING && r.eoc_r() == 0 && r.m_sar == 0x5a,
	      "D%d basic: RUNNING, EOC low, sar = in at 2DIV", D);
	r.in[3] = 0xa5;                                                  // input moves during the conversion
	run_to(r, now, 66 * D - 1);
	CHECK(r.eoc_r() == 0 && r.m_sar == 0x5a && r.eoc_ff == 0, "D%d basic: still converting at 66DIV-1", D);
	run_to(r, now, 66 * D);
	CHECK(r.m_state == adc0808_ref::STATE_IDLE && r.eoc_r() == 1 && r.eoc_ff == 1 && r.m_sar == 0xa5,
	      "D%d basic: end at 66DIV, result = input at the end", D);
	CHECK(r.timer == 0, "D%d basic: timer off after the end", D);
	r.clock(false, 0, false, false, true, 0); now++;
	CHECK(r.eoc_ff == 0 && r.m_sar == 0xa5, "D%d basic: read clears the flip-flop, keeps sar", D);
}

static void t_start_pin(int D)
{
	// start held high from 0 to 10 DIV: the falling edge during RUNNING re-arms to one ADC clock (MAME quirk)
	adc0808_ref r(D);
	r.in[0] = 0x11;
	long now = 0;
	r.clock(false, 1, false, false, false, 0); now = 0;
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_START && r.m_start == 1, "D%d pin: START on rising", D);
	Pins hi; hi.start = 1;
	run_to(r, now, 10 * D, hi);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_RUNNING && r.eoc_r() == 0, "D%d pin: RUNNING at 10DIV", D);
	r.clock(false, 0, false, false, false, 0); now++;                 // falling at 10DIV+1
	CHECK(r.timer == uint32_t(D), "D%d pin: falling re-arms one ADC clock", D);
	run_to(r, now, 11 * D);
	CHECK(r.eoc_r() == 0, "D%d pin: not done one clock early", D);
	run_to(r, now, 11 * D + 1);
	CHECK(r.m_state == adc0808_ref::STATE_IDLE && r.eoc_r() == 1 && r.eoc_ff == 1 && r.m_sar == 0x11,
	      "D%d pin: conversion cut short at falling + DIV", D);
}

static void t_restart(int D)
{
	// a second aos during RUNNING restarts: back to START, EOC stays low until the new RUNNING ends
	adc0808_ref r(D);
	r.in[1] = 0x22; r.in[2] = 0x33;
	long now = 0;
	r.clock(false, 0, false, true, false, 1); now = 0;
	run_to(r, now, 30 * D);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_RUNNING && r.eoc_r() == 0, "D%d restart: RUNNING at 30DIV", D);
	r.clock(false, 0, false, true, false, 2); now++;                  // restart at 30DIV+1, channel 2
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_START && r.eoc_r() == 0 && r.m_address == 2,
	      "D%d restart: START, EOC still low", D);
	long t0 = now;
	run_to(r, now, t0 + 66 * D - 1);
	CHECK(r.eoc_r() == 0, "D%d restart: converting until 66DIV after the restart", D);
	run_to(r, now, t0 + 66 * D);
	CHECK(r.eoc_r() == 1 && r.m_sar == 0x33, "D%d restart: result of channel 2", D);
}

static void t_ale_mid(int D)
{
	// ale between READY and the end: the end sample uses the new address (sar at RUNNING used the old one)
	adc0808_ref r(D);
	r.in[4] = 0x44; r.in[5] = 0x55;
	long now = 0;
	r.clock(false, 0, false, true, false, 4); now = 0;
	run_to(r, now, 2 * D);
	CHECK(r.m_sar == 0x44, "D%d ale: RUNNING sample from channel 4", D);
	r.clock(false, 0, true, false, false, 5); now++;
	run_to(r, now, 66 * D);
	CHECK(r.eoc_r() == 1 && r.m_sar == 0x55, "D%d ale: end sample from channel 5", D);
}

static void t_order(int D)
{
	// same clock as the end: read after the timer step -> flip-flop cleared; aos after it -> new conversion
	adc0808_ref r(D);
	long now = 0;
	r.clock(false, 0, false, true, false, 0); now = 0;
	run_to(r, now, 66 * D - 1);
	r.clock(false, 0, false, true, true, 6); now++;                   // end + rd + aos in one clock
	CHECK(r.eoc_r() == 1 && r.eoc_ff == 0, "D%d order: end then read: EOC 1, FF 0", D);
	CHECK(r.m_state == adc0808_ref::STATE_CONVERSION_START && r.m_address == 6, "D%d order: end then aos: START", D);
	// aos while the start pin is high: start_w(1) is a no-op, start_w(0) re-arms, state unchanged
	adc0808_ref q(D);
	q.clock(false, 1, false, false, false, 0);
	for (int i = 0; i < 3 * D; i++) q.clock(false, 1, false, false, false, 0);
	auto s = q.m_state;
	q.clock(false, 1, false, true, false, 7);
	CHECK(q.m_state == s && q.m_start == 0 && q.timer == uint32_t(D) && q.m_address == 7,
	      "D%d order: aos with start high keeps the state, re-arms, start low", D);
	q.clock(false, 1, false, false, false, 0);                        // pin still high: a new rising edge
	CHECK(q.m_state == adc0808_ref::STATE_CONVERSION_START && q.m_start == 1, "D%d order: pin high again = rising", D);
}

static void t_reset()
{
	adc0808_ref r(48);
	r.clock(false, 0, false, true, false, 3);
	for (int i = 0; i < 200; i++) r.clock(false, 0, false, false, false, 0);
	r.clock(true, 1, true, true, true, 5);
	CHECK(r.m_state == adc0808_ref::STATE_IDLE && r.m_start == 0 && r.m_address == 0 && r.m_sar == 0xff &&
	      r.eoc_r() == 1 && r.eoc_ff == 0 && r.timer == 0, "reset: device_start state, pins ignored");
}

int main()
{
	const int divs[] = {1, 2, 3, 48};
	for (int D : divs) { t_basic(D); t_start_pin(D); t_restart(D); t_ale_mid(D); t_order(D); }
	t_reset();
	printf("ref_selftest: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
