// A/B: rp2a03 v1 vs v2 with random CPU-side stimulus that never writes $4014. usage: ab_tb [cycles] [seed]
#include "Vab_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
static uint64_t s = 88172645463325252ull;
static uint32_t rnd() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); }
int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    uint64_t cyc = argc > 1 ? strtoull(argv[1], 0, 10) : 20000000ull;
    if (argc > 2) s ^= strtoull(argv[2], 0, 10) * 0x9E3779B97F4A7C15ull;
    Vab_top* t = new Vab_top;
    uint64_t diffs = 0, ces = 0, fetches = 0, halts = 0, ticks = 0;
    auto tick = [&]() { t->clk = 0; t->eval(); t->clk = 1; t->eval(); ticks++;
        if (t->diff) { if (++diffs < 10) printf("DIFF at tick %llu\n", (unsigned long long)ticks); }
        if (t->ce) { ces++; fetches += t->fetch_seen; halts += t->halted_seen; } };
    t->reset = 1; t->ce = 0; t->nmi_n = 1; t->cpu_a = 0; t->cpu_dout = 0; t->cpu_rw = 1; t->ext_din = 0;
    for (int i = 0; i < 8; i++) tick();
    t->reset = 0;
    while (ces < cyc) {
        t->ce = (rnd() % 3) == 0;
        if (t->ce) {
            uint32_t k = rnd() % 100;
            uint16_t a;
            if (k < 45) a = 0x4000 | (rnd() % 24);             // APU / IO window
            else if (k < 55) a = 0x4015;
            else if (k < 70) a = 0x2000 | (rnd() % 8);
            else a = rnd() & 0xFFFF;
            t->cpu_rw = rnd() & 1;
            if (a == 0x4014 && !(argc > 3)) a = 0x4013;                     // THE rule: no $4014 writes
            t->cpu_a = a;
            uint8_t d = rnd() & 0xFF;
            if (a == 0x4015 && (rnd() & 3)) d |= 0x10;
            t->cpu_dout = d; t->ext_din = rnd() & 0xFF;
            t->nmi_n = (rnd() % 500) != 0;
            if ((rnd() & 0xFFFFF) == 0) { t->reset = 1; tick(); t->reset = 0; }
        }
        tick();
    }
    printf("A/B: %llu CPU cycles (%llu ticks), %llu DMC fetch cycles, %llu halted cycles, %llu differing ticks\n",
        (unsigned long long)ces, (unsigned long long)ticks, (unsigned long long)fetches, (unsigned long long)halts, (unsigned long long)diffs);
    return diffs != 0;
}
