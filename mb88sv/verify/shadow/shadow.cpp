// Copyright (C) 2026 Rodimus
// Shadow driver: old mb88 vs mb88sv, same pins, every clock.  shadow <clocks> <seed>  (rom.hex in the cwd)
// Pins change at random with random hold times (ports, K, INT, TC, SI, standby, SC); ena every 1-6 clocks with jitter;
// reset (sometimes with ram_clr) at the start and now and then mid-run. Compared every clock: all outputs, the ROM
// address and the core registers; the data RAM every 1000 clocks and at the end.
#include "Vshadow_tb.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

static uint64_t rs;
static uint32_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)rs; }

int main(int argc, char **argv) {
    long clocks = argc > 1 ? atol(argv[1]) : 1000000;
    rs = argc > 2 ? strtoull(argv[2], 0, 0) * 0x9E3779B97F4A7C15ull + 1 : 1;
    Verilated::commandArgs(argc, argv);
    Vshadow_tb *t = new Vshadow_tb;
    int ediv = 1 + rnd() % 6, ecnt = 0;
    long hold[8] = {0};
    long rst = 40 + rnd() % 200;
    bool clr = rnd() & 1;
    t->r_in = 0; t->k_in = 0; t->stby_n = 1; t->tc_n = 1; t->irq_n = 1; t->sc_in_n = 1; t->si_n = 1;
    long mism = 0, owr_old = 0, owr_new = 0, acks = 0;
    for (long c = 0; c < clocks; c++) {
        // reset / ram_clr
        if (rst > 0) { t->reset_n = 0; t->ram_clr = clr; rst--; }
        else { t->reset_n = 1; t->ram_clr = 0; if (rnd() % 400000 == 0) { rst = 2 + rnd() % 60; clr = (rnd() % 4) == 0; } }
        // ena
        if (++ecnt >= ediv) { t->ena = 1; ecnt = 0; if (rnd() % 1000 == 0) ediv = 1 + rnd() % 6; } else t->ena = 0;
        if (rnd() % 5000 == 0) t->ena = !t->ena;                     // jitter
        // pins with random hold times
        for (int p = 0; p < 8; p++) if (--hold[p] <= 0) {
            hold[p] = 1 + rnd() % ((rnd() & 1) ? 40 : 3000);
            switch (p) {
                case 0: t->r_in = (t->r_in & 0xFF00) | (rnd() & 0xFF); break;
                case 1: t->r_in = (t->r_in & 0x00FF) | ((rnd() & 0xFF) << 8); break;
                case 2: t->k_in = rnd() & 15; break;
                case 3: t->irq_n = rnd() & 1; break;
                case 4: t->tc_n = rnd() & 1; break;
                case 5: t->si_n = rnd() & 1; break;
                case 6: t->stby_n = (rnd() % 8) != 0; break;
                default: t->sc_in_n = rnd() & 1; break;
            }
        }
        t->clock = 0; t->eval();
        bool bad = t->o_old != t->o_new || t->a_old != t->a_new || t->s_old != t->s_new;
        bool mem = (c % 1000 == 0 || c == clocks - 1) && memcmp(t->m_old, t->m_new, sizeof t->m_old) != 0;
        if (t->o_old & 8) owr_old++;
        if (t->o_new & 8) owr_new++;
        if (bad || mem) {
            if (mism < 5)
                printf("MISMATCH clk %ld rst %d ena %d: out %08X/%08X addr %03X/%03X regs %014llX/%014llX%s\n", c, t->reset_n,
                       t->ena, t->o_old, t->o_new, t->a_old, t->a_new, (unsigned long long)t->s_old,
                       (unsigned long long)t->s_new, mem ? " RAM differs" : "");
            mism++;
        }
        t->clock = 1; t->eval();
    }
    printf("%ld clocks, %ld mismatching clocks, o_wr pulses %ld/%ld\n", clocks, mism, owr_old, owr_new);
    delete t;
    return mism ? 1 : 0;
}
