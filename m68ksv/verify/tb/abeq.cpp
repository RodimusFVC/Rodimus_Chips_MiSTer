// Copyright (C) 2026 Rodimus
// abeq: clock-exact A/B equivalence of two m68ksv RTL trees (verify/abeq_build.sh, tb/abeq_top.sv). Both CPUs get the
// same inputs every clock; every output of the reference's port list (bus pins, strobes, FC, E / VMA, BG, HALT / RESET
// outputs, the 68020 bus, every dbg_* output with a random dbg_ra) is compared after each clock edge and after each
// input change. Stimulus, from the reference's own outputs: a memory with a random program (random words, biased with
// CMPI.L #imm,Dn, RTE, MOVE #,SR, TRAP, short branches over CMPI.L / RTE), vectors to a restart handler or an RTE
// handler, random wait states, bus errors, IACK with vector / autovector (VPA / AVEC), 6800 cycles, interrupt levels,
// bus requests (BR with and without BGACK), HALT pulses, resets (RESET + HALT), random idle clocks between the phase
// enables, 68020 port sizes (32 / 16 / 8 bit per 64-byte block) and CDIS. The tree under test's FD1094 event strobes
// are counted (not compared: the reference may not have them). Recreates checkpoint 6's scratchpad abrun.sh A/B
// (2026-11-26, FD1094 events).
//   abeq -cpu C [-seed N] [-runs N] [-clocks N] [-gap G] [-w W] [-v N] [pool .bin ...]
// Pool files (suite .bin or tools/mkpool.py): most filler instructions come from them (opcode + extension words), the
// rest are random words.
#include "Vabeq_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

static uint32_t rng = 1;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static uint8_t *mem;
static std::vector<std::vector<uint8_t>> pool;
static bool rd(FILE *f, void *p, size_t n) { return fread(p, 1, n, f) == n; }
struct St { uint32_t r[19]; uint16_t pf[2]; std::vector<std::pair<uint32_t, uint8_t>> ram; };
static bool rdst(FILE *f, St &s) {
    if (!rd(f, s.r, 76) || !rd(f, s.pf, 4)) return false;
    uint32_t n; if (!rd(f, &n, 4) || n > 100000) return false;
    s.ram.resize(n);
    for (auto &e : s.ram) { uint8_t b[5]; if (!rd(f, b, 5)) return false; memcpy(&e.first, b, 4); e.second = b[4]; }
    return true;
}
static void load_pool(const char *fn, int every) {     // as tb/mame8.cpp
    FILE *f = fopen(fn, "rb"); if (!f) return;
    char m[4]; uint32_t n;
    if (!rd(f, m, 4) || memcmp(m, "M68T", 4) || !rd(f, &n, 4)) { fclose(f); return; }
    for (uint32_t i = 0; i < n; i++) {
        uint16_t nl; if (!rd(f, &nl, 2)) break;
        std::string name(nl, 0); if (!rd(f, &name[0], nl)) break;
        St a, b; if (!rdst(f, a) || !rdst(f, b)) break;
        uint32_t len, nt; if (!rd(f, &len, 4) || !rd(f, &nt, 4)) break;
        fseek(f, (long)nt * 15, SEEK_CUR);
        if (i % every) continue;
        uint32_t pc = a.r[18] & 0xffffff;
        std::vector<uint8_t> ins = {(uint8_t)(a.pf[0] >> 8), (uint8_t)a.pf[0], (uint8_t)(a.pf[1] >> 8), (uint8_t)a.pf[1]};
        for (uint32_t k = 4; k < 10; k++) {
            int v = -1;
            for (auto &e : a.ram) if ((e.first & 0xffffff) == pc + k) v = e.second;
            if (v < 0) break;
            ins.push_back((uint8_t)v);
        }
        pool.push_back(ins);
    }
    fclose(f);
}
static const uint32_t STREAM = 0x1000, STREAM_END = 0x40000, HANDLER = 0x400, RTEH = 0x480, RESTART = 0x500;
static void w16(uint32_t a, uint16_t v) { mem[a & 0xffffff] = v >> 8; mem[(a + 1) & 0xffffff] = v; }
static void w32(uint32_t a, uint32_t v) { w16(a, v >> 16); w16(a + 2, v); }

static void build_memory() {
    for (uint32_t a = 0; a < (1u << 24); a += 4) { uint32_t v = rnd(); memcpy(mem + a, &v, 4); }
    w32(0, 0x8000); w32(4, STREAM);
    bool rte_vec = rnd() & 1;                       // per run: interrupts / TRAP / trace return with RTE, or restart
    for (int v = 2; v < 256; v++) w32(v * 4, (rte_vec && (v == 9 || (v >= 24 && v < 48)) && v != 31) ? RTEH : HANDLER);
    // (level 7 autovector: always the restart handler - the harness's watchdog NMI breaks loops such as BRA *)
    uint32_t p = HANDLER;
    auto o16 = [&](uint16_t v) { w16(p, v); p += 2; };
    o16(0x46fc); o16(0x2700);                       // MOVE #$2700,SR
    o16(0x2e7c); o16(0x0000); o16(0x8000);          // MOVEA.L #$8000,A7
    o16(0x2039); o16(0x0000); o16(RESTART);         // MOVE.L RESTART,D0
    o16(0x0680); o16(0x0000); o16(0x0046);          // ADDI.L #$46,D0
    o16(0x0280); o16(0x0003); o16(0xfffe);          // ANDI.L #$3FFFE,D0
    o16(0x0080); o16(0x0000); o16(STREAM);          // ORI.L #STREAM,D0
    o16(0x23c0); o16(0x0000); o16(RESTART);         // MOVE.L D0,RESTART
    o16(0x2040);                                    // MOVEA.L D0,A0
    o16(0x4ed0);                                    // JMP (A0)
    p = RTEH;
    o16(0x5287);                                    // ADDQ.L #1,D7
    o16(0x4e73);                                    // RTE
    w32(RESTART, STREAM);
    for (uint32_t a = STREAM; a < STREAM_END - 16;) {
        int r = rnd() % 100;
        if (r < 10) {                               // CMPI.L #imm,Dn (low word FFFF half the time)
            w16(a, 0x0c80 | (rnd() & 7)); w16(a + 2, rnd()); w16(a + 4, (rnd() & 1) ? 0xffff : rnd()); a += 6;
        } else if (r < 14) { w16(a, 0x4e73); a += 2; }                                       // RTE
        else if (r < 16) { w16(a, 0x46fc); w16(a + 2, (rnd() & 0xa71f) | ((rnd() & 3) ? 0x2000 : 0)); a += 4; }   // MOVE #,SR
        else if (r < 18) { w16(a, 0x4e40 | (rnd() & 15)); a += 2; }                          // TRAP #n
        else if (r < 21) {                                                                   // Bcc.S over CMPI.L / RTE
            bool c = rnd() & 1;
            w16(a, 0x6000 | ((rnd() & 15) << 8) | (c ? 6 : 2)); a += 2;
            if (c) { w16(a, 0x0c80 | (rnd() & 7)); w16(a + 2, rnd()); w16(a + 4, 0xffff); a += 6; }
            else { w16(a, 0x4e73); a += 2; }
        } else if (!pool.empty() && (rnd() % 4) != 0) {                                     // a pool instruction
            auto &ins = pool[rnd() % pool.size()];
            for (uint8_t b : ins) mem[a++] = b;
            if (a & 1) a++;
        } else { w16(a, rnd()); a += 2; }           // anything (extension words / data come from the following words)
    }
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    int cpu = 68000, runs = 4, verbose = 0, gap = 2, wmax = 3; uint32_t seed = 1; long clocks = 1000000;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-cpu")) cpu = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-seed")) seed = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-runs")) runs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-clocks")) clocks = atol(argv[++i]);
        else if (!strcmp(argv[i], "-gap")) gap = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-w")) wmax = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-v")) verbose = atoi(argv[++i]);
        else if (argv[i][0] != '+') load_pool(argv[i], 16);
    }
    const bool is020 = cpu == 68020 || cpu == 68021;
    const bool is8 = cpu == 68008 || cpu == 68009;
    mem = (uint8_t *)malloc(1 << 24);
    long fails = 0, tot_clk = 0, tot_fin = 0, tot_cyc = 0, tot_evc = 0, tot_evr = 0, tot_cmpi = 0, tot_rte = 0;
    long tot_berr = 0, tot_iack = 0, tot_rst = 0, tot_halt = 0, tot_br = 0, tot_dfault = 0;
    for (int run = 0; run < runs; run++) {
        rng = seed * 2654435761u + run * 40503u + 1;
        build_memory();
        int port_of[256]; for (int i = 0; i < 256; i++) port_of[i] = rnd() % 3;    // 68020: 0 32-bit, 1 16-bit, 2 8-bit
        bool mode = rnd() & 1;                                                     // 68EC000: MODE at reset (0 = 8-bit)
        bool cdis = (rnd() % 4) == 0;
        Vabeq_top *t = new Vabeq_top;
        t->IPL_n = 7; t->BERR_n = 1; t->VPA_n = 1; t->BR_n = 1; t->BGACK_n = 1; t->MODE = mode; t->DTACK_n = 1;
        t->DSACK_n = 3; t->STERM_n = 1; t->AVEC_n = 1; t->CDIS_n = !cdis; t->RESET_n_i = 0; t->HALT_n_i = 0;
        long hold = 80, idle = 0, ipl_hold = 0, br_t = 0, bgack_t = 0, halt_t = 0; int ipl = 0;
        bool nextp = true, in_as = false, wseen = false, bad = false;
        int wait = 0, resp = 0, port = 0; uint32_t junk = 0;
        long run_fin = 0, run_cyc = 0, last_fin = 0;
        bool bus8 = is8 || (cpu == 68001 && !mode);
        std::string why;
        auto cmp = [&](long k, const char *when) {
            for (int w = 0; w < 12; w++) if (t->ov[w] != t->nv[w]) {
                char b[160]; snprintf(b, sizeof b, "clock %ld (%s): output word %d ref %08x dut %08x (xor %08x)", k, when, w,
                                      t->ov[w], t->nv[w], t->ov[w] ^ t->nv[w]);
                why = b; return false;
            }
            return true;
        };
        for (long k = 0; k < clocks && !bad; k++) {
            // ---- inputs for this clock, from the reference's outputs (after the previous edge)
            if (hold > 0) { t->RESET_n_i = 0; t->HALT_n_i = 0; hold--; }
            else {
                if (rnd() % 400000 == 0) { hold = 20 + rnd() % 200; tot_rst++; }
                if (halt_t > 0) halt_t--; else if (rnd() % 150000 == 0) { halt_t = 10 + rnd() % 300; tot_halt++; }
                t->RESET_n_i = 1; t->HALT_n_i = halt_t > 0 ? 0 : 1;
            }
            if (br_t > 0) {                                  // bus request: BR until BG, optionally BGACK for a while
                br_t--;
                if (!t->BG_n && bgack_t == 0 && (rnd() & 1)) bgack_t = 5 + rnd() % 60;
            } else if (rnd() % 100000 == 0) { br_t = 10 + rnd() % 300; tot_br++; }
            if (bgack_t > 0) bgack_t--;
            t->BR_n = (br_t > 0 && bgack_t == 0) ? 0 : 1;
            t->BGACK_n = bgack_t > 0 ? 0 : 1;
            if (ipl_hold > 0) ipl_hold--; else { ipl = (rnd() % 5 == 0) ? (int)(rnd() % 8) : 0; ipl_hold = 20 + rnd() % 900; }
            if (k % 40000 == 39000) { ipl = 7; ipl_hold = 300; }     // watchdog NMI
            t->IPL_n = 7 - ipl;
            t->dbg_ra = rnd() % 18;
            uint32_t a = is020 ? (t->A32 & 0xffffff) : bus8 ? ((((uint32_t)t->A << 1) | t->A0) & 0xffffff) : ((uint32_t)t->A << 1);
            int fc = t->FC;
            // IACK: FC 7 (68010: CPU-space type F; 68020: A31 / A23-A4 all ones); 68020 coprocessor cycles end with BERR
            bool iack = fc == 7 && (is020 ? ((t->A32 & 0x00fffff0u) == 0x00fffff0u) : cpu == 68010 ? ((a & 0x0f0000) == 0x0f0000) : true);
            bool cop = is020 && fc == 7 && ((t->A32 >> 16) & 0xf) == 2;
            if (t->AS_n) {
                in_as = false; wait = (int)(rnd() % (wmax + 1)); junk = rnd();
                int r = rnd() % 4000;
                resp = (r < 1) ? 1 : (r < 5 && !is020) ? 3 : 0;          // 1 BERR, 3 VPA (6800 cycle), 0 DTACK / DSACK
                port = port_of[(a >> 6) & 255];
            } else if (!in_as) {
                in_as = true; wseen = false; run_cyc++;
                if (iack) { resp = (rnd() & 1) ? 2 : 0; tot_iack++; }     // 2 autovector (VPA / AVEC)
                if (cop) resp = 1;
                if (resp == 1) tot_berr++;
            }
            bool ack = !t->AS_n && wait == 0;
            uint8_t vec = 0x40 + (rnd() % 192);
            if (is020) {
                int pt = iack ? 0 : port;
                uint32_t d;
                if (pt == 0) d = ((uint32_t)mem[a & ~3u] << 24) | ((uint32_t)mem[(a & ~3u) + 1] << 16) | (mem[(a & ~3u) + 2] << 8) | mem[(a & ~3u) + 3];
                else if (pt == 1) d = (junk & 0xffff) | ((uint32_t)mem[a & ~1u] << 24) | ((uint32_t)mem[a | 1] << 16);
                else d = (junk & 0xffffff) | ((uint32_t)mem[a] << 24);
                if (iack) d = vec * 0x01010101u;
                t->D32_i = d;
                t->BERR_n = !(ack && resp == 1);
                t->AVEC_n = !(ack && resp == 2);
                t->DSACK_n = (!ack || resp == 1 || resp == 2) ? 3 : pt == 0 ? 0 : pt == 1 ? 1 : 2;
            } else {
                uint16_t d = bus8 ? (uint16_t)((junk & 0xff00) | mem[a]) : (uint16_t)((mem[a] << 8) | mem[a | 1]);
                if (iack) d = vec * 0x0101;
                t->D_i = d;
                t->BERR_n = !(ack && resp == 1);
                t->VPA_n = !(!t->AS_n && (resp == 2 || resp == 3));        // VPA is asserted at once; E syncs it
                t->DTACK_n = !(ack && resp == 0);
            }
            if (!t->AS_n && wait > 0 && (k % 2) == 0) wait--;
            // phase enables: alternate, random idle clocks (68020: one clock at least between edges)
            bool en = false;
            if (idle > 0) idle--;
            else { en = true; idle = (is020 ? 1 : 0) + (gap ? (long)(rnd() % (gap + 1)) : 0); }
            t->cen_p = en && nextp; t->cen_n = en && !nextp;
            if (en) nextp = !nextp;
            t->clk = 0; t->eval();
            if (!cmp(k, "inputs")) { bad = true; break; }
            bool fin = t->dbg_fin;
            t->clk = 1; t->eval();
            uint16_t ir = t->dbg_ir;      // dispatched opcode (IR is loaded at the dispatch edge)
            if (!cmp(k, "edge")) { bad = true; break; }
            // ---- after the edge: writes into memory (reference strobes), counters
            if (fin) { run_fin++; last_fin = k; if ((ir & 0xfff8) == 0x0c80) tot_cmpi++; if (ir == 0x4e73) tot_rte++; }
            if (fin && verbose > 2) printf("k %ld IR %04x\n", k, ir);
            tot_evc += t->ev_cmp; tot_evr += t->ev_rte;
            a = is020 ? (t->A32 & 0xffffff) : bus8 ? ((((uint32_t)t->A << 1) | t->A0) & 0xffffff) : ((uint32_t)t->A << 1);
            if (!t->AS_n && !t->RW && !wseen && t->FC != 7) {
                if (is020) {
                    if (!t->DS_n) {
                        wseen = true;
                        int nb = t->SIZ ? t->SIZ : 4, o = a & 3, kk, l0;
                        if (port == 0) { kk = std::min(nb, 4 - o); l0 = o; }
                        else if (port == 1) { kk = std::min(nb, 2 - (o & 1)); l0 = o & 1; }
                        else { kk = 1; l0 = 0; }
                        for (int j = 0; j < kk; j++) if (((a + j) & 0xffffff) >= 0x500) mem[(a + j) & 0xffffff] = t->D32_o >> (24 - 8 * (l0 + j));
                    }
                } else if (bus8) {
                    if (!t->DS_n) { wseen = true; if (a >= 0x500) mem[a] = t->D_o & 0xff; }
                } else if (!t->UDS_n || !t->LDS_n) {
                    wseen = true;
                    if (a >= 0x500) { if (!t->UDS_n) mem[a] = t->D_o >> 8; if (!t->LDS_n) mem[a | 1] = t->D_o & 0xff; }
                }
            }
            if (!t->HALT_n_o && hold == 0) { hold = 40; tot_dfault++; w32(4, HANDLER); }    // double fault: reset, restart
            if (hold == 0 && k - last_fin > 400000 && halt_t == 0 && br_t == 0) { hold = 40; w32(4, HANDLER); last_fin = k; }
        }
        tot_clk += clocks; tot_fin += run_fin; tot_cyc += run_cyc;
        if (bad) { fails++; printf("run %d seed %u: MISMATCH %s\n", run, seed, why.c_str()); }
        else if (verbose) printf("run %d: %ld clocks equal, %ld instruction boundaries, %ld bus cycles\n", run, clocks, run_fin, run_cyc);
        delete t;
    }
    printf("abeq CPU %d: %d runs, %ld clocks, %ld instruction boundaries, %ld bus cycles, %ld mismatching runs | "
           "stimulus: %ld bus errors, %ld IACK, %ld resets, %ld HALT pulses, %ld bus requests, %ld double faults | "
           "dispatched CMPI.L #,Dn %ld, RTE %ld; tree under test ev_cmp %ld, ev_rte %ld\n",
           cpu, runs, tot_clk, tot_fin, tot_cyc, fails, tot_berr, tot_iack, tot_rst, tot_halt, tot_br, tot_dfault,
           tot_cmpi, tot_rte, tot_evc, tot_evr);
    free(mem);
    return fails != 0;
}
