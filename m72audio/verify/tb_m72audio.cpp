// tb_m72audio.cpp - lockstep m72audio (RTL, Verilator) against MAME's m72_audio_device (ref_m72audio.h).
// usage: Vm72audio rand <steps> <seed>   exit 0 = no mismatch
#include "Vm72audio.h"
#include "verilated.h"
#include "ref_m72audio.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

int main(int argc, char **argv)
{
    long steps = argc > 2 ? atol(argv[2]) : 1000000;
    unsigned seed = argc > 3 ? atoi(argv[3]) : 1;
    std::mt19937 rng(seed);
    const uint32_t RMASK = (1u << 21) - 1;                       // 2 MB sample ROM, mirrored (R-Type II needs 21 bits)
    std::vector<u8> rom(RMASK + 1);
    for (auto &b : rom) b = rng();
    Vm72audio t;
    m72_audio_device ref;
    ref.rom = rom.data(); ref.rom_mask = RMASK;
    auto clk = [&] { t.eval(); t.clk = 1; t.eval(); t.clk = 0; t.eval(); };   // inputs settle before the edge
    t.rst = 1; t.addr_wr = 0; t.start_wr = 0; t.data_wr = 0; t.rom_ok = 0; clk(); t.rst = 0;
    unsigned mode = 0, lat = 0, wait = 0;
    uint32_t last_a = ~0u;
    long bad = 0, reads = 0, cnt[5] = {};
    for (long n = 0; n < steps; n++) {
        if (rng() % 20000 == 0) mode = rng() & 3;                 // set per game; switched rarely
        t.mode = mode; t.addr_wr = 0; t.start_wr = 0; t.data_wr = 0;
        // board ROM model: rom_d valid 'lat' clocks after rom_a settles; a CPU read (sample_r) completes when ready
        if (t.rom_a != last_a) { last_a = t.rom_a; wait = lat = rng() % 6; }
        t.rom_ok = wait == 0; t.rom_d = t.rom_ok ? rom[t.rom_a & RMASK] : (u8)rng();
        t.eval();
        if (t.ready) {
            reads++;
            if (t.dout != ref.sample_r()) { if (bad < 10) printf("step %ld: read %02X ref %02X\n", n, t.dout, ref.sample_r()); bad++; }
        }
        if (wait) wait--;
        unsigned op = rng() % 16, d = rng() & 0xFF, offs = rng() & 3;
        if (op < 3) {                                             // address port
            t.addr_wr = 1; t.offs = offs; t.din = d; cnt[0]++;
            unsigned o = (mode == 3 || rng() % 4 == 0) ? offs : (offs & 1);   // boards map 2 ports (poundfor 4);
            t.offs = o;                                           // MAME's functions take any offset (only 1 = high)
            if (mode == 0) ref.vigilant_sample_addr_w(o, d);
            else if (mode == 1) ref.shisen_sample_addr_w(o, d);
            else if (mode == 2) ref.rtype2_sample_addr_w(o, d);
            else ref.poundfor_sample_addr_w(o, d);
        } else if (op < 4 && rng() % 8 == 0) {                    // set_sample_start (MCU stand-ins)
            int s = rng() & 0xFFFFF; t.start_wr = 1; t.start = s; ref.set_sample_start(s); cnt[1]++;
        } else if (op < 9) {                                      // sample_w
            t.data_wr = 1; t.din = d; ref.sample_w(d); cnt[2]++;
        }
        clk();
        uint32_t ra = ref.m_sample_addr & 0xFFFFFF;
        if (getenv("TRACE") && n < 12) printf("step %ld mode %u op %u offs %u din %02X aw %d sw %d dw %d -> rtl %06X ref %06X\n", n, mode, op,
                                              t.offs, t.din, t.addr_wr, t.start_wr, t.data_wr, t.rom_a, ra);
        if (t.rom_a != ra || t.dac != ref.m_dac->v || t.dac_wr != (bool)t.data_wr) {
            if (bad < 10) printf("step %ld mode %u op %u: rtl addr %06X dac %02X wr %d | ref addr %06X dac %02X\n", n, mode, op,
                                 t.rom_a, t.dac, t.dac_wr, ra, ref.m_dac->v);
            bad++;
        }
        if ((int16_t)t.sample != (int16_t)((ref.m_dac->v ^ 0x80) << 8)) bad++;
    }
    printf("m72audio lockstep: %ld steps seed %u, addr writes %ld, starts %ld, DAC writes %ld, ROM reads %ld, mismatches %ld\n",
           steps, seed, cnt[0], cnt[1], cnt[2], reads, bad);
    return bad ? 1 : 0;
}
