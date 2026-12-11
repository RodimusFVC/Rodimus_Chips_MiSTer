// tb_s14001a.cpp -- lockstep bench: s14001a (Verilator) against MAME's own s14001a_device code (ref_s14001a.h, gen_ref.py).
// Every fabric clock: the bench drives ce / word / start, rom_q = rom[rom_a]. MAME side, in the chip's documented order:
// ce -> Clock(), then a START change -> start_w(). word only changes on clocks without ce (the board's latch, read by the
// chip in WORDWAIT) and goes to data_w() at once. After the edge every register of both phases, the carries, the
// outputs and the START latch are compared. Exit 1 on the first mismatch.
//   directed <seed>        every word 0-63 spoken to the end (random ROM), START held across chip clocks, restarts
//   rand <clocks> <seed>   random ROM, random START pulses / holds / restarts mid-word, random word, power cycles
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_s14001a.h"

static Vtb_top *top;
static s14001a_ref ref;
static std::vector<uint8_t> rom(4096);
static unsigned long long n_clk = 0, n_cmp = 0, n_ce = 0;
static int start_lvl = 0, word_lvl = 0;

enum { C_IDLE, C_WORDWAIT, C_CWARMSB, C_CWARLSB, C_DARMSB, C_CTRLBITS, C_PLAY, C_DELAY, C_VOICED, C_UNVOICED, C_SILENCE,
       C_MIRROR, C_PPSTART, C_CLAMP_HI, C_CLAMP_LO, C_REPEAT, C_LENCY, C_STOP, C_RESTART_PLAY, C_START_HELD, C_START_CE,
       C_POWER, C_NCOV };
static unsigned long long cov[C_NCOV];
static const char *covname[C_NCOV] = { "IDLE", "WORDWAIT", "CWARMSB", "CWARLSB", "DARMSB", "CTRLBITS", "PLAY", "DELAY",
	"PLAY voiced", "PLAY unvoiced", "PLAY silence", "PLAY mirrored quarter", "pitch period start", "output clamp 15",
	"output clamp 0", "repeat carry (voiced)", "length carry", "stop -> DELAY", "START edge in PLAY",
	"START held over a ce", "START edge on a ce clock", "power cycle" };

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu, ce %llu)\n", what, got, want, n_clk, n_ce);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }

#define D(x) top->tb_top__DOT__dut__DOT__##x
static void compare()
{
	eq("phase1", D(phase1), ref.m_bPhase1);
	eq("state1", D(state1), (unsigned)ref.m_uStateP1);
	eq("state2", D(state2), (unsigned)ref.m_uStateP2);
	eq("dar_hi1", D(dar_hi1), ref.m_uDAR13To05P1);
	eq("dar_hi2", D(dar_hi2), ref.m_uDAR13To05P2);
	eq("dar_lo1", D(dar_lo1), ref.m_uDAR04To00P1);
	eq("dar_lo2", D(dar_lo2), ref.m_uDAR04To00P2);
	eq("cwar1", D(cwar1), ref.m_uCWARP1);
	eq("cwar2", D(cwar2), ref.m_uCWARP2);
	eq("stop1", D(stop1), ref.m_bStopP1);
	eq("stop2", D(stop2), ref.m_bStopP2);
	eq("voiced1", D(voiced1), ref.m_bVoicedP1);
	eq("voiced2", D(voiced2), ref.m_bVoicedP2);
	eq("silence1", D(silence1), ref.m_bSilenceP1);
	eq("silence2", D(silence2), ref.m_bSilenceP2);
	eq("len1", D(len1), ref.m_uLengthP1);
	eq("len2", D(len2), ref.m_uLengthP2);
	eq("xrep1", D(xrep1), ref.m_uXRepeatP1);
	eq("xrep2", D(xrep2), ref.m_uXRepeatP2);
	eq("dold1", D(dold1), ref.m_uDeltaOldP1);
	eq("dold2", D(dold2), ref.m_uDeltaOldP2);
	eq("out1", D(out1), ref.m_uOutputP1);
	eq("cy_dar", D(cy_dar), ref.m_bDAR04To00CarryP2);
	eq("cy_ppq", D(cy_ppq), ref.m_bPPQCarryP2);
	eq("cy_rep", D(cy_rep), ref.m_bRepeatCarryP2);
	eq("cy_len", D(cy_len), ref.m_bLengthCarryP2);
	eq("radr1", D(radr1), ref.m_uRomAddrP1);
	eq("start latch", D(start_q), ref.m_bStart);
	// pins
	eq("dout", top->dout, ref.m_uOutputP2);
	eq("rom_a", top->rom_a, ref.m_uRomAddrP2 & 0xfff);
	eq("radr2", D(radr2), ref.m_uRomAddrP2);
	eq("busy", top->busy, ref.busy_r());
	eq("romen", top->romen, ref.m_bPhase1);
}

static void power_cycle()
{
	top->rst = 1; top->ce = 0; top->start = 0; top->word = 0;
	top->clk = 0; top->eval(); top->clk = 1; top->eval();
	top->rst = 0;
	ref = s14001a_ref(); ref.rom = rom.data(); ref.start();
	start_lvl = 0; word_lvl = 0;
	cov[C_POWER]++;
	compare();
}

static void note_cov()
{
	auto s = ref.m_uStateP1;
	cov[(int)s]++;
	if (s == s14001a_ref::states::PLAY) {
		cov[ref.m_bVoicedP2 ? C_VOICED : C_UNVOICED]++;
		if (ref.m_bSilenceP2) cov[C_SILENCE]++;
		if (ref.m_bVoicedP2 && (ref.m_uLengthP2 & 1)) cov[C_MIRROR]++;
		if (ref.m_uDAR04To00P2 == 0) cov[C_PPSTART]++;
		if (ref.m_bVoicedP2 && ref.m_bRepeatCarryP2) cov[C_REPEAT]++;
		if (ref.m_bLengthCarryP2) cov[ref.m_bStopP2 ? C_STOP : C_LENCY]++;
	}
	if (ref.m_uOutputP1 == 15) cov[C_CLAMP_HI]++;
	if (ref.m_uOutputP1 == 0) cov[C_CLAMP_LO]++;
}

// one fabric clock
static void clock(int ce, int start)
{
	if (start && !start_lvl) {
		if (ref.m_uStateP1 == s14001a_ref::states::PLAY) cov[C_RESTART_PLAY]++;
		if (ce) cov[C_START_CE]++;
	}
	if (start && start_lvl && ce) cov[C_START_HELD]++;
	top->ce = ce; top->start = start; top->word = word_lvl;
	top->rom_q = rom[top->rom_a];
	top->clk = 0; top->eval(); top->clk = 1; top->eval();
	n_clk++;
	if (ce) {
		n_ce++;
		if (!ref.m_bPhase1) note_cov();
		ref.Clock();
	}
	if (start != start_lvl) ref.start_w(start);
	start_lvl = start;
	compare();
}

static void set_word(int w) { word_lvl = w & 0x3f; ref.data_w(word_lvl); }

static void fill_rom(rng &r)
{
	for (auto &b : rom) b = r.next() & 0xff;
	// a quarter of the control bytes with the stop bit, so words end; the word table stays fully random
}

static void finish(const char *what)
{
	printf("PASS %s: %llu clocks, %llu chip half-cycles, %llu compares\n", what, n_clk, n_ce, n_cmp);
	int holes = 0;
	for (int i = 0; i < C_NCOV; i++) {
		printf("  %-26s %llu\n", covname[i], cov[i]);
		if (!cov[i]) holes++;
	}
	printf("coverage holes: %d\n", holes);
	exit(holes ? 1 : 0);
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { fprintf(stderr, "usage: %s directed <seed> | rand <clocks> <seed>\n", argv[0]); return 2; }
	std::string mode = argv[1];
	top = new Vtb_top;
	rng r{0x9E3779B97F4A7C15ull ^ (unsigned long long)atoll(argv[argc - 1])};
	fill_rom(r);
	power_cycle();

	if (mode == "directed") {
		for (int w = 0; w < 64; w++) {
			if ((w & 7) == 0) { fill_rom(r); power_cycle(); }
			set_word(w);
			clock(0, 0);
			int hold = (w & 3) == 3 ? 7 : 0;                     // some words keep START high over several chip clocks
			clock(0, 1);
			for (int i = 0; i < hold; i++) clock(1, 1);
			clock(0, 0);
			long n = 0;
			while ((ref.m_bBusyP1 || ref.m_uStateP1 != s14001a_ref::states::IDLE) && n < 4000000) { clock(1, 0); clock(0, 0); n++; }
			if (w % 5 == 4) {                                      // restart mid-word, then let it run out
				set_word(63 - w); clock(0, 0); clock(0, 1); clock(0, 0);
				for (int i = 0; i < 3000; i++) { clock(1, 0); clock(0, 0); }
				set_word(w); clock(1, 1); clock(0, 0);
				for (int i = 0; i < 3000; i++) { clock(1, 0); clock(0, 0); }
			}
		}
		finish("directed");
	}
	if (mode == "rand") {
		unsigned long long n = atoll(argv[2]);
		int start = 0;
		while (n_clk < n) {
			unsigned x = r.next();
			int ce = (x & 3) == 0;
			if (!ce && (x >> 2) % 97 == 0) set_word(r.next());
			unsigned e = (x >> 9) % 5000;
			if (e == 0) start = 1;                                 // START rises (pulse or hold)
			else if (start && (x >> 22) % 3 == 0) start = 0;       // ... and falls a few clocks later
			if ((x >> 12) % 3000000 == 1) { if ((x >> 20) & 1) fill_rom(r); power_cycle(); start = 0; continue; }
			clock(ce, start);
		}
		finish("rand");
	}
	return 2;
}
