// tb_rp5h01.cpp -- lockstep bench: rp5h01 (Verilator) against MAME's own rp5h01_device (ref_rp5h01.h).
// Pins are levels: every clock the bench presents (/CE, TEST, CLOCK, RESET, CS) to the RTL and makes the same calls on
// the reference, in the RTL's documented order: enable_w, test_w, clock_w, reset_w, cs_w. Calling a MAME write with an
// unchanged level is what a level-sampled pin is (no edge = no effect; CS / TEST act on the level). After every clock
// the whole state (counter & 7F, mode, remembered RESET / CLOCK levels) and both outputs are compared; exit 1 on the
// first mismatch. MAME's int counter is compared on its 7 observable bits. Power-on = device_reset() + enable_w(level).
//   exh                every state (counter 0-127 x mode x old RESET x old CLOCK) reached through the pins x every pin
//                      combination (32), each with a fresh random PROM
//   rand <clocks> <seed>  random pin traffic, PROM writes, power-on resets
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_rp5h01.h"

#define U(n) (top->tb_top__DOT__dut__DOT__##n)

static Vtb_top *top;
static machine_config mc;
static rp5h01_device *ref;
static uint8_t prom[16];
static unsigned long long n_clk = 0, n_cmp = 0, n_por = 0, n_romw = 0, n_trans = 0;

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };
static rng R{ 1 };

static void compare(const char *where)
{
	n_cmp++;
	const int want_d = ref->data_r(), want_c = ref->counter_r();
	const bool ok = top->data == want_d && top->counter == want_c && U(cnt) == (unsigned)(ref->m_counter & 0x7f) &&
	                U(mode7) == (ref->m_counter_mode == 0x7f) && U(old_reset) == (ref->m_old_reset ? 1u : 0u) &&
	                U(old_clock) == (ref->m_old_clock ? 1u : 0u);
	if (!ok) {
		printf("MISMATCH %s (clock %llu): rtl cnt %02X mode7 %u oldR %u oldC %u data %u counter %u; "
		       "mame cnt %02X mode %02X oldR %d oldC %d en %d data %d counter %d\n",
		       where, n_clk, (unsigned)U(cnt), (unsigned)U(mode7), (unsigned)U(old_reset), (unsigned)U(old_clock),
		       (unsigned)top->data, (unsigned)top->counter, ref->m_counter & 0x7f, ref->m_counter_mode,
		       ref->m_old_reset, ref->m_old_clock, ref->m_enabled, want_d, want_c);
		exit(1);
	}
}

// one clock with the given pin levels (and optionally a PROM write / power-on reset)
static void clock(int ce_n, int test, int clk_pin, int reset, int cs, int por = 0, int romw = -1, unsigned romd = 0)
{
	top->ce_n = ce_n; top->test = test; top->clock = clk_pin; top->reset = reset; top->cs = cs; top->por = por;
	top->rom_we = romw >= 0; top->rom_a = romw >= 0 ? romw : 0; top->rom_d = romd;
	top->clk = 0; top->eval();
	top->clk = 1; top->eval();
	n_clk++;
	if (romw >= 0) { prom[romw] = romd; n_romw++; }
	// power-on: MAME's device_reset() leaves the chip disabled until enable_w() is called again; /CE is a level pin,
	// and playch10.cpp machine_reset() calls enable_w() right after, so the held level is re-applied here
	if (por) { ref->device_reset(); ref->enable_w(ce_n); n_por++; }
	else {
		ref->enable_w(ce_n);
		ref->test_w(test);
		ref->clock_w(clk_pin);
		ref->reset_w(reset);
		ref->cs_w(cs);
	}
	top->por = 0; top->rom_we = 0;
	top->clk = 0; top->eval();
	compare("after clock");
}

static void new_prom()
{
	for (int i = 0; i < 16; i++) clock(1, 0, 0, 0, 0, 0, i, R.next() & 0xff);
}

// reach (counter c, mode m, old RESET r, old CLOCK k) through the pins, enabled
static void set_state(unsigned c, int m, int r, int k)
{
	clock(1, 0, 0, 0, 0, 1);                 // power-on reset: counter 0, mode 6, old levels low
	if (r) clock(0, m, 0, 1, 0);             // RESET 0 -> 1 (counter already 0), stays high
	for (unsigned i = 0; i < c; i++) { clock(0, m, 1, r, 0); clock(0, m, 0, r, 0); }
	clock(0, m, k, r, 0);
	if (U(cnt) != c || U(mode7) != (unsigned)m || U(old_reset) != (unsigned)r || U(old_clock) != (unsigned)k) {
		printf("set_state failed (%u %d %d %d)\n", c, m, r, k);
		exit(1);
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new rp5h01_device(mc, "rp5h01", nullptr, 0);
	// the RTL powers up with MAME's unprogrammed pattern; the reference gets the same bytes in the bench's image
	memcpy(prom, rp5h01_device::s_initial_data, 16);
	ref->m_rom.p = prom;
	ref->device_start();
	ref->device_reset();
	const std::string mode = argc > 1 ? argv[1] : "rand";
	clock(1, 0, 0, 0, 0, 1);

	if (mode == "exh") {
		for (unsigned c = 0; c < 128; c++)
			for (int m = 0; m < 2; m++)
				for (int r = 0; r < 2; r++)
					for (int k = 0; k < 2; k++)
						for (unsigned pins = 0; pins < 32; pins++) {
							new_prom();
							set_state(c, m, r, k);
							clock(pins & 1, (pins >> 1) & 1, (pins >> 2) & 1, (pins >> 3) & 1, (pins >> 4) & 1);
							n_trans++;
						}
	} else if (mode == "rand") {
		const unsigned long long n = strtoull(argv[2], nullptr, 0);
		R.s = 0x2545F4914F6CDD1DULL * (unsigned long long)(atoi(argv[3]) + 1);
		int ce_n = 0, test = 0, ck = 0, rs = 0, cs = 0;
		for (unsigned long long i = 0; i < n; i++) {
			const unsigned k = R.next() % 1000;
			if (k < 2) { clock(ce_n, test, ck, rs, cs, 1); continue; }
			if (k < 12) { clock(ce_n, test, ck, rs, cs, 0, R.next() & 15, R.next() & 0xff); continue; }
			if (k < 60)  ce_n ^= 1;                  // mostly enabled, often toggled
			if (k >= 60 && k < 520) ck ^= 1;         // clocking dominates (counts through every address)
			if (k >= 520 && k < 560) rs ^= 1;
			if (k >= 560 && k < 580) cs ^= 1;
			if (k >= 580 && k < 620) test ^= 1;
			if (cs && (R.next() & 3)) cs = 0;        // CS high only briefly (it pins the counter at 0)
			clock(ce_n, test, ck, rs, cs);
		}
	} else {
		printf("unknown mode %s\n", mode.c_str());
		return 2;
	}
	printf("PASS %s: clocks %llu, por %llu, rom writes %llu, transitions %llu, compares %llu, mismatches 0\n",
	       mode.c_str(), n_clk, n_por, n_romw, n_trans, n_cmp);
	delete top;
	return 0;
}
