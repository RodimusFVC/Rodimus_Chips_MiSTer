// tb_cem3394.cpp -- lockstep Verilator bench: cem3394.sv vs the fixed-point chip model (cem_fix.h, which runs the
// generated straight-line micro-programs of cem_prog.h over the micro-op semantics of cem_prims.h).
//
// Every clk both get the same inputs (settled with clk low before the rising edge) and are compared:
//   outputs  smp, voice_out[], mono_out, cal_max, cal_tick, cal_active, ovf
//   state    on every smp: all 128 registers of every voice (RAM copy A) vs the model's R[v][r]
// The fixed model is itself judged against the double-precision MAME transcription (cem_ref.h) by snr_cem / ctrl_acc.
//
// usage: tb_cem3394 [exh|rand|all] [--seed S] [--clocks N] [--seeds K]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include "Vcem3394.h"
#include "verilated.h"
#include "cem_fix.h"

#ifndef VOICES
#define VOICES 6
#endif

struct Rig {
    Vcem3394 *top;
    cem_fix mdl;
    uint64_t cyc = 0, errs = 0, rs = 0x9E3779B97F4A7C15ull;
    uint64_t n_smp = 0, n_tick = 0, n_ovf_drop = 0, n_writes = 0, n_cmp = 0;
    std::string tag;
    Rig() : top(new Vcem3394), mdl(VOICES) {}
    uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

    void fail(const char *what, int idx, long long got, long long exp) {
        printf("DIVERGENCE cyc=%llu [%s] %s[%d] rtl=%lld model=%lld\n", (unsigned long long)cyc, tag.c_str(), what, idx, got, exp);
        if (++errs >= 12) { printf("too many divergences, stopping\n"); exit(1); }
    }

    void reset() {
        top->clk = 0; top->rst = 1; top->wr = 0; top->voice = 0; top->rsel = 0; top->dac = 0; top->ext_in = 0;
        top->cal_restart = 0; top->cal_stop = 0;
        for (int i = 0; i < 3; i++) { top->clk = 0; top->eval(); top->clk = 1; top->eval(); }
        top->clk = 0; top->rst = 0; top->eval();
        mdl.reset(); cyc = 0;
    }

    int16_t rtl_voice(int v) {
        const uint8_t *p = (const uint8_t *)&top->voice_out;                // little-endian packed vector
        return (int16_t)(p[2 * v] | (p[2 * v + 1] << 8));
    }

    void check_state() {
        for (int v = 0; v < VOICES; v++)
            for (int r = 0; r < 128; r++) {
                int64_t g = (int64_t)(top->cem3394__DOT__ramA[v * 128 + r] & 0xFFFFFFFFFULL);
                if (g & (1LL << 35)) g -= (1LL << 36);
                n_cmp++;
                if (g != mdl.R[v][r]) fail("R", v * 128 + r, g, mdl.R[v][r]);
            }
    }

    void step(bool wr, int voice, int reg, int dac, int ext, bool cr, bool cs) {
        top->wr = wr; top->voice = voice; top->rsel = reg; top->dac = dac; top->ext_in = (int16_t)ext;
        top->cal_restart = cr; top->cal_stop = cs;
        top->clk = 0; top->eval();
        top->clk = 1; top->eval();
        bool ovf_pre = mdl.ovf;
        mdl.clk(wr, voice, reg, dac, ext, cr, cs);
        if (!ovf_pre && mdl.ovf) n_ovf_drop++;
        if (wr && voice < VOICES) n_writes++;
        cyc++;
        if ((bool)top->smp != mdl.smp) fail("smp", 0, top->smp, mdl.smp);
        for (int v = 0; v < VOICES; v++) if (rtl_voice(v) != mdl.voice_out[v]) fail("voice_out", v, rtl_voice(v), mdl.voice_out[v]);
        if ((int16_t)top->mono_out != mdl.mono_out) fail("mono_out", 0, (int16_t)top->mono_out, mdl.mono_out);
        if ((int64_t)top->cal_max != mdl.cal_max) fail("cal_max", 0, top->cal_max, mdl.cal_max);
        if ((bool)top->cal_tick != mdl.cal_tick) fail("cal_tick", 0, top->cal_tick, mdl.cal_tick);
        if ((bool)top->cal_active != mdl.cal_active) fail("cal_active", 0, top->cal_active, mdl.cal_active);
        if ((bool)top->ovf != mdl.ovf) fail("ovf", 0, top->ovf, mdl.ovf);
        if (mdl.cal_tick) n_tick++;
        if (mdl.smp) { n_smp++; check_state(); }
    }

    // ---- scenarios -------------------------------------------------------------------------------------------
    void idle(long n, int ext = 0) { for (long i = 0; i < n; i++) step(0, 0, 0, 0, ext, 0, 0); }

    // every code of every register, one write per frame (voice rotates); each followed by a full frame
    void exhaustive() {
        tag = "exh";
        reset();
        idle(1024 + 8 * 1000 * VOICES + 1000);                       // RAM clear + init jobs
        for (int reg = 0; reg < 8; reg++)
            for (int code = 0; code < 4096; code++) {
                int v = (code + reg) % VOICES;
                step(1, v, reg, code, (int)(rnd() & 0xFFFF) - 32768, 0, 0);
                for (int i = 1; i < 1000; i++) step(0, 0, 0, 0, 0, 0, 0);
            }
        printf("exh: %llu clk, %llu smp, %llu state words compared, %llu divergences\n", (unsigned long long)cyc,
               (unsigned long long)n_smp, (unsigned long long)n_cmp, (unsigned long long)errs);
    }

    // directed: FIFO filled to exactly 32 during the init jobs (no pops); a write on the very clk of the first pop must be
    // accepted (the pop frees a slot on that edge), a write the clk before must be dropped with ovf set (separate run)
    void fifo_edge(int before) {
        tag = before ? "fifo_edge_drop" : "fifo_edge_pop";
        reset();
        for (int i = 0; i < 32; i++) step(1, i % VOICES, i % 8, 1000 + i, 0, 0, 0);
        long tgt = 1024 + 8 * VOICES * 1000L;                       // clk index of the first non-init frame start
        while ((long)cyc < tgt - 1) step(0, 0, 0, 0, 0, 0, 0);
        if (before) { step(1, 0, 3, 1234, 0, 0, 0); step(0, 0, 0, 0, 0, 0, 0); }
        else        { step(0, 0, 0, 0, 0, 0, 0); step(1, 0, 3, 1234, 0, 0, 0); }
        idle(40 * 1000);
        printf("%s: ovf=%d, %llu divergences\n", tag.c_str(), (int)mdl.ovf, (unsigned long long)errs);
    }

    // directed: every voice loud (max gain, open filter, tri + saw, pulse, external input toggling) so the mono sum
    // saturates; counts saturated mono samples
    void loud() {
        tag = "loud";
        reset();
        long sat = 0, vsat = 0;
        int sets[5][2] = {{1, 4095}, {3, 0}, {7, 2560}, {4, 2048}, {0, 3000}};
        for (int k = 0; k < 5; k++)
            for (int v = 0; v < VOICES; v++) {
                step(1, v, sets[k][0], sets[k][1], 0, 0, 0);
                idle(30);
            }
        idle(1024 + 8 * VOICES * 1000 + 2000);
        for (long i = 0; i < 150000; i++) {
            step(0, 0, 0, 0, ((i / 37) & 1) ? 32767 : -32768, 0, 0);
            if (mdl.smp) {
                if (mdl.mono_out == 32767 || mdl.mono_out == -32768) sat++;
                for (int v = 0; v < VOICES; v++) if (mdl.voice_out[v] == 32767 || mdl.voice_out[v] == -32768) vsat++;
            }
        }
        printf("loud: %ld saturated mono samples, %ld saturated voice samples, %llu divergences\n", sat, vsat, (unsigned long long)errs);
    }

    // directed: calibration restart + stop on the same clk (stop wins), with a live source; then a plain restart
    void cal_both() {
        tag = "cal_both";
        reset();
        step(1, 0, 1, 4000, 0, 0, 0); idle(30);
        step(1, 0, 0, 2048, 0, 0, 0);
        idle(1024 + 8 * VOICES * 1000 + 3000);
        step(0, 0, 0, 0, 0, 1, 1);
        idle(3000);
        bool a1 = mdl.cal_active;
        step(0, 0, 0, 0, 0, 1, 0);
        idle(3000);
        printf("cal_both: after stop+restart active=%d, after restart active=%d (cal_max=%lld), %llu divergences\n",
               (int)a1, (int)mdl.cal_active, (long long)mdl.cal_max, (unsigned long long)errs);
    }

    int pick_code() {
        switch (rnd() % 6) {
        case 0: return 2048;
        case 1: return (int)(rnd() % 8);
        case 2: return 4095 - (int)(rnd() % 8);
        case 3: return 3320 + (int)(rnd() % 16);               // around the final-gain threshold
        case 4: return 960 + (int)(rnd() % 8) - 4 + 2048 - 960 + (int)(rnd() % 2) * 0;   // near the resonance threshold
        default: return (int)(rnd() & 0xFFF);
        }
    }

    void random_run(long clocks, int mode) {
        tag = "rand" + std::to_string(mode);
        reset();
        int ext = 0;
        for (long i = 0; i < clocks; i++) {
            bool wr = false; int v = 0, r = 0, d = 0;
            uint64_t x = rnd();
            int rate = mode == 0 ? 700 : mode == 1 ? 30 : mode == 2 ? 4000 : 900;      // 1 / rate per clk: sparse, burst (overflow), very sparse
            if ((x % rate) == 0) { wr = true; v = (int)((x >> 20) % 8); r = (int)((x >> 24) % 8); d = pick_code(); }
            if (mode == 1 && (x >> 40) % 64 == 0) wr = true;           // arbitrary-voice garbage bursts
            if (wr && (x >> 50) % 4 != 0) v = (int)((x >> 30) % VOICES);
            if ((x >> 30) % 500 == 0) ext = (int)(rnd() & 0xFFFF) - 32768;
            bool cr = ((x >> 44) % (mode == 3 ? 500 : 3000)) == 0, cs = (((x >> 52) % (mode == 3 ? 500 : 40000)) == 0 || (mode == 3 && cr && (x >> 62) == 0)) && mode != 2;
            if (i == 3000000 && mode == 2) cs = true;
            step(wr, v, r, d, ext, cr, cs);
        }
        printf("%s: %llu clk, %llu smp, %llu writes accepted, %llu ovf-first, %llu cal_tick, %llu state words, %llu divergences\n",
               tag.c_str(), (unsigned long long)cyc, (unsigned long long)n_smp, (unsigned long long)n_writes,
               (unsigned long long)n_ovf_drop, (unsigned long long)n_tick, (unsigned long long)n_cmp, (unsigned long long)errs);
    }
};

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    std::string what = "all";
    long clocks = 6000000; int seeds = 3; uint64_t seed = 1;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) seed = strtoull(argv[++i], 0, 0);
        else if (a == "--clocks" && i + 1 < argc) clocks = atol(argv[++i]);
        else if (a == "--seeds" && i + 1 < argc) seeds = atoi(argv[++i]);
        else if (a[0] != '-') what = a;
    }
    int total = 0;
    if (what == "exh" || what == "all") { Rig r; r.exhaustive(); total += (int)r.errs; }
    if (what == "cal" || what == "all") { Rig r; r.cal_both(); total += (int)r.errs; }
    if (what == "loud" || what == "all") { Rig r; r.loud(); total += (int)r.errs; }
    if (what == "fifo" || what == "all") for (int b = 0; b < 2; b++) { Rig r; r.fifo_edge(b); total += (int)r.errs; }
    if (what == "rand" || what == "all")
        for (int s = 0; s < seeds; s++)
            for (int m = 0; m < 4; m++) {
                Rig r; r.rs = 0x9E3779B97F4A7C15ull ^ ((seed + s) * 0xD1B54A32D192ED03ull) ^ (uint64_t)m;
                r.random_run(clocks, m); total += (int)r.errs;
            }
    printf(total ? "FAIL: %d divergences\n" : "PASS: 0 divergences\n", total);
    return total != 0;
}
