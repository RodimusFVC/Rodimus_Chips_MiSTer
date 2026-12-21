// tb_x2212.cpp — lockstep Verilator bench: x2212.sv vs the C++ transcription of MAME's x2212_device (x2212_ref.h).
//
// MAME copies the arrays in zero time on a store / recall edge; the RTL walks them in 257 clks (`busy`). The bench
// follows the RTL's interface contract: no bus access, no nv access and no store / recall edge while busy and none
// in the clk of an edge. Per clk the reference applies: store(!store_n), recall(!recall_n), bus write, nv write.
// The reference's e2prom bytes are compared as nibbles (MAME keeps 0xff bytes there: only the low 4 bits exist on the chip).
// Compared: busy (exact 257-clk window after each edge), dout (registered: sram[a] of the previous clk's address,
// skipped on a write clk), nv_dout (same for the E2 array), the written cells every clk, and both whole arrays after
// every copy, every 1024 idle clks and at the end.
//
// usage: tb [all|directed|random] [--seed S] [--cycles N] [--seeds K]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include "Vx2212.h"
#include "verilated.h"
#include "x2212_ref.h"

static uint64_t g_rs = 0x9E3779B97F4A7C15ull;
static uint64_t rnd() { g_rs ^= g_rs << 13; g_rs ^= g_rs >> 7; g_rs ^= g_rs << 17; return g_rs; }
static unsigned rn(unsigned n) { return (unsigned)(rnd() % n); }

struct Cov { uint64_t clks = 0, copies = 0, wr = 0, nvwr = 0, rd = 0, nvrd = 0, resets = 0, full = 0, nocs = 0; };
static Cov cov;
static uint64_t g_errs = 0;

struct Rig
{
    Vx2212 *top = new Vx2212;
    x2212_ref ref;
    uint64_t cyc = 0;
    std::string tag;
    int busy_left = 0;                       // expected busy clks still to come (after the current edge)
    unsigned long idle = 0;
    bool store_n = 1, recall_n = 1;

    void fail(const char *what, unsigned a, unsigned got, unsigned exp)
    {
        printf("DIVERGENCE cyc=%llu [%s] %s [%u] rtl=0x%x mame=0x%x\n", (unsigned long long)cyc, tag.c_str(), what, a, got, exp);
        if (++g_errs >= 12) { printf("too many divergences, stopping\n"); exit(1); }
    }

    void compare_arrays()
    {
        cov.full++;
        for (int i = 0; i < 256; i++)
        {
            if (top->x2212__DOT__sram[i] != (ref.m_sram[i] & 15)) fail("sram", i, top->x2212__DOT__sram[i], ref.m_sram[i] & 15);
            if (top->x2212__DOT__e2[i] != (ref.m_e2prom[i] & 15)) fail("e2", i, top->x2212__DOT__e2[i], ref.m_e2prom[i] & 15);
        }
    }

    bool busy() const { return top->busy; }

    // one clk. cs/we/a/din bus, nv port, pin levels (store_n / recall_n: levels, the stimulus keeps the contract)
    void step(bool rst, bool cs, bool we, unsigned a, unsigned din, bool nvw, unsigned nva, unsigned nvd, bool s_n, bool r_n)
    {
        bool busy_before = top->busy;
        top->rst = rst; top->cs = cs; top->we = we; top->a = a; top->din = din;
        top->nv_we = nvw; top->nv_a = nva; top->nv_din = nvd; top->store_n = s_n; top->recall_n = r_n;
        top->clk = 0; top->eval();

        unsigned exp_dout = ref.read(a), exp_nv = ref.m_e2prom[nva] & 15;     // value before this clk's events
        unsigned ops0 = ref.m_ops;
        if (rst) { ref.reset(); cov.resets++; busy_left = 0; }        // rst touches the edge detectors / copy engine only
        else { ref.store(!s_n); ref.recall(!r_n); }
        if (cs && we) { ref.write(a, din); cov.wr++; }
        if (!cs && we) cov.nocs++;
        if (nvw) { ref.m_e2prom[nva] = nvd & 0xf; cov.nvwr++; }
        bool edge = ref.m_ops != ops0;
        if (edge) { if (ref.m_ops - ops0 != 1) fail("two copies in one clk", 0, 0, 0); busy_left = 257; cov.copies++; }

        top->clk = 1; top->eval(); top->clk = 0; top->eval();
        cyc++; cov.clks++;

        // busy window: high after the edge clk t and after t+1 .. t+256 (257 observations), low after t+257
        bool exp_busy = busy_left > 0;
        if (busy_left > 0) busy_left--;
        if (top->busy != exp_busy) fail("busy", 0, top->busy, exp_busy);

        if (!busy_before && !edge && !rst)
        {
            if (!(cs && we) && top->dout != exp_dout) fail("dout", a, top->dout, exp_dout);
            if (!nvw && top->nv_dout != exp_nv) fail("nv_dout", nva, top->nv_dout, exp_nv);
            if (!(cs && we)) cov.rd++;
            if (!nvw) cov.nvrd++;
            if (top->x2212__DOT__sram[a] != (ref.m_sram[a] & 15)) fail("sram[a]", a, top->x2212__DOT__sram[a], ref.m_sram[a] & 15);
            if (top->x2212__DOT__e2[nva] != (ref.m_e2prom[nva] & 15)) fail("e2[nva]", nva, top->x2212__DOT__e2[nva], ref.m_e2prom[nva] & 15);
        }
        if (busy_before && !top->busy) compare_arrays();
        else if (!top->busy && !edge && (++idle & 1023) == 0) compare_arrays();
    }
};

struct Prm { int p_bus = 4, p_nv = 50, p_pin = 600, p_rst = 0, amask = 255, junk = 8; bool dmode = 0; };

static void run(Rig &r, Prm &p, uint64_t clks)
{
    for (uint64_t i = 0; i < clks; i++)
    {
        bool busy = r.busy();
        bool cs = 0, we = 0, nvw = 0, rst = 0;
        unsigned a = rn(256) & p.amask, din = rn(16), nva = rn(256) & (p.amask | (rn(4) ? 0 : 255)), nvd = rn(16);
        if (p.dmode) { a &= 7; nva &= 7; }
        bool s_n = r.store_n, r_n = r.recall_n;
        // pin changes: releases are free; a falling edge only when idle, one pin at a time, and it takes the clk
        bool trig = false;
        if (p.p_pin && rn(p.p_pin) == 0)
        {
            if (!s_n) s_n = 1; else if (!busy) { s_n = 0; trig = true; }
        }
        else if (p.p_pin && rn(p.p_pin) == 0)
        {
            if (!r_n) r_n = 1; else if (!busy) { r_n = 0; trig = true; }
        }
        // a pin held low across the idle period must not re-trigger: levels only fall through the branches above
        if (!trig && !busy && p.p_rst && rn(p.p_rst) == 0) { rst = 1; s_n = 1; r_n = 1; }
        if (!busy && !trig)
        {
            if (rn(p.p_bus) == 0) { cs = 1; we = rn(2); }
            else if (p.junk && rn(p.junk) == 0) { cs = rn(2); we = 1; }       // strobes without cs
            if (cs && !we && rn(2)) { we = 0; }
            if (p.p_nv && rn(p.p_nv) == 0) nvw = 1;
        }
        if (busy || trig) { cs = 0; we = 0; nvw = 0; }
        if (busy && p.junk && rn(p.junk) == 0) { cs = 0; we = 0; }
        r.store_n = s_n; r.recall_n = r_n;
        r.step(rst, cs, we, a, din, nvw, nva, nvd, s_n, r_n);
    }
}

static void directed()
{
    Rig r; r.tag = "directed";
    Prm p;
    // fill the SRAM with a pattern, store, scribble, recall, scribble, store again; with and without nv writes in between
    for (int variant = 0; variant < 24; variant++)
    {
        r.tag = "directed v" + std::to_string(variant);
        unsigned pat = rn(16);
        for (int a = 0; a < 256; a++) { r.step(0, 1, 1, a, (a ^ pat) & 15, 0, 0, 0, r.store_n, r.recall_n); }
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 0, 1); r.store_n = 0;                  // store
        for (int t = 0; t < 270; t++) r.step(0, 0, 0, rn(256), 0, 0, rn(256), 0, 0, 1);
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 1, 1); r.store_n = 1;
        for (int a = 0; a < 256; a++) r.step(0, 1, 1, a, rn(16), 0, 0, 0, 1, 1);
        if (variant & 1) for (int a = 0; a < 256; a += 1 + (variant & 6)) r.step(0, 0, 0, 0, 0, 1, a, rn(16), 1, 1);
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 1, 0); r.recall_n = 0;                 // recall
        for (int t = 0; t < 270; t++) r.step(0, 0, 0, rn(256), 0, 0, rn(256), 0, 1, 0);
        for (int a = 0; a < 256; a++) r.step(0, 0, 0, a, 0, 0, a, 0, 1, 0);
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 1, 1); r.recall_n = 1;
        for (int a = 0; a < 256; a++) r.step(0, 0, 0, a, 0, 0, a, 0, 1, 1);
        // level held low: no retrigger; then held low through a reset's release
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 0, 1); r.store_n = 0;
        for (int t = 0; t < 600; t++) r.step(0, 0, 0, rn(256), 0, 0, rn(256), 0, 0, 1);
        r.step(0, 0, 0, 0, 0, 0, 0, 0, 1, 1); r.store_n = 1;
        for (int t = 0; t < 4; t++) r.step(0, 0, 0, 0, 0, 0, 0, 0, 1, 1);
    }
    r.compare_arrays();
    Prm q; q.dmode = 1; q.p_pin = 300; q.p_bus = 2; r.tag = "directed small-address"; run(r, q, 600000);
}

static void random_suite(uint64_t seed, uint64_t cycles)
{
    Rig r; r.tag = "random seed " + std::to_string(seed);
    g_rs = 0x9E3779B97F4A7C15ull ^ (seed * 0xD1B54A32D192ED03ull); for (int i = 0; i < 8; i++) rnd();
    uint64_t done = 0;
    while (done < cycles)
    {
        Prm p;
        p.p_bus = 1 + rn(12); p.p_nv = rn(3) ? 20 + rn(200) : 0; p.p_pin = rn(8) ? 80 + rn(2000) : 0; p.p_rst = rn(3) ? 0 : 3000 + rn(30000);
        p.amask = rn(2) ? 255 : (1 << (1 + rn(8))) - 1; p.junk = rn(4) ? 4 + rn(10) : 0; p.dmode = rn(5) == 0;
        uint64_t n = 4000 + rn(40000);
        run(r, p, n); done += n;
    }
    r.compare_arrays();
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
    if (suite == "all" || suite == "directed") { directed(); printf("  directed done\n"); }
    if (suite == "all" || suite == "random") for (uint64_t s = 0; s < seeds; s++) random_suite(seed + s, cycles);
    printf("clocks %llu, divergences %llu\n", (unsigned long long)cov.clks, (unsigned long long)g_errs);
    printf("coverage: bus writes %llu, nv writes %llu, compared reads: bus %llu nv %llu, full array compares %llu, resets %llu, strobes without cs %llu, copies %llu\n",
           (unsigned long long)cov.wr, (unsigned long long)cov.nvwr, (unsigned long long)cov.rd, (unsigned long long)cov.nvrd, (unsigned long long)cov.full,
           (unsigned long long)cov.resets, (unsigned long long)cov.nocs, (unsigned long long)cov.copies);
    return g_errs ? 1 : 0;
}
