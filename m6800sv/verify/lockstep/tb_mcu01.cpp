// tb_mcu01.cpp -- directed tests of the m6800sv 6801-family on-chip blocks (m6800sv_mcu.sv) on the whole chip: small
// hand-assembled programs, checked against the MC6801 Reference Manual (M6801RM(AD2)).  The random lockstep
// (tb_m6801.cpp) keeps the register area out of play; this covers it.  Each check names its RM source.
// usage: tb_mcu01            (exit status 0 = all PASS)
#include "Vtb_top01.h"
#include "verilated.h"
#include <cstdio>
#include <cstdint>
#include <functional>
#include <vector>
#include <cstdlib>

static int npass = 0, nfail = 0;
static void check(bool ok, const char *what, long got, long exp) {
    printf("  %s %-58s got %04lX expect %04lX\n", ok ? "PASS" : "FAIL", what, got, exp);
    ok ? npass++ : nfail++;
}

struct Sim {
    Vtb_top01 *t = new Vtb_top01;
    std::vector<uint8_t> mem = std::vector<uint8_t>(65536, 0xFF), rom = std::vector<uint8_t>(2048, 0xFF);
    long ncyc = 0;
    std::function<void(long)> hook;                       // called at the start of every bus cycle (pins for it)
    std::vector<uint16_t> fetches;
    ~Sim() { delete t; }
    void vec(int a, int v) {                              // a vector in ROM (mode 7) and in external memory
        rom[a - 0xF800] = v >> 8; rom[a - 0xF800 + 1] = v & 0xFF; mem[a] = v >> 8; mem[a + 1] = v & 0xFF;
    }
    void load(int a, std::vector<uint8_t> b) { for (auto x : b) mem[a++] = x; }
    void clk1() {
        t->d = mem[t->a]; t->rom_d = rom[t->rom_a];
        t->eval();
        bool ce = t->cyc_end && t->reset_n;
        if (ce && !t->rw && t->x_cs) mem[t->a] = t->dout;
        t->clk = 1; t->eval();
        if (t->dbg_ifetch) fetches.push_back(t->dbg_pc - 1);
        t->clk = 0; t->eval();
        if (ce) { ncyc++; if (hook) hook(ncyc); }
    }
    // reset with the mode straps on P20-P22, run until the program sits in its final BRA * (at 'end')
    bool run(uint16_t end, long max_cyc, uint8_t p2_strap = 0x07) {
        t->clk = 0; t->cen4 = 1; t->irq_n = 1; t->nmi_n = 1; t->is3_n = 1; t->reset_n = 0;
        t->p1_in = 0x3C; t->p3_in = 0xC3; t->p4_in = 0x96;
        t->p2_in = (t->p2_in & 0x18) | (p2_strap & 7);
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

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);

    // ---------------------------------------------------------------- T1 counter preset + double read (RM 7.2.1)
    {
        printf("T1 counter: STX $09 presets $FFF8; LDX $09 right after reads $FFFB (RM 7.2.1, Figure 7-6)\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.load(0x4000, {0xCE, 0x12, 0x34,  0xDF, 0x09,  0xDE, 0x09,  0xFF, 0x60, 0x00,
                        0x96, 0x0A,  0xB7, 0x60, 0x02,  0x20, 0xFE});
        //               LDX #$1234   STX $09     LDX $09     STX $6000   LDAA $0A (buffer again)  STAA $6002  BRA *
        if (s.run(0x400F, 2000)) {
            check((s.mem[0x6000] << 8 | s.mem[0x6001]) == 0xFFFB, "LDX $09 after STX $09", s.mem[0x6000] << 8 | s.mem[0x6001], 0xFFFB);
            check(s.mem[0x6002] == 0xFB, "LDAA $0A without a new $09 read = the buffer (RM 7.1.1)", s.mem[0x6002], 0xFB);
        }
    }
    // ---------------------------------------------------------------- T2 TOF set / clear (RM 7.1.1, 7.1.4)
    {
        printf("T2 TOF: set in the cycle the counter is $FFFF; cleared by TCSR read then $09 read only\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.load(0x4000, {0xCE, 0x00, 0x00,        // 4000 LDX #0
                        0xDF, 0x09,              // 4003 STX $09      cycle 4: $FFF8
                        0x01,                    // 4005 NOP          FFF9 FFFA
                        0xB6, 0x00, 0x08,        // 4006 LDAA $0008   FFFB FFFC FFFD FFFE(read): TOF 0
                        0xB7, 0x60, 0x00,        // 4009 STAA $6000   (counter $FFFF in its 1st cycle: TOF set)
                        0xD6, 0x09,              // 400C LDAB $09     no TCSR read before: TOF stays
                        0x96, 0x08,              // 400E LDAA $08     TOF 1 (arms the clear)
                        0xB7, 0x60, 0x01,        // 4010 STAA $6001
                        0xD6, 0x09,              // 4013 LDAB $09     clears TOF
                        0x96, 0x08,              // 4015 LDAA $08     TOF 0
                        0xB7, 0x60, 0x02,        // 4017 STAA $6002
                        0xDF, 0x09,              // 401A STX $09      cycle 4: $FFF8
                        0x01, 0x01,              // 401C NOP NOP      FFF9..FFFC
                        0x96, 0x08,              // 401E LDAA $08     FFFD FFFE FFFF(read): TOF 1
                        0xB7, 0x60, 0x03,        // 4020 STAA $6003
                        0x20, 0xFE});            // 4023 BRA *
        if (s.run(0x4023, 2000)) {
            check((s.mem[0x6000] & 0x20) == 0x00, "TCSR read with counter $FFFE: TOF 0", s.mem[0x6000], s.mem[0x6000] & ~0x20);
            check((s.mem[0x6001] & 0x20) == 0x20, "after $FFFF, $09 read without TCSR read first: TOF 1", s.mem[0x6001], s.mem[0x6001] | 0x20);
            check((s.mem[0x6002] & 0x20) == 0x00, "TCSR read + $09 read: TOF cleared", s.mem[0x6002], s.mem[0x6002] & ~0x20);
            check((s.mem[0x6003] & 0x20) == 0x20, "TCSR read in the cycle the counter is $FFFF: TOF 1", s.mem[0x6003], s.mem[0x6003] | 0x20);
        }
    }
    // ---------------------------------------------------------------- T3 output compare (RM 7.1.2, Figure 7-3)
    {
        printf("T3 OCF / P21: STD $0B with OCR = next cycle's counter matches; the inhibited cycle does not\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        long p21_cyc = -1; uint16_t p21_cnt = 0; bool p21_prev = false;
        s.load(0x4000, {0x86, 0x02, 0x97, 0x01,  // 4000 P2 DDR = $02 (P21 output)
                        0x86, 0x01, 0x97, 0x08,  // 4004 TCSR = $01 (OLVL = 1)
                        0xCE, 0x00, 0x00,        // 4008 LDX #0
                        0xCC, 0xFF, 0xFD,        // 400B LDD #$FFFD
                        0xDF, 0x09,              // 400E STX $09      cycle 4: $FFF8
                        0xDD, 0x0B,              // 4010 STD $0B      FFF9 FFFA FFFB(hi) FFFC(lo); next cycle $FFFD
                        0x96, 0x08,              // 4012 LDAA $08     OCF 1, arms the clear
                        0xB7, 0x60, 0x00,        // 4014 STAA $6000
                        0xCC, 0x80, 0x00,        // 4017 LDD #$8000
                        0xDD, 0x0B,              // 401A STD $0B      clears OCF
                        0x96, 0x08,              // 401C LDAA $08
                        0xB7, 0x60, 0x01,        // 401E STAA $6001
                        0xCC, 0xFF, 0xFC,        // 4021 LDD #$FFFC
                        0xDF, 0x09,              // 4024 STX $09      cycle 4: $FFF8
                        0xDD, 0x0B,              // 4026 STD $0B      $FFFC is in its cycle 4: compare inhibited
                        0x96, 0x08,              // 4028 LDAA $08
                        0xB7, 0x60, 0x02,        // 402A STAA $6002
                        0x20, 0xFE});            // 402D BRA *
        s.hook = [&](long n) {
            bool p = (s.t->p2_out >> 1) & 1;
            if (p && !p21_prev && p21_cyc < 0) { p21_cyc = n; p21_cnt = s.t->dbg_cnt; }
            p21_prev = p;
        };
        if (s.run(0x402D, 2000)) {
            check((s.mem[0x6000] & 0x40) == 0x40, "OCR = counter of the cycle after the low-byte write: OCF 1", s.mem[0x6000], s.mem[0x6000] | 0x40);
            check(p21_cyc >= 0 && p21_cnt == 0xFFFD, "P21 goes to OLVL in the matching cycle (counter)", p21_cnt, 0xFFFD);
            check((s.mem[0x6001] & 0x40) == 0x00, "TCSR read + OCR write: OCF cleared", s.mem[0x6001], s.mem[0x6001] & ~0x40);
            check((s.mem[0x6002] & 0x40) == 0x00, "OCR = counter of the inhibited cycle: no match", s.mem[0x6002], s.mem[0x6002] & ~0x40);
        }
    }
    // ---------------------------------------------------------------- T4 input capture (RM 7.1.3, Figure 7-4)
    for (int iedg = 0; iedg < 2; iedg++) {
        printf("T4 ICF, %s edge on P20: ICR = counter two cycles after the edge's cycle; clear sequence\n", iedg ? "rising" : "falling");
        Sim s; s.vec(0xFFFE, 0x4000);
        long edge_cyc = -1; uint16_t edge_cnt = 0;
        s.load(0x4000, {0x86, (uint8_t)(iedg ? 0x02 : 0x00), 0x97, 0x08,   // 4000 TCSR: IEDG
                        0x96, 0x08,              // 4004 LDAA $08
                        0x2A, 0xFC,              // 4006 BPL 4004     (wait for ICF = bit 7)
                        0xDC, 0x0D,              // 4008 LDD $0D      ICR; clears ICF (armed by the TCSR read)
                        0xFD, 0x60, 0x00,        // 400A STD $6000
                        0x96, 0x08,              // 400D LDAA $08
                        0xB7, 0x60, 0x02,        // 400F STAA $6002
                        0x20, 0xFE});            // 4012 BRA *
        s.hook = [&](long n) {
            if (n == 60) { s.t->p2_in ^= 0x01; edge_cyc = n; edge_cnt = s.t->dbg_cnt; }
        };
        // P20 is also a mode strap: falling edge -> P20 high first (mode 7); rising -> low first (straps 110 = mode 6:
        // ROM, RAM and $08 / $0D internal, as in mode 7)
        if (s.run(0x4012, 3000, iedg ? 0x06 : 0x07)) {
            uint16_t icr = s.mem[0x6000] << 8 | s.mem[0x6001];
            check(icr == (uint16_t)(edge_cnt + 2), "ICR = counter of cycle k+2 (edge in cycle k)", icr, (uint16_t)(edge_cnt + 2));
            check((s.mem[0x6002] & 0x80) == 0, "TCSR read + $0D read: ICF cleared", s.mem[0x6002], s.mem[0x6002] & 0x7F);
        }
    }
    // ---------------------------------------------------------------- T5 IRQ2 priority (RM 5.3.1)
    {
        printf("T5 IRQ2: OCF and TOF both pending -> output compare vector $FFF4 first\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.vec(0xFFF6, 0x5600); s.vec(0xFFF4, 0x5400); s.vec(0xFFF2, 0x5200); s.vec(0xFFF0, 0x5000);
        for (int v : {0x5000, 0x5200, 0x5400, 0x5600}) s.load(v, {0x20, 0xFE});
        s.load(0x4000, {0x86, 0x0C, 0x97, 0x08,  // 4000 TCSR = EOCI | ETOI
                        0xCE, 0x00, 0x00, 0xCC, 0xFF, 0xFD,   // LDX #0, LDD #$FFFD
                        0xDF, 0x09, 0xDD, 0x0B,  // 400A STX $09, STD $0B  (OCF at $FFFD, TOF at $FFFF)
                        0x01, 0x01, 0x01,        // 400E NOP x3
                        0x0E,                    // 4011 CLI
                        0x01, 0x20, 0xFE});      // 4012 NOP, BRA * (not reached)
        if (s.run(0x5400, 3000)) check(true, "IRQ2 entry at the output compare handler", 0x5400, 0x5400);
    }
    // ---------------------------------------------------------------- T6 ports (RM 3.2)
    {
        printf("T6 ports: DDR / data / pin mixing on P1 P3; P2 read gives the mode in bits 7-5\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.load(0x4000, {0x86, 0x0F, 0x97, 0x00,  // P1 DDR = $0F
                        0x86, 0xA5, 0x97, 0x02,  // P1 data = $A5
                        0x96, 0x02, 0xB7, 0x60, 0x00,
                        0x96, 0x03, 0xB7, 0x60, 0x01,
                        0x86, 0xF0, 0x97, 0x04,  // P3 DDR = $F0
                        0x86, 0x5A, 0x97, 0x06,  // P3 data = $5A
                        0x96, 0x06, 0xB7, 0x60, 0x02,
                        0x96, 0x00, 0xB7, 0x60, 0x03,   // DDR read: write-only, reads $FF #unverified
                        0x20, 0xFE});            // 4024
        s.t->p2_in = 0x17;
        if (s.run(0x4024, 2000)) {
            check(s.mem[0x6000] == ((0x3C & 0xF0) | (0xA5 & 0x0F)), "P1 read = pins on inputs, data on outputs", s.mem[0x6000], (0x3C & 0xF0) | 0x05);
            check(s.mem[0x6001] == (0xE0 | 0x17), "P2 read: mode 7 in bits 7-5 + P20-P24 pins", s.mem[0x6001], 0xF7);
            check(s.mem[0x6002] == ((0xC3 & 0x0F) | (0x5A & 0xF0)), "P3 read (single-chip mode)", s.mem[0x6002], (0xC3 & 0x0F) | 0x50);
            check(s.t->p1_out == 0xA5 && s.t->p1_ddr == 0x0F, "P1 pins: out $A5, DDR $0F", s.t->p1_out << 8 | s.t->p1_ddr, 0xA50F);
            check(s.t->p3_out == 0x5A && s.t->p3_ddr == 0xF0, "P3 pins: out $5A, DDR $F0", s.t->p3_out << 8 | s.t->p3_ddr, 0x5AF0);
        }
    }
    // ---------------------------------------------------------------- T7 RAM control (RM 3.1.5.1.3)
    {
        printf("T7 RAM control $14: RAME = 0 hands $80-$FF to the external bus\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.mem[0x80] = 0x77;
        s.load(0x4000, {0x86, 0x11, 0x97, 0x80,  // internal RAM $80 = $11
                        0x86, 0x00, 0x97, 0x14,  // RAME = 0
                        0x96, 0x80, 0xB7, 0x60, 0x00,
                        0x96, 0x14, 0xB7, 0x60, 0x01,
                        0x86, 0x40, 0x97, 0x14,  // RAME = 1
                        0x96, 0x80, 0xB7, 0x60, 0x02,
                        0x20, 0xFE});            // 401B
        if (s.run(0x401B, 2000)) {
            check(s.mem[0x6000] == 0x77, "RAME 0: $80 reads the external bus", s.mem[0x6000], 0x77);
            check((s.mem[0x6001] & 0xC0) == 0x00, "$14 read back: STBY PWR 0, RAME 0", s.mem[0x6001] & 0xC0, 0);
            check(s.mem[0x6002] == 0x11, "RAME 1: $80 is the on-chip RAM again (kept)", s.mem[0x6002], 0x11);
            check(s.mem[0x80] == 0x77, "the on-chip RAM write did not reach the bus", s.mem[0x80], 0x77);
        }
    }
    // ---------------------------------------------------------------- T8 SCI transmit (RM 6.1, 6.4.1)
    {
        printf("T8 SCI TX: NRZ, E/16: preamble, then $5A and $C3 framed on P24\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.load(0x4000, {0x86, 0x04, 0x97, 0x10,  // 4000 RMCR = $04 (NRZ, internal, E/16)
                        0x86, 0x02, 0x97, 0x11,  // 4004 TRCSR = TE
                        0x96, 0x11,              // 4008 LDAA $11  (TDRE 1: arms the clear)
                        0x86, 0x5A, 0x97, 0x13,  // 400A TDR = $5A
                        0x96, 0x11,              // 400E LDAA $11
                        0x85, 0x20,              // 4010 BITA #$20
                        0x27, 0xFA,              // 4012 BEQ 400E
                        0x86, 0xC3, 0x97, 0x13,  // 4014 TDR = $C3
                        0x96, 0x11, 0x85, 0x20, 0x27, 0xFA,   // 4018 wait TDRE (the $C3 went to the shifter)
                        0x20, 0xFE});            // 401E
        std::vector<int> line;
        s.hook = [&](long) { line.push_back(((s.t->p2_ddr >> 4) & 1) ? ((s.t->p2_out >> 4) & 1) : 1); };
        if (s.run(0x401E, 4000)) {
            for (int i = 0; i < 4 * 400; i++) s.clk1();      // let the last frame finish (400 bus cycles)
            std::vector<int> bytes; int period = 0;
            for (size_t i = 1; i + 160 < line.size(); i++) {
                if (line[i - 1] == 1 && line[i] == 0) {        // start bit edge
                    size_t e = i + 1; while (e < line.size() && line[e] == 0) e++;
                    int v = 0; for (int b = 0; b < 8; b++) v |= line[i + 8 + 16 * (b + 1)] << b;
                    int stop = line[i + 8 + 16 * 9];
                    if (!period && (v & 1)) { size_t j = i; while (j < line.size() && line[j] == 0) j++; period = (int)(j - i); }
                    bytes.push_back(stop ? v : -1);
                    i += 16 * 9 + 8;
                }
            }
            if (getenv("TBDBG")) { int pv = 1; for (size_t i = 0; i < line.size(); i++) if (line[i] != pv) { printf("    TX %d at cycle %zu\n", line[i], i); pv = line[i]; } }
            check(bytes.size() >= 2 && bytes[0] == 0x5A, "first frame", bytes.size() ? bytes[0] : -1, 0x5A);
            check(bytes.size() >= 2 && bytes[1] == 0xC3, "second frame", bytes.size() > 1 ? bytes[1] : -1, 0xC3);
            check(period == 16, "start bit length (E/16)", period, 16);
        }
    }
    // ---------------------------------------------------------------- T9 SCI receive (RM 6.4.2)
    {
        printf("T9 SCI RX: NRZ frame $A7 on P23 -> RDRF, RDR; TRCSR read + RDR read clears RDRF\n");
        Sim s; s.vec(0xFFFE, 0x4000);
        s.load(0x4000, {0x86, 0x04, 0x97, 0x10,  // RMCR = $04
                        0x86, 0x08, 0x97, 0x11,  // TRCSR = RE
                        0x96, 0x11, 0x2A, 0xFC,  // 4008 wait RDRF (bit 7)
                        0xD6, 0x12, 0xF7, 0x60, 0x00,   // 400C LDAB $12, STAB $6000
                        0x96, 0x11, 0xB7, 0x60, 0x01,   // 4011
                        0x20, 0xFE});            // 4016
        const int frame[10] = {0, 1, 1, 1, 0, 0, 1, 0, 1, 1};   // start, $A7 LSB first, stop
        s.hook = [&](long n) {
            long k = n - 200;
            int v = (k >= 0 && k < 160) ? frame[k / 16] : 1;
            s.t->p2_in = (s.t->p2_in & ~0x08) | (v << 3);
        };
        s.t->p2_in = 0x0F;
        if (s.run(0x4016, 4000)) {
            check(s.mem[0x6000] == 0xA7, "RDR", s.mem[0x6000], 0xA7);
            check((s.mem[0x6001] & 0xC0) == 0, "RDRF / ORFE cleared by the read sequence", s.mem[0x6001] & 0xC0, 0);
        }
    }
    // ---------------------------------------------------------------- T10 mode 2 map (RM 2.2)
    {
        printf("T10 mode 2 (expanded multiplexed): $04-$07 / $0F external, RAM internal, no ROM\n");
        Sim s; s.vec(0xFFFE, 0x4000); s.mem[0x04] = 0x99; s.mem[0x80] = 0x55; s.mem[0xF800] = 0x3E;
        s.load(0x4000, {0x96, 0x03, 0xB7, 0x60, 0x00,
                        0x96, 0x04, 0xB7, 0x60, 0x01,
                        0x86, 0x66, 0x97, 0x80, 0x96, 0x80, 0xB7, 0x60, 0x02,
                        0xB6, 0xF8, 0x00, 0xB7, 0x60, 0x03,
                        0x20, 0xFE});            // 4019
        s.t->p2_in = 0x02;
        if (s.run(0x4019, 2000, 0x02)) {
            check((s.mem[0x6000] & 0xE0) == 0x40, "P2 read: mode 2 in bits 7-5", s.mem[0x6000] & 0xE0, 0x40);
            check(s.mem[0x6001] == 0x99, "$04 is external in mode 2", s.mem[0x6001], 0x99);
            check(s.mem[0x6002] == 0x66 && s.mem[0x80] == 0x55, "$80 is the on-chip RAM", s.mem[0x6002] << 8 | s.mem[0x80], 0x6655);
            check(s.mem[0x6003] == 0x3E, "$F800 is external (no ROM in mode 2)", s.mem[0x6003], 0x3E);
        }
    }

    printf("MCU DIRECTED: %d PASS, %d FAIL\n", npass, nfail);
    return nfail ? 1 : 0;
}
