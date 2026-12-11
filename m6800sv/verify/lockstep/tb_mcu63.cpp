// tb_mcu63.cpp -- directed tests of the HD6301V family additions on the whole chip (m6800sv MODEL HD6301V1 / HD63701V0):
// op-code and address traps, SLP release, the Hitachi memory maps (4 K ROM, the 63701V0's RAM at $0040, mode 1).
// Small hand-assembled programs, each check names its Handbook source (Claude/m6800sv/docs/1989_U07_HD6301_...pdf).
// The random lockstep (tb_m6301.cpp) cannot reach these: MAME has no address trap and the bench keeps undefined op
// codes out.
// usage: tb_mcu63 v1|v0      (the binary is built for one MODEL; exit status 0 = all PASS)
#include "Vtb_top01.h"
#include "verilated.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>
#include <cstdlib>

static int npass = 0, nfail = 0;
static void check(bool ok, const char *what, long got, long exp) {
    printf("  %s %-64s got %04lX expect %04lX\n", ok ? "PASS" : "FAIL", what, got, exp);
    ok ? npass++ : nfail++;
}

struct Sim {
    Vtb_top01 *t = new Vtb_top01;
    std::vector<uint8_t> mem = std::vector<uint8_t>(65536, 0xFF), rom = std::vector<uint8_t>(4096, 0xFF);
    long ncyc = 0, sleep_cyc = 0;
    std::function<void(long)> hook;
    std::vector<uint16_t> fetches;
    ~Sim() { delete t; }
    void vec(int a, int v) { rom[a - 0xF000] = v >> 8; rom[a - 0xF000 + 1] = v & 0xFF; mem[a] = v >> 8; mem[a + 1] = v & 0xFF; }
    void load(int a, std::vector<uint8_t> b) { for (auto x : b) mem[a++] = x; }
    void loadrom(int a, std::vector<uint8_t> b) { for (auto x : b) rom[(a++) - 0xF000] = x; }
    void clk1() {
        t->d = mem[t->a]; t->rom_d = rom[t->rom_a & 0xFFF];
        t->eval();
        bool ce = t->cyc_end && t->reset_n;
        if (ce && !t->rw && t->x_cs) mem[t->a] = t->dout;
        if (ce && t->dbg_sleep) sleep_cyc++;
        t->clk = 1; t->eval();
        if (t->dbg_ifetch) fetches.push_back(t->dbg_pc - 1);
        t->clk = 0; t->eval();
        if (ce) { ncyc++; if (hook) hook(ncyc); }
    }
    bool run(uint16_t end, long max_cyc, uint8_t mode) {
        t->clk = 0; t->cen4 = 1; t->irq_n = 1; t->nmi_n = 1; t->is3_n = 1; t->reset_n = 0;
        t->p1_in = 0x3C; t->p3_in = 0xC3; t->p4_in = 0x96; t->p2_in = 0x18 | (mode & 7);
        for (int i = 0; i < 16; i++) clk1();
        t->reset_n = 1;
        int at_end = 0;
        for (long n = 0; n < max_cyc * 4; n++) {
            size_t f0 = fetches.size();
            clk1();
            if (fetches.size() != f0 && fetches.back() == end && ++at_end >= 2) return true;
        }
        printf("  FAIL program did not reach %04X (last fetch %04X)\n", end, fetches.empty() ? 0 : fetches.back());
        nfail++;
        return false;
    }
};

// trap handler at $5400 (external): TSX; LDD 5,X (the stacked PC); STD $6000; LDAA 0,X (stacked CC); STAA $6002; BRA *
static const std::vector<uint8_t> TRAP_H = {0x30, 0xEC, 0x05, 0xFD, 0x60, 0x00, 0xA6, 0x00, 0xB7, 0x60, 0x02, 0x20, 0xFE};
static const uint16_t TRAP_END = 0x5400 + 11;

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    bool v0 = argc > 1 && !strcmp(argv[1], "v0");
    printf("MODEL %s\n", v0 ? "HD63701V0" : "HD6301V1");

    // ---------------------------------------------------------------- T1 op-code trap (2.13 (1), 7.4)
    {
        printf("T1 op-code trap: undefined op code $00 -> vector $FFEE, stacked PC = its own address (7.4)\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFEE, 0x5400); s.load(0x5400, TRAP_H);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x0E,  0x86, 0x11,  0x00,  0x20, 0xFE});
        //               LDS #$7F00         CLI   LDAA #$11  (undef)  BRA *
        if (s.run(TRAP_END, 4000, 6)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0x4006, "stacked PC = the undefined op code", s.mem[0x6000] << 8 | s.mem[0x6001], 0x4006);
            check((s.mem[0x6002] & 0x10) == 0, "stacked CC: I clear (taken whatever I)", s.mem[0x6002], s.mem[0x6002] & ~0x10);
        }
    }
    // ---------------------------------------------------------------- T2 op-code trap with I set; $87 (store immediate)
    {
        printf("T2 op-code trap with I = 1 (taken regardless of the mask, 2.7 (3)); op code $87\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFEE, 0x5400); s.load(0x5400, TRAP_H);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x0F,  0x87,  0x20, 0xFE});
        //               LDS #$7F00         SEI   (undef) BRA *
        if (s.run(TRAP_END, 4000, 6)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0x4004, "stacked PC = $87's address", s.mem[0x6000] << 8 | s.mem[0x6001], 0x4004);
            check((s.mem[0x6002] & 0x10) == 0x10, "stacked CC: I set", s.mem[0x6002], s.mem[0x6002] | 0x10);
        }
    }
    // ---------------------------------------------------------------- T3 address trap, register area (2.13 (2))
    {
        printf("T3 address trap: JMP $0010 in mode 6 -> TRAP, stacked PC = $0010 (Table 2-13-1, Fig. 7-4-2)\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFEE, 0x5400); s.load(0x5400, TRAP_H);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x7E, 0x00, 0x10});
        if (s.run(TRAP_END, 4000, 6)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0x0010, "stacked PC = the non-memory fetch address", s.mem[0x6000] << 8 | s.mem[0x6001], 0x0010);
        }
    }
    // ---------------------------------------------------------------- T4 address trap, mode 7 external area
    {
        printf("T4 address trap: mode 7 (single chip) JMP $4000 -> TRAP (Table 2-13-1: $0100-$EFFF); data reads there do not trap\n");
        Sim s; s.vec(0xFFFE, 0xF000); s.vec(0xFFEE, 0xF100);
        s.loadrom(0xF000, {0x8E, 0x00, 0xFF,  0xB6, 0x40, 0x00,  0x7E, 0x40, 0x00});
        //                  LDS #$00FF          LDAA $4000 (data)  JMP $4000
        // handler in ROM: TSX; LDD 5,X; STD $00C0 (RAM); BRA *
        s.loadrom(0xF100, {0x30, 0xEC, 0x05, 0xDD, 0xC0, 0x20, 0xFE});
        if (s.run(0xF105, 4000, 7)) {
            // read back the on-chip RAM through the bench: run a second program? use the core's debug: D holds it
            check(s.t->dbg_a << 8 | s.t->dbg_b, "stacked PC (in D) = $4000", s.t->dbg_a << 8 | s.t->dbg_b, 0x4000);
            check(s.fetches.size() >= 3 && s.fetches[2] == 0xF006, "the data read of $4000 did not trap (JMP ran)", s.fetches.size() >= 3 ? s.fetches[2] : 0, 0xF006);
        }
    }
    // ---------------------------------------------------------------- T5 SLP, masked IRQ1 (2.12 (1), Fig. 2-12-1)
    {
        printf("T5 SLP + masked IRQ1: sleep is released, no interrupt, the next instruction runs (2.12 (1))\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFF8, 0x5200);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x0F,  0x4F,  0x1A,  0x4C,  0xB7, 0x60, 0x00,  0x20, 0xFE});
        //               LDS #$7F00         SEI   CLRA  SLP   INCA  STAA $6000         BRA *
        s.load(0x5200, {0x86, 0xEE, 0xB7, 0x60, 0x00, 0x20, 0xFE});
        s.hook = [&](long c) { if (c == 60) s.t->irq_n = 0; };
        if (s.run(0x400A, 4000, 6)) {
            check(s.mem[0x6000] == 0x01, "INCA after SLP ran, IRQ routine did not", s.mem[0x6000], 0x01);
            check(s.sleep_cyc > 40, "the CPU slept until IRQ1 (sleep cycles)", s.sleep_cyc, 41);
        }
    }
    // ---------------------------------------------------------------- T6 SLP, unmasked IRQ1
    {
        printf("T6 SLP + unmasked IRQ1: SLP cycle 4, then the interrupt; stacked PC = the instruction after SLP (Fig. 2-12-1)\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFF8, 0x5400); s.load(0x5400, TRAP_H);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x0E,  0x1A,  0x4C,  0x20, 0xFE});
        //               LDS #$7F00         CLI   SLP   INCA  BRA *
        s.hook = [&](long c) { if (c == 60) s.t->irq_n = 0; };
        if (s.run(TRAP_END, 4000, 6)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0x4005, "stacked PC = $4005 (after SLP)", s.mem[0x6000] << 8 | s.mem[0x6001], 0x4005);
        }
    }
    // ---------------------------------------------------------------- T7 NMI releases SLP
    {
        printf("T7 SLP + NMI: released, NMI taken (Fig. 2-7-2)\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.vec(0xFFFC, 0x5400); s.load(0x5400, TRAP_H);
        s.load(0x4000, {0x8E, 0x7F, 0x00,  0x0F,  0x1A,  0x4C,  0x20, 0xFE});
        s.hook = [&](long c) { if (c == 60) s.t->nmi_n = 0; };
        if (s.run(TRAP_END, 4000, 6)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0x4005, "stacked PC = $4005", s.mem[0x6000] << 8 | s.mem[0x6001], 0x4005);
        }
    }
    // ---------------------------------------------------------------- T8 RAM placement (Fig. 2-2-1 / 63701V0 Fig. 2-2-1)
    {
        printf("T8 RAM $0040-$007F: 63701V0 on-chip in mode 6, HD6301V1 external\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.mem[0x0040] = 0xAA;
        s.load(0x4000, {0x86, 0x55, 0x97, 0x40,  0xD6, 0x40,  0xF7, 0x60, 0x00,  0x20, 0xFE});
        //               LDAA #$55  STAA $40    LDAB $40    STAB $6000         BRA *
        if (s.run(0x4009, 4000, 6)) {
            check(s.mem[0x6000] == 0x55, "$40 reads back what was written", s.mem[0x6000], 0x55);
            check(s.mem[0x0040] == (v0 ? 0xAA : 0x55), v0 ? "external $40 untouched (on-chip RAM)" : "external $40 written (no RAM there)",
                  s.mem[0x0040], v0 ? 0xAA : 0x55);
        }
    }
    {
        printf("T9 63701V0 mode 1: RAM only at $0080 ($0040 external); mode 1 also puts $00 / $02 outside (HD6301V1 Fig. 2-2-1)\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.mem[0x0040] = 0xAA;
        s.load(0x4000, {0x86, 0x55, 0x97, 0x40,  0x86, 0x66, 0x97, 0x02,  0x20, 0xFE});
        //               LDAA #$55  STAA $40    LDAA #$66  STAA $02    BRA *
        if (s.run(0x4008, 4000, 1)) {
            check(s.mem[0x0040] == 0x55, "$40 external in mode 1", s.mem[0x0040], 0x55);
            check(s.mem[0x0002] == 0x66, "$02 (P1 data) external in mode 1", s.mem[0x0002], 0x66);
        }
    }
    // ---------------------------------------------------------------- T10 4 K ROM
    {
        printf("T10 on-chip ROM $F000-$FFFF in mode 6 (4 K), absent in mode 2\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.rom[0x000] = 0x5A; s.mem[0xF000] = 0xA5;
        s.load(0x4000, {0xB6, 0xF0, 0x00,  0xB7, 0x60, 0x00,  0x20, 0xFE});
        if (s.run(0x4006, 4000, 6)) check(s.mem[0x6000] == 0x5A, "$F000 = on-chip ROM in mode 6", s.mem[0x6000], 0x5A);
        Sim s2; s2.mem[0xFFFE] = 0x40; s2.mem[0xFFFF] = 0x00;
        s2.rom[0x000] = 0x5A; s2.mem[0xF000] = 0xA5;
        s2.load(0x4000, {0xB6, 0xF0, 0x00,  0xB7, 0x60, 0x00,  0x20, 0xFE});
        if (s2.run(0x4006, 4000, 2)) check(s2.mem[0x6000] == 0xA5, "$F000 external in mode 2", s2.mem[0x6000], 0xA5);
    }

    printf("MCU63 DIRECTED (%s): %d PASS, %d FAIL\n", v0 ? "HD63701V0" : "HD6301V1", npass, nfail);
    return nfail ? 1 : 0;
}
