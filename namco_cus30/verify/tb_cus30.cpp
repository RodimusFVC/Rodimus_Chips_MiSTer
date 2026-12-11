// tb_cus30.cpp -- namco_cus30 RTL in lockstep with the reference (ref_cus30.h = MAME's own CUS30 code).
//
//   Vtb_top directed <seed>          short scripted cases (waves, noise, mono rule, counter read, both clocks)
//   Vtb_top rand <samples> <seed>    random register / wave RAM traffic, random cen spacing, power cycles
//
// Per output sample: bus traffic only between samples (the reference applies a write at a sample boundary), then 8 cen
// pulses 3-40 clocks apart. Every sample: snd_l / snd_r against the reference's sums (1/1024 steps). Reads: register
// window against the reference's cus30_r (register +5 = waveform step), wave RAM / RAM against a byte model.
// Exit 0 + "PASS" only with 0 mismatches and every coverage counter above zero.
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_cus30.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <random>

static Vtb_top *t;
static uint64_t clks = 0, mism = 0, cmps = 0;
static std::mt19937_64 rng;
static unsigned rnd(unsigned n) { return n ? (unsigned)(rng() % n) : 0; }

static void tick()
{
	t->clk = 0; t->eval();
	t->clk = 1; t->eval();
	clks++;
}

struct Model {
	std::unique_ptr<namco_cus30_device> ref;
	uint8_t ram[1024];
	bool stereo = true, k24 = false;
	void power(bool st, bool clk24_)
	{
		stereo = st; k24 = clk24_;
		ref = std::make_unique<namco_cus30_device>(stereo, k24 ? 24000 : 12000);
		memcpy(ref->m_waveram, ram, 256);           // wave RAM keeps its contents across the RTL's rst
	}
} M;

enum { C_SMP, C_NZ_SMP, C_NOISE_STEP, C_NOISE_FLIP, C_NOISE_OUT, C_MONO_HOLD, C_LV_ONLY, C_RV_ONLY, C_RD_POS, C_RD_REG,
       C_RD_WAVE, C_RD_RAM, C_WR_REG, C_WR_WAVE, C_POWER, C_K24, C_MONO, C_STEREO, C_WRAP, N_COV };
static const char *cov_name[N_COV] = { "samples", "nonzero samples", "noise steps", "noise flips", "noise output",
	"mono rv-only hold", "lv-only voice", "rv-only voice", "reg+5 reads", "reg reads", "wave reads", "ram reads",
	"reg writes", "wave writes", "power cycles", "clk24 samples", "mono samples", "stereo samples", "phase wraps" };
static uint64_t cov[N_COV];

static void idle_bus() { t->cs = 0; t->rnw = 1; }

static void bus_write(unsigned a, unsigned d)
{
	t->cs = 1; t->rnw = 0; t->addr = a; t->din = d;
	tick();
	idle_bus();
	M.ram[a] = d;
	if (a < 0x100) { M.ref->m_waveram[a] = d; cov[C_WR_WAVE]++; }
	else if (a < 0x140) { M.ref->cus30_w(a - 0x100, d); cov[C_WR_REG]++; }
}

static void bus_read(unsigned a)
{
	t->cs = 1; t->rnw = 1; t->addr = a;
	tick();                                         // dout registered from this clock's address
	idle_bus();
	unsigned got = t->dout, exp;
	if (a >= 0x100 && a < 0x140) {
		exp = M.ref->cus30_r(a - 0x100);
		cov[(a & 7) == 5 ? C_RD_POS : C_RD_REG]++;
	} else {
		exp = M.ram[a];
		cov[a < 0x100 ? C_RD_WAVE : C_RD_RAM]++;
	}
	cmps++;
	if (got != exp) {
		if (mism < 20) printf("MISMATCH read %03X: rtl %02X ref %02X (clk %llu)\n", a, got, exp, (unsigned long long)clks);
		mism++;
	}
}

static void power(bool st, bool k24)
{
	t->stereo = st; t->clk24 = k24; t->cen = 0; idle_bus();
	t->rst = 1; tick(); tick(); t->rst = 0;
	M.power(st, k24);
	cov[C_POWER]++;
}

static int32_t sx13(unsigned v) { return (int32_t)((v & 0x1FFF) ^ 0x1000) - 0x1000; }

static void coverage_of_voices()
{
	for (int v = 0; v < 8; v++) {
		auto &c = M.ref->m_channel_list[v];
		if (c.noise_sw) continue;
		if (c.volume[0] && !c.volume[1]) cov[C_LV_ONLY]++;
		if (!c.volume[0] && c.volume[1]) { cov[C_RV_ONLY]++; if (!M.stereo) cov[C_MONO_HOLD]++; }
	}
}

static void run_sample(unsigned gap_lo, unsigned gap_hi)
{
	uint32_t ctr0[8]; int32_t st0[8], seed0[8];
	for (int v = 0; v < 8; v++) { ctr0[v] = M.ref->m_channel_list[v].counter; st0[v] = M.ref->m_channel_list[v].noise_state; seed0[v] = M.ref->m_channel_list[v].noise_seed; }
	coverage_of_voices();
	bool got_sample = false;
	for (int k = 0; k < 8; k++) {
		t->cen = 1; tick(); t->cen = 0;
		unsigned g = gap_lo + rnd(gap_hi - gap_lo + 1);
		for (unsigned j = 0; j < g; j++) { tick(); if (t->sample) got_sample = true; }
	}
	int32_t l, r;
	M.ref->step(l, r);
	for (int v = 0; v < 8; v++) {
		auto &c = M.ref->m_channel_list[v];
		if (c.noise_seed != seed0[v]) cov[C_NOISE_STEP]++;
		if (c.noise_state != st0[v]) cov[C_NOISE_FLIP]++;
		if (c.noise_sw && (c.volume[0] || c.volume[1])) cov[C_NOISE_OUT]++;
		if ((c.counter >> 24) != (ctr0[v] >> 24) || c.counter < ctr0[v]) cov[C_WRAP]++;
	}
	cov[C_SMP]++; if (l || r) cov[C_NZ_SMP]++;
	cov[M.k24 ? C_K24 : (M.stereo ? C_STEREO : C_MONO)]++;
	if (M.k24) cov[M.stereo ? C_STEREO : C_MONO]++;
	cmps++;
	int32_t gl = sx13(t->snd_l), gr = sx13(t->snd_r);
	if (!got_sample || gl != l || gr != r) {
		if (mism < 20) printf("MISMATCH sample %llu: rtl %d %d ref %d %d%s (stereo %d clk24 %d)\n", (unsigned long long)cov[C_SMP],
		                      gl, gr, l, r, got_sample ? "" : " (no sample pulse)", M.stereo, M.k24);
		mism++;
	}
}

// random register byte biased toward musical / noisy settings
static unsigned rand_reg_byte(unsigned off)
{
	switch (off & 7) {
	case 0: return rnd(4) ? rnd(16) : rnd(256);
	case 4: return (rnd(3) == 0 ? 0x80 : 0) | (rnd(4) ? rnd(16) : 0) | (rnd(8) == 0 ? (rnd(8) << 4) : 0);
	case 1: return (rnd(16) << 4) | (rnd(3) ? rnd(2) : rnd(16));
	default: return rnd(256);
	}
}

static void traffic(unsigned n)
{
	for (unsigned k = 0; k < n; k++) {
		unsigned p = rnd(100);
		if (p < 45) { unsigned a = 0x100 + rnd(64); bus_write(a, rand_reg_byte(a)); }
		else if (p < 70) bus_write(rnd(256), rnd(256));
		else if (p < 78) bus_write(0x140 + rnd(0x2C0), rnd(256));
		else if (p < 90) bus_read(0x100 + rnd(8) * 8 + 5);
		else if (p < 95) bus_read(0x100 + rnd(64));
		else             bus_read(rnd(1024));
	}
}

static int finish(const char *what)
{
	int holes = 0;
	for (int k = 0; k < N_COV; k++) if (!cov[k]) holes++;
	printf("%s: %llu clocks, %llu compares, %llu mismatches, %d / %d coverage holes\n", what,
	       (unsigned long long)clks, (unsigned long long)cmps, (unsigned long long)mism, holes, N_COV);
	for (int k = 0; k < N_COV; k++) printf("  %-18s %llu\n", cov_name[k], (unsigned long long)cov[k]);
	if (mism || holes) { printf("FAIL\n"); return 1; }
	printf("PASS\n");
	return 0;
}

static void directed()
{
	for (int mode = 0; mode < 4; mode++) {
		bool st = mode != 1, k24 = mode >= 2;
		power(st, k24);
		for (int a = 0; a < 256; a++) bus_write(a, (a * 37 + mode) & 0xFF);
		// voice 0: wave 3 both volumes; voice 1: left only; voice 2: right only (mono: phase held)
		bus_write(0x100, 15); bus_write(0x101, 0x30); bus_write(0x102, 0x12); bus_write(0x103, 0x34); bus_write(0x104, 9);
		bus_write(0x108, 7);  bus_write(0x109, 0x51); bus_write(0x10A, 0x00); bus_write(0x10B, 0x80);
		bus_write(0x113, 0xFF); bus_write(0x112, 0x40); bus_write(0x114, 12);
		// voice 4 noise (switch in voice 3's +4), frequency low byte 0xC5
		bus_write(0x11C, 0x80); bus_write(0x120, 10); bus_write(0x124, 6); bus_write(0x123, 0xC5);
		// voice 0 noise via voice 7 +4, then off again
		for (int s = 0; s < 400; s++) {
			if (s == 100) bus_write(0x13C, 0x83);
			if (s == 200) bus_write(0x13C, 0x03);
			if (s % 50 == 0) bus_read(0x105), bus_read(0x10D), bus_read(0x115), bus_read(0x104), bus_read(0x42), bus_read(0x200);
			run_sample(3, 20);
		}
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { fprintf(stderr, "usage: Vtb_top directed <seed> | rand <samples> <seed>\n"); return 2; }
	t = new Vtb_top;
	std::string mode = argv[1];
	memset(M.ram, 0, sizeof(M.ram));
	t->clk = 0; t->rst = 1; t->cen = 0; t->stereo = 1; t->clk24 = 0; idle_bus(); t->addr = 0; t->din = 0;
	tick(); tick();
	if (mode == "directed") {
		rng.seed(strtoull(argv[2], nullptr, 0));
		directed();
		return finish("directed");
	}
	if (mode == "rand" && argc >= 4) {
		uint64_t n = strtoull(argv[2], nullptr, 0);
		rng.seed(strtoull(argv[3], nullptr, 0));
		power(true, false);
		for (uint64_t s = 0; s < n; s++) {
			if (rnd(20000) == 0) power(rnd(3) != 0, rnd(3) == 0);
			if (rnd(4) == 0) traffic(1 + rnd(rnd(8) == 0 ? 40 : 4));
			if (rnd(64) == 0) run_sample(3, 3);         // tightest cen spacing
			else run_sample(3, rnd(10) == 0 ? 40 : 31);
		}
		return finish("rand");
	}
	fprintf(stderr, "bad mode\n");
	return 2;
}
