// tb_mm5837.cpp — lockstep Verilator bench: mm5837.sv vs the C++ transcription of MAME's mm5837_source (mm5837_ref.h).
// Per clk the same rst / ce go to both; compared every clk: `out` vs the last value clock() returned (1 after reset: bit 16
// of 0x1ffff) and the whole shift register. Suites: period (one full sequence from reset: the reference must return to
// 0x1ffff after exactly 131071 shifts through 131071 distinct non-zero states, the RTL with it), every-clk ce, random ce rates, resets (also with ce on the reset
// clk, which rst wins). Also prints MAME's frequency() table for the README.
//
// usage: tb [all|period|random|freq] [--seed S] [--cycles N] [--seeds K]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include "Vmm5837.h"
#include "verilated.h"
#include "mm5837_ref.h"

static uint64_t g_rs = 0x9E3779B97F4A7C15ull;
static uint64_t rnd() { g_rs ^= g_rs << 13; g_rs ^= g_rs >> 7; g_rs ^= g_rs << 17; return g_rs; }
static unsigned rn(unsigned n) { return (unsigned)(rnd() % n); }

static uint64_t g_errs = 0, g_clks = 0, g_shifts = 0, g_resets = 0, g_ones = 0, g_zero_visits = 0, g_cycles = 0;

struct Rig
{
    Vmm5837 *top = new Vmm5837;
    mm5837_source ref;
    unsigned last = 1;                     // value of the last clock() call (reset: bit 16 of 0x1ffff)
    uint64_t cyc = 0, since_reset = 0;
    std::string tag;

    void step(bool rst, bool ce)
    {
        top->rst = rst; top->ce = ce; top->clk = 0; top->eval();
        if (rst) { ref.reset(); last = 1; since_reset = 0; g_resets++; }
        else if (ce)
        {
            last = ref.clock(); g_shifts++; since_reset++; g_ones += last;
            if ((ref.m_shift & 0x1ffff) == 0) g_zero_visits++;
            if ((ref.m_shift & 0x1ffff) == 0x1ffff) g_cycles++;
        }
        top->clk = 1; top->eval(); top->clk = 0; top->eval();
        cyc++; g_clks++;
        if (top->out != last || top->mm5837__DOT__shift != (ref.m_shift & 0x1ffff))
        {
            printf("DIVERGENCE cyc=%llu [%s] out rtl=%u mame=%u shift rtl=0x%05x mame=0x%05x\n", (unsigned long long)cyc, tag.c_str(),
                   (unsigned)top->out, last, (unsigned)top->mm5837__DOT__shift, ref.m_shift & 0x1ffff);
            if (++g_errs >= 12) { printf("too many divergences, stopping\n"); exit(1); }
        }
    }
};

static void period()
{
    Rig r; r.tag = "period";
    r.step(1, 0);
    uint64_t n = 0, distinct = 0; std::vector<bool> seen(1 << 17, false);
    seen[0x1ffff] = true; distinct = 1;
    do { r.step(0, 1); n++; unsigned st = r.ref.m_shift & 0x1ffff; if (!seen[st]) { seen[st] = true; distinct++; } }
    while ((r.ref.m_shift & 0x1ffff) != 0x1ffff && n < 1000000);
    printf("  period: back to 0x1ffff after %llu shifts, %llu distinct states, all-zero state visited: %s\n", (unsigned long long)n, (unsigned long long)distinct, seen[0] ? "YES" : "no");
    if (n != 131071 || distinct != 131071 || seen[0]) { printf("DIVERGENCE period %llu / %llu distinct / zero %d (expect 131071 / 131071 / no)\n", (unsigned long long)n, (unsigned long long)distinct, (int)seen[0]); g_errs++; }
    for (int k = 0; k < 3 * 131072; k++) r.step(0, 1);                    // three more full sequences
}

static void random_suite(uint64_t seed, uint64_t cycles)
{
    Rig r; r.tag = "random seed " + std::to_string(seed);
    g_rs = 0x9E3779B97F4A7C15ull ^ (seed * 0xD1B54A32D192ED03ull); for (int i = 0; i < 8; i++) rnd();
    r.step(1, 0);
    uint64_t done = 0;
    while (done < cycles)
    {
        int mode = rn(5), p = 1 + rn(64), div = 1 + rn(200);
        uint64_t n = 10000 + rn(400000), pr = rn(3) ? 0 : 500 + rn(100000);
        for (uint64_t i = 0; i < n; i++)
        {
            bool ce = mode == 0 ? 1 : mode == 1 ? (i % div == 0) : mode == 2 ? (rn(p) == 0) : mode == 3 ? (rn(2) != 0) : (rn(1000) == 0);
            bool rst = pr && rn(pr) == 0;
            r.step(rst, ce || (rst && rn(2)));
        }
        done += n;
    }
}

static void freq()
{
    printf("  MAME mm5837_source::frequency(vdd), Hz:\n");
    for (double v = -6.2; v >= -15.0001; v -= 0.1) printf("   %5.1f V  %6u\n", v, mm5837_source::frequency(v));
}

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    std::string suite = "all"; uint64_t cycles = 25000000, seed = 1, seeds = 8;
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--cycles") && i + 1 < argc) cycles = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--seeds") && i + 1 < argc) seeds = strtoull(argv[++i], 0, 0);
        else suite = argv[i];
    }
    if (suite == "all" || suite == "period") period();
    if (suite == "all" || suite == "random") for (uint64_t s = 0; s < seeds; s++) random_suite(seed + s, cycles);
    if (suite == "freq") freq();
    printf("clocks %llu, shifts %llu, divergences %llu\n", (unsigned long long)g_clks, (unsigned long long)g_shifts, (unsigned long long)g_errs);
    printf("coverage: resets %llu, output ones %llu (%.3f), visits of the all-zero state %llu, returns to 0x1ffff %llu\n",
           (unsigned long long)g_resets, (unsigned long long)g_ones, g_shifts ? (double)g_ones / g_shifts : 0.0, (unsigned long long)g_zero_visits, (unsigned long long)g_cycles);
    return g_errs ? 1 : 0;
}
