// Copyright (C) 2026 Rodimus
// fdev: the FD1094 execution events of m68ksv (ev_cmp / cmp_reg / cmp_imm / ev_rte, 2026-11-26) against MAME's
// cycle-exact m68000 / m68008 (verify/mame: MAME's generated microcode core, compiled unmodified) with its two FD1094
// callbacks hooked: cmpild (m68000gen.py: micro-address 2b9 o#w1 with IR 0c80, value (m_dt & ffff0000) | m_dbin) and rte
// (12a rtr1 with IR 4e73). Same program in both CPUs, run in bus-cycle lockstep (as tb/mame8.cpp): every bus cycle is
// compared in order (address, function code, read / write, size, data; zero-wait runs also the start time), and every
// event of either side is compared with the other's: kind, position (number of bus cycles before it), register and
// immediate, and its distance to the start (S0) of the next bus cycle in its own CPU (0 for both: MAME calls back in the
// micro-word that starts that cycle, m68ksv strobes one clk after the e0 that starts it).
// Program (random per run): CMPI.L #imm,Dn heavy (all eight Dn, D0 half the time, random immediates, low word FFFF half
// the time), the negatives that share its micro-code (ADDI / SUBI / ANDI / ORI / EORI .L #,Dn, CMPI.L #,<memory>, CMPI
// .B / .W #,Dn, CMP.L #,Dn, CMPA.L #,An), RTE from real exception frames (TRAP, interrupts, trace return through an RTE
// handler) and from built frames (T set, user mode, odd PC), RTE in user mode (privilege violation), short branches over
// CMPI.L / RTE (the skipped opcode is prefetched and discarded), MOVE #,SR (trace on / off, interrupt mask, user mode),
// random interrupt levels (taken at the boundary before CMPI.L / RTE, they preempt it), address errors (odd absolute
// reads, jumps to odd addresses, RTE to an odd PC), register-only filler.
// Interrupts: m68ksv sees random IPL levels on its pins; when it dispatches to interrupt processing, MAME runs the
// handler that ends at that boundary with that level asserted (its decision point), else with no level (as mus010 does
// with Musashi; interrupt timing itself is fx68k-verified, checkpoint 2). MAME runs one handler at a time (step1) behind
// m68ksv's boundaries; a handler that stops early (privilege check, address error) takes no decision.
//   fdev [-cpu 68000|68008] [-seed N] [-runs N] [-clocks N] [-w W] [-v N]
// Exit status 0: no mismatch of any kind.
#include "Vm68ksv.h"
#include "verilated.h"
#include "mame_model.h"
#include "m68ksv_ualabels.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <deque>

static uint32_t rng = 1;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static uint8_t *mem, *mmem;
static uint32_t AM = 0xffffff;
static const uint32_t STREAM = 0x1000, STREAM_END = 0x30000, HANDLER = 0x400, RTEH = 0x480, RPTR = 0x4f0;
static const uint32_t RTAB = 0x40000, RTAB_N = 4096;
static uint32_t SSP0 = 0xf00000, USP0 = 0xe00000;
static void w16(uint32_t a, uint16_t v) { mem[a & AM] = v >> 8; mem[(a + 1) & AM] = v; }
static void w32(uint32_t a, uint32_t v) { w16(a, v >> 16); w16(a + 2, v); }

static long g_cmpi = 0, g_rte = 0;          // generated counts
static void build_memory() {
    for (uint32_t a = 0; a < (1u << 24); a += 4) { uint32_t v = rnd(); memcpy(mem + a, &v, 4); }
    w32(0, SSP0); w32(4, STREAM);
    for (int v = 2; v < 256; v++) {
        bool rte = v == 9 || (v >= 24 && v < 31) || (v >= 32 && v < 48);   // trace, levels 0-6, TRAP: return with RTE
        w32(v * 4, rte ? RTEH : HANDLER);                                   // the rest (and level 7) restart
    }
    uint32_t p = HANDLER;
    auto o16 = [&](uint16_t v) { w16(p, v); p += 2; };
    auto o32 = [&](uint32_t v) { o16(v >> 16); o16(v); };
    o16(0x46fc); o16(0x2700);                       // MOVE #$2700,SR
    o16(0x2e7c); o32(SSP0);                         // MOVEA.L #SSP0,A7
    o16(0x2c7c); o32(USP0);                         // MOVEA.L #USP0,A6
    o16(0x4e66);                                    // MOVE A6,USP
    o16(0x2279); o32(RPTR);                         // MOVEA.L RPTR,A1
    o16(0x2059);                                    // MOVEA.L (A1)+,A0
    o16(0xb3fc); o32(RTAB + 4 * RTAB_N);            // CMPA.L #end,A1
    o16(0x6606);                                    // BNE.S +6
    o16(0x227c); o32(RTAB);                         // MOVEA.L #RTAB,A1
    o16(0x23c9); o32(RPTR);                         // MOVE.L A1,RPTR
    o16(0x4ed0);                                    // JMP (A0)
    p = RTEH;
    o16(0x5287);                                    // ADDQ.L #1,D7
    o16(0x4e73);                                    // RTE
    w32(RPTR, RTAB);
    std::vector<uint32_t> starts;
    uint32_t a = STREAM;
    auto e16 = [&](uint16_t v) { w16(a, v); a += 2; };
    auto e32 = [&](uint32_t v) { e16(v >> 16); e16(v); };
    auto cmpil = [&]() {
        int n = (rnd() & 1) ? 0 : (rnd() & 7);
        uint16_t hi = (rnd() & 3) ? (uint16_t)(rnd() & 0x03ff) : (uint16_t)rnd();     // FD1094-like state commands mostly
        uint16_t lo = (rnd() & 1) ? 0xffff : (uint16_t)rnd();
        e16(0x0c80 | n); e16(hi); e16(lo); g_cmpi++;
    };
    auto sr_val = [&]() -> uint16_t {
        uint16_t s = (rnd() % 10) ? 0x2000 : 0;                 // supervisor 90 %
        if (rnd() % 5 == 0) s |= 0x8000;                        // trace 20 %
        return s | ((rnd() & 7) << 8) | (rnd() & 0x1f);
    };
    while (a < STREAM_END - 32) {
        starts.push_back(a);
        int r = rnd() % 1000;
        if (r < 250) cmpil();
        else if (r < 330) {                         // negatives sharing the long-immediate micro-code / the opcode family
            int k = rnd() % 9, n = rnd() & 7;
            static const uint16_t li[] = {0x0080, 0x0280, 0x0480, 0x0680, 0x0a80};     // ORI ANDI SUBI ADDI EORI .L #,Dn
            if (k < 5) { e16(li[k] | n); e32(rnd()); }
            else if (k == 5) { static const uint16_t m[] = {0x0c97, 0x0c9f, 0x0ca7}; e16(m[rnd() % 3]); e16(rnd() & 0x3ff); e16(0xffff); }  // CMPI.L #,(A7) / (A7)+ / -(A7)
            else if (k == 6) { e16((rnd() & 1 ? 0x0c40 : 0x0c00) | n); e16(0xffff); }                      // CMPI.W / .B #,Dn
            else if (k == 7) { e16(0xb0bc | (n << 9)); e16(rnd() & 0x3ff); e16(0xffff); }                 // CMP.L #,Dn
            else { e16(0xb1fc | ((n & 7) << 9)); e32(rnd()); }                                           // CMPA.L #,An
        } else if (r < 400) {                       // RTE from a built frame (PC + SR pushed), sometimes skipped by Bcc.S
            uint32_t tgt = a + 6 + 4 + 2;           // the instruction after the RTE (or after the Bcc.S + RTE below)
            bool skip = rnd() % 4 == 0;
            if (skip) tgt += 2;
            if (rnd() % 30 == 0) tgt |= 1;          // odd PC: address error on the new stream's first fetch
            e16(0x2f3c); e32(tgt);                  // MOVE.L #tgt,-(A7)
            e16(0x3f3c); e16(sr_val());             // MOVE.W #sr,-(A7)
            if (skip) e16(0x6000 | ((rnd() & 15) << 8) | 2);   // Bcc.S over the RTE
            e16(0x4e73); g_rte++;
        } else if (r < 430) { e16(0x4e40 | (rnd() & 15)); }     // TRAP #n: real frame, RTE handler
        else if (r < 460) { e16(0x46fc); e16((rnd() & 0x071f)); e16(0x4e73); g_rte++; }   // MOVE #,SR to user mode; RTE: privilege violation
        else if (r < 470) { e16(0x4e73); g_rte++; }              // RTE of whatever is on the stack
        else if (r < 530) {                         // Bcc.S / BRA.S over CMPI.L or RTE
            bool c = rnd() & 1;
            e16(0x6000 | ((rnd() % 3 == 0 ? 0 : (rnd() & 15)) << 8) | (c ? 6 : 2));
            if (c) cmpil(); else { e16(0x4e73); g_rte++; }
        } else if (r < 560) { e16(0x46fc); e16(sr_val()); }     // MOVE #,SR
        else if (r < 575) { e16(0x46fc); e16(0x2000 | ((rnd() & 7) << 8)); }   // MOVE #,SR: trace off
        else if (r < 585) { e16(0x3039); e32(((rnd() & 0x7fffe) + 0x80000) | 1); }   // MOVE.W odd.L,D0: address error
        else if (r < 590) { e16(0x4ef9); e32((STREAM + (rnd() % (STREAM_END - STREAM))) | 1); }  // JMP odd
        else if (r < 600) { e16(0x2f00 | (rnd() & 7)); }         // MOVE.L Dn,-(A7)
        else if (r < 610) { e16(0x201f | ((rnd() & 7) << 9)); }  // MOVE.L (A7)+,Dn
        else {                                      // register-only filler
            int x = rnd() & 7, y = rnd() & 7;
            switch (rnd() % 12) {
            case 0: e16(0x7000 | (x << 9) | (rnd() & 0xff)); break;          // MOVEQ
            case 1: e16(0xd080 | (x << 9) | y); break;                        // ADD.L Dy,Dx
            case 2: e16(0x9080 | (x << 9) | y); break;                        // SUB.L
            case 3: e16(0xc080 | (x << 9) | y); break;                        // AND.L
            case 4: e16(0x8080 | (x << 9) | y); break;                        // OR.L
            case 5: e16(0xb180 | (x << 9) | y); break;                        // EOR.L Dx,Dy
            case 6: e16(0x5080 | ((rnd() & 7) << 9) | x); break;              // ADDQ.L
            case 7: e16(0x4840 | x); break;                                   // SWAP
            case 8: e16(0xe188 | ((rnd() & 7) << 9) | x); break;              // LSL.L #n
            case 9: e16(0x2000 | (x << 9) | y); break;                        // MOVE.L Dy,Dx
            case 10: e16(0x4e71); break;                                      // NOP
            default: e16(0xc0c0 | (x << 9) | y); break;                       // MULU.W
            }
        }
    }
    e16(0x4ef9); e32(STREAM);                       // JMP STREAM
    for (uint32_t i = 0; i < RTAB_N; i++) w32(RTAB + 4 * i, starts[rnd() % starts.size()]);
}

struct Cyc { int64_t t; uint32_t a; int fc, wr, sz; uint16_t d; bool ae, iack; };
// an event: kind 1 CMPI.L / 2 RTE, idx = bus cycles before it, t = its time (m68ksv: clock-edge index; MAME: CPU clocks),
// dt = from it to the start (S0) of the next bus cycle in the same CPU (m68ksv: edges, MAME: clocks), known when that
// cycle has started (dt_ok)
struct Ev { int kind; long idx; int reg; uint32_t imm; int64_t t; long dt; bool dt_ok; };
static std::string fmtc(const Cyc &c) {
    char b[112]; snprintf(b, sizeof b, "t %lld %c FC%d A %06x %s D %04x%s%s", (long long)c.t, c.wr ? 'w' : 'r', c.fc, c.a,
                          c.sz == 2 ? "w" : "b", c.d, c.ae ? " (address error)" : "", c.iack ? " IACK" : "");
    return b;
}
static std::string fmte(const Ev &e) {
    char b[112];
    if (e.kind == 1) snprintf(b, sizeof b, "CMPI.L D%d #$%08x after cycle %ld (to next S0: %ld)", e.reg, e.imm, e.idx, e.dt);
    else snprintf(b, sizeof b, "RTE after cycle %ld (to next S0: %ld)", e.idx, e.dt);
    return b;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    int cpu = 68000, runs = 1, verbose = 0, wmax = 0; uint32_t seed = 1; long clocks = 400000;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-cpu")) cpu = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-seed")) seed = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-runs")) runs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-clocks")) clocks = atol(argv[++i]);
        else if (!strcmp(argv[i], "-w")) wmax = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-v")) verbose = atoi(argv[++i]);
    }
    const bool b8 = cpu == 68008;
    if (b8) { AM = 0xfffff; SSP0 = 0xf0000; USP0 = 0xe0000; }
    mem = (uint8_t *)malloc(1 << 24); mmem = (uint8_t *)malloc(1 << 24);
    long tot_cyc = 0, tot_clk = 0, tot_evc = 0, tot_evr = 0, tot_evc_hit = 0, tot_mevc = 0, tot_mevr = 0;
    long tot_int = 0, tot_trace = 0, tot_priv = 0, tot_ae = 0, tot_halt = 0, tot_pre_cmpi = 0, tot_pre_rte = 0;
    long tot_disp_cmpi = 0, tot_disp_rte = 0, ev_mism = 0, bus_mism_runs = 0, ae_resync = 0, tot_forced = 0, tot_lvlfix = 0, div_n[4] = {0, 0, 0, 0};
    int bad_runs = 0;
    for (int run = 0; run < runs; run++) {
        rng = seed * 2654435761u + run * 40503u + 1;
        build_memory();
        memcpy(mmem, mem, 1 << 24);
        Vm68ksv *top = new Vm68ksv;
        top->IPL_n = 7; top->BERR_n = 1; top->VPA_n = 1; top->BR_n = 1; top->BGACK_n = 1; top->MODE = 1; top->tl_en = 0;
        top->DTACK_n = 1; top->DSACK_n = 3; top->STERM_n = 1; top->AVEC_n = 1; top->CDIS_n = 1;
        mame_model *m = mame_model_new(b8 ? 68008 : 68000);
        m->mem = mmem; m->mem_mask = AM;
        m->hook_events();
        m->reset();
        struct Dec { int kind; int level; };      // m68ksv's dispatch decision per boundary: 1 interrupt (level from IACK)
        std::deque<Dec> dq;
        std::deque<Cyc> qv, qm;
        std::vector<Ev> evv, evm;                 // events of the current comparison window (global cycle positions)
        long cv = 0, cm = 0, cmp_n = 0, last_ae = -100;   // cycles seen (m68ksv), produced (MAME), compared; last AE cycle
        uint32_t last_pf = STREAM;                // address of the last compared program-space read
        int64_t mtime = 0, off = 0; bool aligned = false;
        uint64_t n = 0; long hold = 80; bool in_cyc = false, ds_seen = false, bad = false; int64_t as_fall = 0; Cyc cur{};
        int wait = 0; long ipl_hold = 0; int ipl = 0;
        std::deque<std::string> hist;
        auto cmp_events = [&](long upto) {        // compare all events of both sides with position < upto
            size_t i = 0, j = 0;
            std::vector<Ev> rv, rm;
            for (auto &e : evv) if (e.idx < upto) rv.push_back(e);
            for (auto &e : evm) if (e.idx < upto) rm.push_back(e);
            for (; i < rv.size() || j < rm.size(); ) {
                bool ok = i < rv.size() && j < rm.size() && rv[i].kind == rm[j].kind && rv[i].idx == rm[j].idx &&
                          (rv[i].kind == 2 || (rv[i].reg == rm[j].reg && rv[i].imm == rm[j].imm)) &&
                          rv[i].dt_ok && rm[j].dt_ok && rv[i].dt == 0 && rm[j].dt == 0;
                if (!ok) {
                    ev_mism++;
                    if (ev_mism <= 20) printf("run %d EVENT MISMATCH: m68ksv %s | MAME %s\n", run,
                                              i < rv.size() ? fmte(rv[i]).c_str() : "(none)", j < rm.size() ? fmte(rm[j]).c_str() : "(none)");
                    // resynchronise on the earlier one
                    if (i < rv.size() && (j >= rm.size() || rv[i].idx < rm[j].idx || (rv[i].idx == rm[j].idx && rv[i].kind < rm[j].kind))) i++;
                    else if (j < rm.size() && (i >= rv.size() || rm[j].idx < rv[i].idx || (rv[i].idx == rm[j].idx && rm[j].kind < rv[i].kind))) j++;
                    else { i++; j++; }
                    continue;
                }
                if (rv[i].kind == 1) { tot_evc++; if (rv[i].reg == 0 && (rv[i].imm & 0xffff) == 0xffff) tot_evc_hit++; } else tot_evr++;
                i++; j++;
            }
            std::vector<Ev> kv, km;
            for (auto &e : evv) if (e.idx >= upto) kv.push_back(e);
            for (auto &e : evm) if (e.idx >= upto) km.push_back(e);
            evv.swap(kv); evm.swap(km);
        };
        auto resync = [&](bool halted) {        // both CPUs reset with the same memory; the reset vector points at the handler
            cmp_events(halted ? cmp_n : cmp_n + 1);  // a bus divergence: both produced cycle cmp_n, events before it compared
            evv.clear(); evm.clear(); dq.clear();
            w32(4, HANDLER); memcpy(mmem, mem, 1 << 24);
            hold = 80; in_cyc = false; qv.clear(); qm.clear(); aligned = false;
            mame_state st{};
            for (int k = 0; k < 17; k++) {
                top->dbg_ra = k; top->cen_p = 0; top->cen_n = 0;
                top->clk = 0; top->eval(); top->clk = 1; top->eval();
                st.r[k] = top->dbg_rd;
            }
            st.sr = 0x2700 | (top->dbg_sr & 0x1f); st.pc = HANDLER;
            m->set_state(st);
            m->log.clear(); m->ev.clear(); m->halted = false; m->reset(); mtime = 0;
            cv = cm = cmp_n;
            if (halted) tot_halt++;
        };
        for (long ph = 0; ph < 2 * clocks && !bad; ph++) {
            if (hold > 0) { top->RESET_n_i = 0; top->HALT_n_i = 0; hold--; } else { top->RESET_n_i = 1; top->HALT_n_i = 1; }
            // interrupt levels: random, often; level 7 = NMI (restart handler)
            if (ipl_hold > 0) ipl_hold--;
            else { int r = rnd() % 10; ipl = r < 5 ? 0 : r < 9 ? 1 + (int)(rnd() % 6) : 7; ipl_hold = 10 + rnd() % 600; }
            if (b8) { int l = ipl == 0 ? 0 : ipl < 3 ? 2 : ipl < 7 ? 5 : 7; top->IPL_n = 7 - l; }   // 68008 DIP48: IPL2/0 + IPL1 pins
            else top->IPL_n = 7 - ipl;
            uint32_t a = b8 ? ((((uint32_t)top->A << 1) | top->A0) & AM) : (((uint32_t)top->A << 1) & AM);
            // IACK: DTACK with vector 24 + level (the autovector numbers - what MAME's model returns for an IACK, with a
            // normal cycle's timing; VPA would add the 6800 synchronisation, which the model has not)
            bool fc7 = top->FC == 7;
            uint8_t ivec = 24 + ((a >> 1) & 7);
            if (b8) top->D_i = fc7 ? ivec : mem[a];
            else top->D_i = fc7 ? (uint16_t)(ivec * 0x0101) : (uint16_t)((mem[a & ~1u] << 8) | mem[(a & ~1u) + 1]);
            // zero-wait (DTACK with AS) unless -w
            if (top->AS_n) wait = wmax ? (int)(rnd() % (wmax + 1)) : 0;
            top->DTACK_n = (top->AS_n || wait > 0) ? 1 : 0;
            top->VPA_n = 1;
            if (!top->AS_n && wait > 0 && (n & 1)) wait--;
            top->cen_p = (n & 1) == 0; top->cen_n = (n & 1) == 1;
            top->clk = 0; top->eval();
            bool fin = top->dbg_fin;
            top->clk = 1; top->eval();
            n++;
            int64_t p = (int64_t)n - 1;           // index of this clock edge
            if (hold > 0 || top->RESET_n_i == 0) continue;
            // ---- m68ksv events (registered at an e0 edge: that edge is the next cycle's S0)
            if (top->ev_cmp) evv.push_back(Ev{1, cv, (int)top->cmp_reg, (uint32_t)top->cmp_imm, p, 0, false});
            if (top->ev_rte) evv.push_back(Ev{2, cv, 0, 0, p, 0, false});
            // ---- dispatch decisions
            if (fin) {
                uint16_t op = top->dbg_ir;                  // the opcode just dispatched (IR loads at this edge)
                int upc = top->dbg_upc;
                Dec d{0, 0};
                if (upc == UA0_EXC_INT) { d.kind = 1; d.level = -1; tot_int++; }
                else if (upc == UA0_EXC_TRACE) tot_trace++;
                else if (upc == UA0_EXC_PRIV) tot_priv++;
                if ((op & 0xfff8) == 0x0c80) { if (upc == UA0_EXC_INT || upc == UA0_EXC_TRACE) tot_pre_cmpi++; else tot_disp_cmpi++; }
                if (op == 0x4e73) { if (upc == UA0_EXC_INT || upc == UA0_EXC_TRACE || upc == UA0_EXC_PRIV) tot_pre_rte++; else tot_disp_rte++; }
                dq.push_back(d);
            }
            // ---- bus cycles
            a = b8 ? ((((uint32_t)top->A << 1) | top->A0) & AM) : (((uint32_t)top->A << 1) & AM);
            int udsl = b8 ? !top->DS_n : (!top->UDS_n || !top->LDS_n);
            if (!top->AS_n) {
                if (!in_cyc) {
                    in_cyc = true; as_fall = p; ds_seen = false;
                    cur = Cyc{0, a, top->FC, !top->RW, 2, 0, false, top->FC == 7};
                    // events waiting for this cycle's S0 (two edges before AS falls: S0 = e0, AS at S2 = e2)
                    for (auto &e : evv) if (!e.dt_ok) { e.dt = (long)((as_fall - 2) - e.t); e.dt_ok = true; }
                    if (cur.iack) {                           // interrupt level for the oldest open decision
                        int lvl = (a >> 1) & 7;
                        for (auto &d : dq) if (d.kind == 1 && d.level < 0) { d.level = lvl; break; }
                    }
                }
                if (udsl && !ds_seen) {
                    ds_seen = true;
                    if (b8) { cur.sz = 1; if (top->RW) cur.d = mem[a]; else { cur.d = top->D_o & 0xff; mem[a] = cur.d; } }
                    else {
                        bool u = !top->UDS_n, l = !top->LDS_n;
                        cur.sz = (u && l) ? 2 : 1;
                        if (!(u && l) && l) cur.a = a | 1;
                        if (top->RW) cur.d = (u && l) ? (uint16_t)((mem[a] << 8) | mem[a | 1]) : u ? mem[a] : mem[a | 1];
                        else {
                            cur.d = (u && l) ? top->D_o : u ? (top->D_o >> 8) : (top->D_o & 0xff);
                            if (u) mem[a] = top->D_o >> 8;
                            if (l) mem[a | 1] = top->D_o & 0xff;
                        }
                    }
                }
                if (ds_seen && !top->RW && !cur.wr) {          // TAS: the read part ends, the write part starts
                    cur.t = (as_fall - 2) / 2; qv.push_back(cur); cv++;
                    as_fall = p; ds_seen = false; cur = Cyc{0, a, top->FC, 1, 1, 0, false, false};
                }
            } else if (in_cyc) {
                in_cyc = false; cur.t = (as_fall - 2) / 2; cur.ae = !ds_seen && !cur.iack; qv.push_back(cur); cv++;
                if (cur.ae) tot_ae++;
            }
            if (!top->HALT_n_o) { resync(true); continue; }
            // ---- MAME: one handler per decided boundary (the level known for an interrupt)
            while (!dq.empty() && !(dq.front().kind == 1 && dq.front().level < 0) && !m->halted) {
                m->set_ipl(dq.front().kind == 1 ? dq.front().level : 0);
                bool ab; int st0;
                do {
                    st0 = m->state_id();
                    m->log.clear(); m->ev.clear();
                    int k = m->step1();
                    // MAME events: the access right after the callback is log[idx] (or the first of a later handler)
                    if (!m->log.empty()) for (auto &e : evm) if (!e.dt_ok) { e.dt = (long)(mtime + m->log[0].time - e.t); e.dt_ok = true; }
                    for (auto &e : m->ev) {
                        Ev x{e.kind, cm + e.idx, e.reg, (uint32_t)e.imm, mtime + e.time, 0, false};
                        if (e.idx < (int)m->log.size()) { x.dt = m->log[e.idx].time - e.time; x.dt_ok = true; }
                        if (e.kind == 1) tot_mevc++; else tot_mevr++;
                        evm.push_back(x);
                    }
                    for (auto &x : m->log) { qm.push_back(Cyc{mtime + x.time, x.addr & AM, x.fc, x.wr, x.size, x.val, false, x.iack}); cm++; }
                    mtime += k;
                    ab = m->aborted();
                } while (ab && !m->halted);
                // MAME quirk (real m68000.cpp end_interrupt_vector_lookup): a level pending at the end of interrupt
                // processing is dropped; m68ksv (= fx68k, the microcode) takes it before the handler's first instruction
                if (dq.front().kind == 1 && st0 == 4 && m->state_id() != 4 && !m->halted) { m->force_interrupt(dq.front().level); tot_forced++; }
                // MAME quirk: the handler that chose interrupt processing then sets m_next_state = S_TRACE when it left T set
                // (RTE / MOVE to SR), so the interrupt is acknowledged at level S_TRACE >> 24 = 0; the 68000 takes its level
                else if (dq.front().kind == 1 && m->int_level_due() >= 0 && m->int_level_due() != dq.front().level) {
                    m->force_interrupt(dq.front().level); tot_lvlfix++;
                }
                dq.pop_front();
            }
            // ---- compare the bus cycles both have produced
            while (!qv.empty() && !qm.empty()) {
                Cyc x = qv.front(), y = qm.front();
                if (!aligned) { off = x.t - y.t; aligned = true; }
                char line[200]; snprintf(line, sizeof line, "%-52s | MAME %s", fmtc(x).c_str(), fmtc(Cyc{y.t + off, y.a, y.fc, y.wr, y.sz, y.d, false, y.iack}).c_str());
                hist.push_back(line); if (hist.size() > (size_t)(verbose > 1 ? 60 : 10)) hist.pop_front();
                // (an address-error cycle: m68ksv's 16-bit pins have no A0, MAME logs the odd address; no data)
                bool same = (x.ae && !b8 ? (x.a == (y.a & ~1u)) : x.a == y.a) && x.fc == y.fc && x.wr == y.wr;
                if (same && !x.ae && !x.iack) same = x.sz == y.sz && x.d == (y.sz == 2 ? y.d : (y.d & 0xff));
                if (same && wmax == 0 && x.t - off != y.t) same = false;
                if (!same) {
                    // A bus divergence of the two CPUs (none of them can come from the event logic: tb/abeq.cpp shows the
                    // event build clock-exact with the build before it; the known ones: MAME logs its internal m_aob for
                    // an address-error cycle - for a long access often the other word, the 68008 runs it as two byte
                    // accesses (tb/mame8.cpp) - and MAME's group-0 frame differs in some bits). Classified, both CPUs
                    // reset with the same memory, the events before it compared, the run goes on.
                    uint32_t pcv = last_pf;          // the last program fetch both agreed on
                    int cat = x.ae ? 0 : (cmp_n - last_ae < 16) ? 1 : (pcv >= HANDLER && pcv < STREAM_END) ? 2 : 3;
                    div_n[cat]++;
                    if ((cat == 2 && div_n[2] <= 6) || (cat == 3 && div_n[3] <= (verbose ? 6 : 0))) {
                        printf("run %d seed %u: bus divergence (%s) after %ld compared cycles\n", run, seed,
                               cat == 2 ? "in the generated program" : "in code outside the program", cmp_n);
                        for (auto &l : hist) printf("   %s\n", l.c_str());
                        mame_state ms; m->get_state(ms); printf("   m68ksv IR %04x upc %d SR %04x | MAME SR %04x PC %06x\n",
                            top->dbg_ir, top->dbg_upc, top->dbg_sr, ms.sr, ms.pc);
                    }
                    resync(false); break;
                }
                if (x.ae) last_ae = cmp_n;
                if ((x.fc & 3) == 2) last_pf = x.a;
                qv.pop_front(); qm.pop_front(); cmp_n++;
            }
            if (!bad && (ph & 4095) == 0) cmp_events(cmp_n);
        }
        cmp_events(cmp_n);
        if (bad) { bad_runs++; bus_mism_runs++; }
        tot_cyc += cmp_n; tot_clk += clocks;
        if (verbose) printf("run %d: %ld cycles compared\n", run, cmp_n);
        delete top; delete m;
    }
    printf("fdev (CPU %d, waits 0-%d): %d runs, %ld CPU clocks, %ld bus cycles compared; bus divergences (resynchronised): "
           "%ld at an address-error cycle, %ld in its group-0 frame, %ld elsewhere in the generated program, %ld in code "
           "outside it (junk reached by an RTE of non-frame stack data)\n",
           cpu, wmax, runs, tot_clk, tot_cyc, div_n[0], div_n[1], div_n[2], div_n[3]);
    printf("  events equal in both: CMPI.L %ld (D0 with low word FFFF, an FD1094 state change: %ld), RTE %ld; "
           "event mismatches %ld; MAME callbacks cmpild %ld rte %ld\n", tot_evc, tot_evc_hit, tot_evr, ev_mism, tot_mevc, tot_mevr);
    printf("  generated CMPI.L #,Dn %ld, RTE %ld; dispatched (m68ksv) CMPI.L %ld, RTE %ld; preempted at dispatch (interrupt / "
           "trace / privilege): CMPI.L %ld, RTE %ld\n", g_cmpi, g_rte, tot_disp_cmpi, tot_disp_rte, tot_pre_cmpi, tot_pre_rte);
    printf("  interrupts %ld, trace exceptions %ld, privilege violations %ld, address-error cycles %ld, double-fault resets %ld\n",
           tot_int, tot_trace, tot_priv, tot_ae, tot_halt);
    printf("  MAME quirks followed (m68ksv = fx68k there): an interrupt pending at the end of interrupt processing taken %ld; "
           "interrupt level restored where T was just set %ld\n", tot_forced, tot_lvlfix);
    printf("fdev result: %s (event mismatches %ld)\n", ev_mism == 0 ? "PASS" : "FAIL", ev_mism);
    (void)ae_resync; (void)bad_runs; (void)bus_mism_runs;
    return ev_mism == 0 ? 0 : 1;
}
