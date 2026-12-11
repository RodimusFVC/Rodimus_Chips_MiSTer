// tb_m6809.cpp -- lockstep: m6809sv_core (RTL) vs MAME's mc6809e_device (verify/m6809_ref.h), plus a cycle-by-cycle
// check of every RTL bus cycle against the datasheet flowchart (C++ port of rtl/gen/expand_6809.py, Motorola chart
// with the F1 decision: verify/dscmp/README.md).
//
// Memory is random; at the start of every RTL opcode-fetch cycle the instruction about to run is made documented
// (opcode, page-2 opcode, indexed postbyte, TFR / EXG register pair), the same patch going to the reference after it
// has run the previous instruction.  At every RTL opcode fetch: the registers and PC are compared with the reference
// after it ran the previous instruction, that instruction's cycle count, and every one of its bus cycles: against the
// datasheet expansion (address, R/W, dead cycles) and against MAME's log (every non-dummy MAME access: address, R/W,
// written data).
// usage: tb_m6809 [seed] [instructions] [gap] [irq] [halt]
#include "Vtb_top.h"
#include "verilated.h"
#include "../m6809_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>
#include <string>
#include <vector>

// ---------------------------------------------------------------- KONAMI-1: opcode bytes stored encrypted (MAME konami1)
static bool g_kon = false;
static uint8_t kkey(uint16_t a) {
    if (!g_kon) return 0;
    switch (a & 0xA) { case 0x0: return 0x22; case 0x2: return 0x82; case 0x8: return 0x28; default: return 0x88; }
}

// ---------------------------------------------------------------- documented MC6809 opcode set
static bool unary_ok(int lo, bool mem) {
    return lo == 0 || lo == 3 || lo == 4 || lo == 6 || lo == 7 || lo == 8 || lo == 9 || lo == 0xA || lo == 0xC ||
           lo == 0xD || lo == 0xF || (mem && lo == 0xE);
}
static bool legal0(int op) {
    int hi = op >> 4, lo = op & 15;
    switch (hi) {
    case 0: case 6: case 7: return unary_ok(lo, true);
    case 4: case 5: return unary_ok(lo, false);
    case 1: return op == 0x12 || op == 0x13 || op == 0x16 || op == 0x17 || op == 0x19 || op == 0x1A || op == 0x1C ||
                   op == 0x1D || op == 0x1E || op == 0x1F;
    case 2: return true;
    case 3: return op != 0x38 && op != 0x3E;
    default:
        if ((lo == 7 || lo == 0xF) && (hi == 8 || hi == 0xC)) return false;
        if (op == 0xCD) return false;
        return true;
    }
}
static bool legal1(int op) {
    int lo = op & 15, hi = op >> 4;
    if (op >= 0x21 && op <= 0x2F) return true;
    if (op == 0x3F) return true;
    if (hi >= 8 && hi <= 0xB && (lo == 3 || lo == 0xC || lo == 0xE)) return true;
    if (hi >= 9 && hi <= 0xB && lo == 0xF) return true;
    if (hi >= 0xC && lo == 0xE) return true;
    if (hi >= 0xD && lo == 0xF) return true;
    return false;
}
static bool legal2(int op) { int lo = op & 15, hi = op >> 4; return op == 0x3F || (hi >= 8 && hi <= 0xB && (lo == 3 || lo == 0xC)); }
static bool legal_pb(int pb) {
    if (!(pb & 0x80)) return true;
    int lo = pb & 15; bool ind = pb & 0x10;
    if (pb == 0x9F) return true;
    if (lo == 0xF || lo == 7 || lo == 0xA || lo == 0xE) return false;
    if (ind && (lo == 0 || lo == 2)) return false;
    return true;
}
static bool is_idx(int op) { return (op >> 4) == 6 || (op >= 0x30 && op <= 0x33) || ((op & 0x80) && ((op >> 4) & 3) == 2); }
static bool g_tfr_all = false;          // TBTFRALL=1: every TFR / EXG postbyte (undefined / mixed: MAME's rules)
static bool tfr_ok(int pb) {
    if (g_tfr_all) return true;
    int s = pb >> 4, d = pb & 15;
    auto v = [](int r) { return r <= 5 || (r >= 8 && r <= 0xB); };
    return v(s) && v(d) && ((s >= 8) == (d >= 8));
}

// ---------------------------------------------------------------- datasheet expansion (expand_6809.py, Motorola)
struct Cyc { uint16_t a; bool w; bool dead; bool busy = false; bool bs = false; bool idle = false; bool ba = false; int lic = -1; };
struct St { uint16_t pc, x, y, u, s; uint8_t a, b, dp, cc; };
static int sx8(int v) { return (int8_t)v; }
static int sx16(int v) { return (int16_t)v; }

static std::vector<Cyc> expect_insn(const St &s, const std::vector<uint8_t> &M, bool hitachi) {
    std::vector<Cyc> v;
    auto rd = [&](int a) -> int { return M[(uint16_t)a]; };
    auto rd16 = [&](int a) -> int { return rd(a) << 8 | rd(a + 1); };
    auto ad = [&](int a) { v.push_back({(uint16_t)a, false, false}); };
    auto dd = [&](int n = 1) { for (int i = 0; i < n; i++) v.push_back({0xFFFF, false, true}); };
    auto wr = [&](int a) { v.push_back({(uint16_t)a, true, false}); };
    auto busy_last = [&]() { v.back().busy = true; };           // BUSY: the cycle just added
    auto bs_last = [&]() { v.back().bs = true; };
    int pg = 0, O = s.pc, op = rd(O) ^ kkey(O);
    if (op == 0x10 || op == 0x11) { pg = op == 0x10 ? 1 : 2; ad(O); O++; op = rd(O) ^ kkey(O); }
    if (pg == 1 && !legal1(op)) pg = 0;
    if (pg == 2 && !legal2(op)) pg = 0;
    ad(O);
    int sp = s.s;
    bool use_u = op == 0x36 || op == 0x37;
    if (use_u) sp = s.u;
    auto push = [&]() { sp = (uint16_t)(sp - 1); wr(sp); };
    auto pull = [&]() { ad(sp); sp = (uint16_t)(sp + 1); };
    int cc = s.cc;
    int C = cc & 1, V = cc >> 1 & 1, Z = cc >> 2 & 1, N = cc >> 3 & 1;
    auto cond = [&](int lo) -> bool {
        switch (lo) {
        case 0: return true; case 1: return false; case 2: return !(C | Z); case 3: return C | Z;
        case 4: return !C; case 5: return C; case 6: return !Z; case 7: return Z; case 8: return !V; case 9: return V;
        case 0xA: return !N; case 0xB: return N; case 0xC: return N == V; case 0xD: return N != V;
        case 0xE: return !Z && N == V; default: return Z || N != V;
        }
    };
    auto bsr_tail = [&](int sub) { if (hitachi) dd(); else ad(sub); dd(); push(); push(); };
    int hi = op >> 4, lo = op & 15;
    // relative
    if (hi == 2 && pg == 0) { ad(O + 1); dd(); return v; }
    if (hi == 2 && pg == 1) { ad(O + 1); ad(O + 2); dd(); if (cond(lo)) dd(); return v; }
    if (op == 0x16 || op == 0x17) { ad(O + 1); ad(O + 2); dd(); dd(); if (op == 0x17) bsr_tail((uint16_t)(O + 3 + rd16(O + 1))); return v; }
    if (op == 0x8D) { ad(O + 1); dd(); bsr_tail((uint16_t)(O + 2 + sx8(rd(O + 1)))); return v; }
    // inherent / register
    switch (op) {
    case 0x3A: ad(O + 1); dd(); return v;
    case 0x39: ad(O + 1); pull(); pull(); dd(); return v;
    case 0x3D: ad(O + 1); dd(9); return v;
    case 0x3F: {
        int vec = pg == 1 ? 0xFFF4 : pg == 2 ? 0xFFF2 : 0xFFFA;
        ad(O + 1); dd(); for (int i = 0; i < 12; i++) push(); dd(); ad(vec); busy_last(); bs_last(); ad(vec + 1); bs_last(); dd(); return v; }
    case 0x3B: { ad(O + 1); int c2 = rd(sp); pull(); if (c2 & 0x80) for (int i = 0; i < 9; i++) pull();
                 pull(); pull(); ad(sp); return v; }
    case 0x1E: ad(O + 1); dd(6); return v;
    case 0x1F: ad(O + 1); dd(4); return v;
    case 0x34: case 0x36: { int m = rd(O + 1); ad(O + 1); dd(2); ad(sp);
        for (int b = 7; b >= 0; b--) if (m >> b & 1) { push(); if (b >= 4) push(); } return v; }
    case 0x35: case 0x37: { int m = rd(O + 1); ad(O + 1); dd(2);
        for (int b = 0; b < 8; b++) if (m >> b & 1) { pull(); if (b >= 4) pull(); } ad(sp); return v; }
    case 0x1A: case 0x1C: ad(O + 1); ad(O + 2); return v;
    case 0x13: ad(O + 1); return v;                                         // SYNC: + wait, last cycle (bench)
    case 0x3C: ad(O + 1); ad(O + 2); dd(); for (int i = 0; i < 12; i++) push(); return v;   // CWAI: + wait, vector
    default: break;
    }
    if (hi == 4 || hi == 5 || op == 0x12 || op == 0x19 || op == 0x1D) { ad(O + 1); return v; }
    // memory: mode and operation
    enum { RD8, ST8, LD16, ST16, RMW, TST, AR16, JSR, JMP, LEA } kind;
    int mode;    // 0 imm 1 dir 2 idx 3 ext
    if (hi == 0 || hi == 6 || hi == 7) { mode = hi == 0 ? 1 : hi == 6 ? 2 : 3; kind = lo == 0xE ? JMP : lo == 0xD ? TST : RMW; }
    else if (op >= 0x30 && op <= 0x33) { mode = 2; kind = LEA; }
    else {
        mode = (op >> 4) & 3;
        switch (lo) {
        case 3: kind = AR16; break;
        case 7: kind = ST8; break;
        case 0xC: kind = (op & 0x40) ? LD16 : AR16; break;
        case 0xD: kind = (op & 0x40) ? ST16 : JSR; break;
        case 0xE: kind = LD16; break;
        case 0xF: kind = ST16; break;
        default: kind = RD8;
        }
    }
    int ea = 0;
    if (mode == 1) { ad(O + 1); dd(); ea = s.dp << 8 | rd(O + 1); }
    else if (mode == 3) { ad(O + 1); ad(O + 2); dd(); ea = rd16(O + 1); }
    else if (mode == 2) {
        int pb = rd(O + 1); ad(O + 1);
        int rn = pb >> 5 & 3;
        int R = rn == 0 ? s.x : rn == 1 ? s.y : rn == 2 ? s.u : s.s;
        int Rn = R;
        bool ind = (pb & 0x90) == 0x90;
        if (!(pb & 0x80)) { ad(O + 2); dd(); int o = pb & 0x1F; ea = R + (o & 0x10 ? o - 32 : o); }
        else switch (pb & 15) {
            case 0: ad(O + 2); dd(2); ea = R; Rn = R + 1; break;
            case 1: ad(O + 2); dd(3); ea = R; Rn = R + 2; break;
            case 2: ad(O + 2); dd(2); ea = R - 1; Rn = R - 1; break;
            case 3: ad(O + 2); dd(3); ea = R - 2; Rn = R - 2; break;
            case 4: ad(O + 2); ea = R; break;
            case 5: ad(O + 2); dd(); ea = R + sx8(s.b); break;
            case 6: ad(O + 2); dd(); ea = R + sx8(s.a); break;
            case 8: ad(O + 2); dd(); ea = R + sx8(rd(O + 2)); break;
            case 9: ad(O + 2); ad(O + 3); dd(3); ea = R + sx16(rd16(O + 2)); break;
            case 0xB: ad(O + 2); ad(O + 3); dd(3); ea = R + (s.a << 8 | s.b); break;
            case 0xC: ad(O + 2); dd(); ea = O + 3 + sx8(rd(O + 2)); break;
            case 0xD: ad(O + 2); ad(O + 3); dd(4); ea = O + 4 + sx16(rd16(O + 2)); break;
            default:  ad(O + 2); ad(O + 3); dd(); ea = rd16(O + 2); break;          // [n16]
        }
        ea = (uint16_t)ea;
        if (rn == 3) sp = (uint16_t)Rn;          // ,S+ etc. move the stack before a JSR's pushes
        if (ind) { ad(ea); busy_last(); ad(ea + 1); dd(); ea = rd16(ea); }
    }
    bool imm = mode == 0;
    switch (kind) {
    case RD8:  if (imm) ad(O + 1); else ad(ea); break;
    case ST8:  wr(ea); break;
    // BUSY (6809E pin description): read and modify cycles of a read-modify-write; first byte of a double-byte
    // operand access (not immediate: #unverified); first byte of an indirect / vector fetch
    case LD16: if (imm) { ad(O + 1); ad(O + 2); } else { ad(ea); busy_last(); ad(ea + 1); } break;
    case ST16: wr(ea); busy_last(); wr(ea + 1); break;
    case RMW:  ad(ea); busy_last(); dd(); busy_last(); wr(ea); break;
    case TST:  ad(ea); dd(2); break;
    case AR16: if (imm) { ad(O + 1); ad(O + 2); } else { ad(ea); busy_last(); ad(ea + 1); } dd(); break;
    case JSR:  ad(ea); dd(); push(); push(); break;
    case LEA:  dd(); break;
    case JMP:  break;
    }
    return v;
}
static std::vector<Cyc> expect_int(uint16_t pc, uint16_t s, bool firq, uint16_t vec) {
    std::vector<Cyc> v;
    v.push_back({pc, false, false}); v.push_back({pc, false, false}); v.push_back({0xFFFF, false, true});
    int n = firq ? 3 : 12;
    for (int i = 0; i < n; i++) { s--; v.push_back({s, true, false}); }
    v.push_back({0xFFFF, false, true}); v.push_back({vec, false, false, true, true});
    v.push_back({(uint16_t)(vec + 1), false, false, false, true}); v.push_back({0xFFFF, false, true});
    return v;
}

template <class DEV> static int run(int argc, char **argv) {
    unsigned seed = argc > 1 ? strtoul(argv[1], 0, 0) : 1;
    long ninst = argc > 2 ? strtol(argv[2], 0, 0) : 100000;
    int gap = argc > 3 ? atoi(argv[3]) : 0;
    int irq_mode = argc > 4 ? atoi(argv[4]) : 0;
    int halt_mode = argc > 5 ? atoi(argv[5]) : 0;
    (void)halt_mode;
    std::mt19937 rng(seed);
    g_tfr_all = getenv("TBTFRALL") && atoi(getenv("TBTFRALL"));
    std::vector<uint8_t> mem(65536);
    for (auto &b : mem) b = rng() & 0xFF;
    auto excluded = [&](int op) { return irq_mode < 2 && (op == 0x13 || op == 0x3C); };   // SYNC / CWAI: irq mode 2

    m6809_ref<DEV> r;
    r.power_up();
    for (int i = 0; i < 65536; i++) r.mem[i] = mem[i];
    r.reset();                      // MAME: vector fetch now; the RTL does its own Figure 6 sequence
    r.bus_log.clear();

    Vtb_top *t = new Vtb_top;
    t->halt_n = 1; t->irq_n = 1; t->firq_n = 1; t->nmi_n = 1; t->mrdy = 1; t->dmabreq_n = 1; t->cen4 = 1; t->reset_n = 0; t->clk = 0;
    int dma_mode = getenv("TBDMA") ? atoi(getenv("TBDMA")) : 0;      // random DMA / BREQ requests (MC6809)
    int mrdy_mode = getenv("TBMRDY") ? atoi(getenv("TBMRDY")) : 0;   // random MRDY stretches
    long dma_cycles = 0, dma_err = 0, dma_reqs = 0, mrdy_stretch = 0, mrdy_err = 0;
    // independent model of the DMA / BREQ protocol (datasheet text + Figures 13 / 14)
    int xd_ph = 0, xd_cnt = 0, xd_idle = 0, dma_left = 0, mrdy_left = 0; bool dma_due = false;
    struct RC { uint16_t a; uint8_t d; bool w; bool dead; bool fetch; bool avma, lic, busy, ba, bs; };
    std::vector<RC> cyc;            // RTL cycles since the current instruction's fetch
    long ncyc = 0, fixed_at = -1, rtl_int = 0, pins_cyc = -1;
    int pins_lag = 0;               // pins of a new cycle appear on the 2nd clk edge after its predecessor's cyc_end
    std::vector<uint16_t> patches;
    std::vector<uint16_t> fetch_count(65536, 0);
    std::vector<long> cov(3 * 256, 0), cov_pb(256, 0);   // executed (page, opcode), indexed postbytes
    long loops_broken = 0;

    auto fix = [&](uint16_t pc0) {
        auto setb = [&](uint16_t a, uint8_t v) { mem[a] = v; patches.push_back(a); };
        auto seto = [&](uint16_t a, uint8_t v) { setb(a, v ^ kkey(a)); };   // an opcode byte
        int op = mem[pc0] ^ kkey(pc0), pg = 0; uint16_t p = pc0;
        if (++fetch_count[pc0] > 300) {          // a tight loop: give this address another instruction
            int v; do v = rng() & 255; while (!legal0(v) || v == 0x10 || v == 0x11 || excluded(v));
            seto(pc0, v); op = v; loops_broken++;
            std::fill(fetch_count.begin(), fetch_count.end(), 0);
        }
        if (irq_mode && (t->dbg_cc & 0x50) && rng() % 40 == 0) {    // let interrupts in: ANDCC clearing I / F
            seto(pc0, 0x1C); setb(pc0 + 1, (uint8_t)(rng() | 0xAF) & ~(rng() & 0x50)); op = 0x1C;
        }
        if (op == 0x10 || op == 0x11) {
            pg = op == 0x10 ? 1 : 2; p = pc0 + 1;
            int o2 = mem[p] ^ kkey(p);
            if (!(pg == 1 ? legal1(o2) : legal2(o2))) { int v; do v = rng() & 255; while (!(pg == 1 ? legal1(v) : legal2(v))); seto(p, v); }
            op = mem[p] ^ kkey(p);
        } else if (!legal0(op) || excluded(op)) {
            if (rng() % 6 == 0) {
                pg = 1 + rng() % 2; p = pc0 + 1;
                int v; do v = rng() & 255; while (!(pg == 1 ? legal1(v) : legal2(v)));
                seto(pc0, pg == 1 ? 0x10 : 0x11); seto(p, v); op = v;
            } else {
                int v; do v = rng() & 255; while (!legal0(v) || v == 0x10 || v == 0x11 || excluded(v));
                seto(pc0, v); op = v;
            }
        }
        if (is_idx(op) && !legal_pb(mem[(uint16_t)(p + 1)])) { int v; do v = rng() & 255; while (!legal_pb(v)); setb(p + 1, v); }
        cov[pg * 256 + op]++;
        if (is_idx(op)) cov_pb[mem[(uint16_t)(p + 1)]]++;
        if (pg == 0 && (op == 0x1E || op == 0x1F) && !tfr_ok(mem[(uint16_t)(p + 1)])) {
            int v; do v = rng() & 255; while (!tfr_ok(v)); setb(p + 1, v); }
    };

    // interrupt lines: new levels decided at an instruction's fetch, driven to the RTL at the start of its
    // second-to-last cycle (sampled at that cycle's Q fall, acted on at the instruction's end), and given to the
    // reference after it has run that instruction (MAME checks at the next boundary)
    long sched_at = -1;
    int nx_irq = 1, nx_firq = 1, nx_nmi = 1;
    int ref_irq = -1, ref_firq = -1, ref_nmi = -1;       // pending for the reference (-1 = no change)
    auto apply_lines = [&]() {
        if (nx_irq != (int)t->irq_n) { t->irq_n = nx_irq; ref_irq = !nx_irq; }
        if (nx_firq != (int)t->firq_n) { t->firq_n = nx_firq; ref_firq = !nx_firq; }
        if (nx_nmi != (int)t->nmi_n) { t->nmi_n = nx_nmi; ref_nmi = !nx_nmi; }
    };
    // SYNC / CWAI: the bench wakes them with one line, asserted at the start of the w-th wait cycle
    struct Special { int kind = 0, w = 0, line = 0, cnt = 0; bool applied = false; uint8_t cc = 0; } sp;
    // HALT: asserted at an instruction's second-to-last cycle, released at the end of the h-th halted cycle
    long halt_sched = -1; int halt_h = 0, halt_cnt = 0; bool halt_on = false; long halts = 0; int halt_seen_h = -1;
    auto line_set = [&](int line, int v) {
        if (line == 0) t->irq_n = v; else if (line == 1) t->firq_n = v; else t->nmi_n = v; };
    int eq_qq = (int)(seed * 2654435761u >> 30) & 3;       // power-up phase of the board's E / Q
    t->e_in = 0; t->q_in = 0;
    bool q_apply = false; long q_checked = 0, q_err = 0, q_applied = 0;
    auto clk1 = [&]() {
        if (t->reset_n && t->dbg_fetchcyc && pins_cyc == ncyc && fixed_at != ncyc) { fix(t->a); fixed_at = ncyc; }
        t->din = mem[t->a];
        // E / Q levels for an EXTEQ build: every cen4 event is the next quadrature edge (Q rise, E rise, Q fall,
        // E fall); the counter free-runs from power-up like a board clock (random phase at reset release)
        if (t->cen4) { switch (eq_qq) { case 0: t->q_in = 1; break; case 1: t->e_in = 1; break;
                                         case 2: t->q_in = 0; break; default: t->e_in = 0; } eq_qq = (eq_qq + 1) & 3; }
        if (mrdy_mode && t->cen4) { if (mrdy_left > 0) { mrdy_left--; t->mrdy = 0; } else { t->mrdy = 1; if (rng() % 60 == 0) mrdy_left = 1 + rng() % 5; } }
        // the enable of this clk, from the clock state before it (core e / q): Q rise / E rise
        bool ev_qrise = t->cen4 && !t->q && !t->e, ev_erise = t->cen4 && t->q && !t->e;
        uint8_t lab0 = t->lic << 2 | t->avma << 1 | t->busy;
        t->eval();
        if (t->reset_n && t->cen4 && t->e && !t->q && pins_cyc == ncyc) {     // ph3: does this enable end the cycle?
            bool stretchable = t->dbg_dma || !t->dbg_dead;
            bool exp_end = t->mrdy || !stretchable;
            if (!t->mrdy && stretchable) mrdy_stretch++;
            if ((bool)t->cyc_end != exp_end) { if (mrdy_err < 5) printf("MRDY: cycle end %d, expected %d (dead %d dma %d mrdy %d)\n", t->cyc_end, exp_end, t->dbg_dead, t->dbg_dma, t->mrdy); mrdy_err++; }
        }
        if (t->cyc_end && t->reset_n && t->dbg_dma) {
            // a DMA / BREQ cycle: compare with the model, keep it out of the instruction's cycles
            bool exp_ba = xd_ph != 3 && xd_ph != 4;
            if (xd_ph == 0 || xd_ph == 5 || t->ba != exp_ba || t->bs != exp_ba || t->drive) {
                if (dma_err < 5) printf("DMA: rtl dma cycle ba %d bs %d drive %d, model phase %d\n", t->ba, t->bs, t->drive, xd_ph); dma_err++; }
            dma_cycles++;
        } else if (t->cyc_end && t->reset_n && (xd_ph != 0 && xd_ph != 5)) {
            if (dma_err < 5) printf("DMA: rtl CPU cycle, model phase %d\n", xd_ph); dma_err++;
        }
        if (t->cyc_end && t->reset_n) {
            // model step on the level sampled at this E fall
            bool req = !t->dmabreq_n;
            switch (xd_ph) {
            case 0: if (req) { xd_ph = 1; xd_idle = 0; } else if (xd_idle < 2) { if (++xd_idle == 2) xd_cnt = 0; } break;
            case 1: case 6: xd_ph = req ? 2 : 3; break;
            case 2: if (!req) xd_ph = 3; else if (++xd_cnt == 14) { xd_ph = 4; xd_cnt = 0; } break;
            case 3: xd_ph = 0; xd_idle = 0; break;
            case 4: xd_ph = 5; break;
            default: xd_ph = req ? 6 : 0; break;
            }
            dma_due = dma_mode;                          // change the pin after this edge (not in the E-fall race)
        }
        if (t->cyc_end && t->reset_n && !t->dbg_dma) {
            ncyc++;
            cyc.push_back({(uint16_t)t->a, (uint8_t)t->dout, !t->rw, (bool)t->dbg_dead, (bool)t->dbg_fetchcyc,
                           (bool)t->avma, (bool)t->lic, (bool)t->busy, (bool)t->ba, (bool)t->bs});
            // quarter check: the scheduled lines change between E rise and Q fall of this cycle (applied after the E
            // rise enable): a core sampling at Q fall (datasheet) sees them in this cycle, one sampling earlier does not
            if (sched_at >= 0 && ncyc >= sched_at) { q_apply = true; sched_at = -1; }
            if (halt_sched >= 0 && ncyc >= halt_sched) { t->halt_n = 0; halt_on = true; halt_cnt = 0; halt_sched = -1; }
            else if (halt_on && t->ba && t->bs && ++halt_cnt == halt_h) { t->halt_n = 1; halt_on = false; halt_seen_h = halt_h; }
            if (sp.kind && !sp.applied && ++sp.cnt == (sp.kind == 1 ? sp.w : 14 + sp.w)) { line_set(sp.line, 0); sp.applied = true; }
            if (!t->rw && t->drive) mem[t->a] = t->dout;
            pins_lag = 2;
        }
        t->clk = 1; t->eval();
        {   // LIC / AVMA / BUSY change only on a Q rise enable (datasheet)
            uint8_t lab1 = t->lic << 2 | t->avma << 1 | t->busy;
            if (t->reset_n && lab1 != lab0) { q_checked++; if (!ev_qrise) { if (q_err < 5) printf("QUARTER: LIC/AVMA/BUSY %X -> %X not at a Q rise\n", lab0, lab1); q_err++; } }
        }
        if (q_apply && ev_erise) { apply_lines(); q_apply = false; q_applied++; }
        if (pins_lag && --pins_lag == 0) pins_cyc = ncyc;
        if (dma_due) {
            dma_due = false;
            if (dma_left > 0) { if (--dma_left == 0) t->dmabreq_n = 1; }
            else if (rng() % 400 == 0) { t->dmabreq_n = 0; dma_left = 1 + rng() % 40; dma_reqs++; }
        }
        if (t->dbg_int) rtl_int++;
        t->clk = 0; t->eval();
    };
    for (int i = 0; i < 8; i++) clk1();
    t->reset_n = 1;

    long fetches = 0, errors = 0, bus_checked = 0, bus_err = 0, ref_checked = 0, ref_err = 0, since_fetch = 0;
    long pin_checked = 0, pin_err = 0;
    long ints = 0, rtl_int_seen = 0;
    St ist{}; std::vector<Cyc> iexp; bool have_i = false; int iop = 0;   // iop: opcode byte at the instruction start
    std::deque<std::string> hist;
    auto dump_hist = [&]() { for (auto &h : hist) printf("%s\n", h.c_str()); };

    while (fetches < ninst && errors < 10) {
        int idle = gap ? rng() % (gap + 1) : 0;
        t->cen4 = 0; for (int i = 0; i < idle; i++) clk1();
        t->cen4 = 1; clk1();
        if (++since_fetch > 400000) { printf("HANG: no opcode fetch for 400000 clk (PC %04X)\n", t->dbg_pc); errors++; break; }
        if (!t->dbg_ifetch) continue;
        since_fetch = 0;
        fetches++;
        uint16_t fpc = t->dbg_pc - 1;
        // cycles of the previous instruction (+ an interrupt entry) = everything before this fetch
        RC fetch_now = cyc.back(); cyc.pop_back();
        if (fetches > 1) {
            Special done = sp; sp = Special{};
            int hh = halt_seen_h; halt_seen_h = -1;
            r.step();
            int mame_total = r.last_cycles;
            if (ref_irq >= 0)  { r.set_input_line(M6809_IRQ_LINE, ref_irq ? ASSERT_LINE : CLEAR_LINE); ref_irq = -1; }
            if (ref_firq >= 0) { r.set_input_line(M6809_FIRQ_LINE, ref_firq ? ASSERT_LINE : CLEAR_LINE); ref_firq = -1; }
            if (ref_nmi >= 0)  { r.set_input_line(INPUT_LINE_NMI, ref_nmi ? ASSERT_LINE : CLEAR_LINE); ref_nmi = -1; }
            int refent = 0;
            uint16_t ref_pc_insn = r.pc();                  // PC after the instruction = the PC an entry stacks
            std::vector<bus_ev> insn_log = r.bus_log;
            auto more = [&]() {                             // one more reference step, its log appended
                r.bus_log.clear(); r.step();
                for (auto ev : r.bus_log) { ev.cyc += mame_total; insn_log.push_back(ev); }
                mame_total += r.last_cycles;
            };
            if (done.kind) {
                if (!r.last_wait) { printf("%s: the reference did not wait (fetch %ld)\n", done.kind == 1 ? "SYNC" : "CWAI", fetches); errors++; }
                r.set_input_line(done.line == 0 ? M6809_IRQ_LINE : done.line == 1 ? M6809_FIRQ_LINE : INPUT_LINE_NMI, ASSERT_LINE);
                more();                                     // SYNC: the wake cycle; CWAI: the vector fetch
                ref_pc_insn = r.pc();
                if (done.kind == 2 && !r.last_irq_entry) { printf("CWAI: the reference took no interrupt (fetch %ld)\n", fetches); errors++; }
            }
            if (rtl_int > rtl_int_seen) {
                more(); refent = 1; ints++;
                if (!r.last_irq_entry) { printf("RTL took an interrupt, the reference did not (fetch %ld)\n", fetches); errors++; }
            }
            r.bus_log = insn_log;
            rtl_int_seen = rtl_int;
            for (uint16_t a : patches) r.mem[a] = mem[a];
            patches.clear();
            bool ok = true;
            // ---- datasheet check of the previous instruction
            std::vector<Cyc> efull;
            if (have_i) {
                std::vector<Cyc> &e = efull; e = iexp;
                Cyc tri{0xFFFF, false, false}; tri.idle = true;
                if (done.kind == 1) {                       // SYNC: w+1 wait cycles (BA = 1), last cycle (BA = 0)
                    for (int k = 0; k <= done.w; k++) { Cyc c = tri; c.ba = true; c.lic = 1; e.push_back(c); }
                    Cyc l = tri; l.idle = false; l.lic = 1; e.push_back(l);
                    for (size_t k = 0; k < e.size(); k++) e[k].lic = k >= 1;
                }
                if (done.kind == 2) {                       // CWAI: w+1 dead wait cycles, vector, dead
                    uint16_t vv = done.line == 0 ? 0xFFF8 : done.line == 1 ? 0xFFF6 : 0xFFFC;
                    for (int k = 0; k <= done.w; k++) e.push_back({0xFFFF, false, true});
                    e.push_back({vv, false, false, true, true}); e.push_back({(uint16_t)(vv + 1), false, false, false, true});
                    e.push_back({0xFFFF, false, true});
                    for (size_t k = 0; k < e.size(); k++) e[k].lic = k + 1 == e.size();
                }
                if (hh >= 0) {                              // HALT: h+2 halted cycles (BA = BS = 1), release cycle
                    for (int k = 0; k < hh + 2; k++) { Cyc c = tri; c.ba = true; c.bs = true; e.push_back(c); }
                    Cyc rl = tri; rl.idle = false; e.push_back(rl);
                }
                if (refent) {
                    bool firq = r.last_irq_line == M6809_FIRQ_LINE;
                    uint16_t vecv = firq ? 0xFFF6 : r.last_irq_line == INPUT_LINE_NMI ? 0xFFFC : 0xFFF8;
                    uint16_t epc = ref_pc_insn;
                    auto ie = expect_int(epc, (uint16_t)(t->dbg_s + (firq ? 3 : 12)), firq, vecv);
                    e.insert(e.end(), ie.begin(), ie.end());
                }
                if (e.size() != cyc.size()) {
                    if (bus_err < 5) printf("bus: op at %04X: datasheet %zu cycles, rtl %zu\n", ist.pc, e.size(), cyc.size());
                    bus_err++; ok = false;
                } else for (size_t k = 0; k < e.size(); k++) {
                    bool bad = e[k].a != cyc[k].a || e[k].w != cyc[k].w || e[k].dead != cyc[k].dead;
                    if (bad && bus_err < 5) printf("bus: op %02X %02X at %04X cycle %zu: datasheet %04X %c%s | rtl %04X %c%s\n",
                        mem[ist.pc], mem[(uint16_t)(ist.pc + 1)], ist.pc, k + 1, e[k].a, e[k].w ? 'W' : 'R', e[k].dead ? " dead" : "",
                        cyc[k].a, cyc[k].w ? 'W' : 'R', cyc[k].dead ? " dead" : "");
                    bus_err += bad; bus_checked++; ok &= !bad;
                }
            }
            // ---- pins: LIC (last cycle of the instruction and the whole entry), AVMA (next cycle valid), BUSY, BS, BA
            if (have_i && efull.size() == cyc.size()) {
                size_t ni = iexp.size(), n = cyc.size();
                const std::vector<Cyc> &e = efull;
                for (size_t k = 0; k < n; k++) {
                    bool exp_lic = e[k].lic >= 0 ? e[k].lic : k + 1 >= ni;
                    bool next_dead = (k + 1 < n) ? e[k + 1].dead : false;
                    bool exp_avma = !(e[k].idle || next_dead);
                    bool exp_busy = e[k].busy;
                    bool exp_bs = e[k].bs;
                    const RC &c = cyc[k];
                    bool bad = c.lic != exp_lic || c.avma != exp_avma || c.busy != exp_busy || c.bs != exp_bs || c.ba != e[k].ba;
                    if (bad && pin_err < 5) printf("pins: op %02X at %04X cycle %zu/%zu: lic %d avma %d busy %d bs %d ba %d | expected lic %d avma %d busy %d bs %d ba %d\n",
                        mem[ist.pc], ist.pc, k + 1, n, c.lic, c.avma, c.busy, c.bs, c.ba, exp_lic, exp_avma, exp_busy, exp_bs, e[k].ba);
                    pin_err += bad; pin_checked++; ok &= !bad;
                }
            }
            // ---- MAME check: real accesses, written data, cycle count
            {
                // the reference log covers the instruction (+ entry); stamps 1..n
                // RTL cycles the reference does not have: SYNC wait (w+1, for MAME's 1 wake cycle), CWAI wait
                // (w+1 for MAME's leading dummy), HALT (h+2 halted + release)
                // SYNC: 2 + (w+1) + 1 vs MAME 2 + 1 wake; CWAI: 16 + (w+1) + 3 vs MAME 16 + 4; HALT: + (h+2) + 1
                long extra = done.kind == 1 ? done.w + 1 : done.kind == 2 ? done.w : hh >= 0 ? hh + 3 : 0;
                int after = done.kind == 1 ? 3 : done.kind == 2 ? 17 : (int)iexp.size();   // MAME cycles > after shift
                long rc = mame_total;
                if ((long)cyc.size() != rc + extra) { if (ref_err < 5) printf("cycles: ref %ld (+%ld) rtl %zu (PC %04X)\n", rc, extra, cyc.size(), ist.pc); ref_err++; ok = false; }
                else for (auto &ev : r.bus_log) {
                    if ((done.kind == 1 && ev.cyc == 3) || (done.kind == 2 && ev.cyc == 17)) continue;
                    long idx = ev.cyc - 1 + (ev.cyc > after ? extra : 0);
                    const RC &c = cyc[idx];
                    bool rts_last = iop == 0x39 && (size_t)ev.cyc == iexp.size();   // K5
                    if (ev.dummy || rts_last) continue;
                    bool bad = c.a != ev.addr || c.w != ev.write || (ev.write && c.d != ev.data);
                    if (bad && ref_err < 5) printf("ref bus: PC %04X cycle %d: ref %04X %c %02X | rtl %04X %c %02X\n", ist.pc, ev.cyc,
                        ev.addr, ev.write ? 'W' : 'R', ev.data, c.a, c.w ? 'W' : 'R', c.d);
                    ref_err += bad; ref_checked++; ok &= !bad;
                }
            }
            r.bus_log.clear();
            // ---- state
            if (r.pc() != fpc) { printf("PC diverged: RTL fetch %04X ref PC %04X (fetch %ld)\n", fpc, r.pc(), fetches); ok = false; }
            if (r.a() != t->dbg_a || r.b() != t->dbg_b || r.x() != t->dbg_x || r.y() != t->dbg_y || r.u() != t->dbg_u ||
                r.s() != t->dbg_s || r.dp() != t->dbg_dp || r.cc() != t->dbg_cc) {
                printf("MISMATCH fetch %ld PC %04X: ref A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X DP=%02X CC=%02X | rtl A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X DP=%02X CC=%02X\n",
                    fetches, fpc, r.a(), r.b(), r.x(), r.y(), r.u(), r.s(), r.dp(), r.cc(),
                    t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_y, t->dbg_u, t->dbg_s, t->dbg_dp, t->dbg_cc);
                ok = false;
            }
            if (!ok) {
                errors++;
                if (errors == 1) { dump_hist(); printf("  bytes at %04X:", ist.pc); for (int k = 0; k < 6; k++) printf(" %02X", mem[(uint16_t)(ist.pc + k)]); printf("\n");
                    printf("  rtl cycles:"); for (auto &c : cyc) printf(" %04X%c%s", c.a, c.w ? 'w' : 'r', c.dead ? "d" : ""); printf("\n");
                    printf("  exp cycles:"); for (auto &c : iexp) printf(" %04X%c%s", c.a, c.w ? 'w' : 'r', c.dead ? "d" : ""); printf("\n"); }
                // resync the reference to the RTL
                r.set_pc(fpc); r.set_a(t->dbg_a); r.set_b(t->dbg_b); r.set_x(t->dbg_x); r.set_y(t->dbg_y); r.set_u(t->dbg_u);
                r.set_s(t->dbg_s); r.set_dp(t->dbg_dp); r.set_cc(t->dbg_cc);
                for (int i = 0; i < 65536; i++) r.mem[i] = mem[i];
            }
        } else {
            for (uint16_t a : patches) r.mem[a] = mem[a];
            patches.clear();
            if (r.pc() != fpc) { printf("reset: RTL first fetch %04X, ref PC %04X\n", fpc, r.pc()); errors++; }
            // reset sequence (Figure 6): after RESET rises FFFE x3, vector high @ FFFE (BS, BUSY), low @ FFFF (BS),
            // VMA cycle @ FFFF (LIC), then the first fetch
            std::vector<Cyc> e = {{0xFFFE, false, false}, {0xFFFE, false, false}, {0xFFFE, false, false},
                                  {0xFFFE, false, false, true, true}, {0xFFFF, false, false, false, true}, {0xFFFF, false, true}};
            bool bad = cyc.size() != e.size();
            for (size_t k = 0; !bad && k < e.size(); k++) {
                bool nd = k + 1 < e.size() ? e[k + 1].dead : false;
                bad |= cyc[k].a != e[k].a || cyc[k].w || cyc[k].dead != e[k].dead || cyc[k].busy != e[k].busy ||
                       cyc[k].bs != e[k].bs || cyc[k].ba || cyc[k].lic != (k + 1 == e.size()) || cyc[k].avma != !nd;
            }
            if (bad) { printf("reset sequence differs from Figure 6:"); for (auto &c : cyc) printf(" %04X%s%s%s%s", c.a, c.bs ? "s" : "",
                       c.busy ? "b" : "", c.lic ? "l" : "", c.avma ? "v" : ""); printf("\n"); errors++; }
            bus_checked += e.size();
            r.bus_log.clear();
        }
        // ---- the instruction now starting
        ist = {fpc, t->dbg_x, t->dbg_y, t->dbg_u, t->dbg_s, t->dbg_a, t->dbg_b, t->dbg_dp, t->dbg_cc};
        iexp = expect_insn(ist, mem, false);
        have_i = true;
        int op0 = mem[fpc] ^ kkey(fpc); iop = op0;
        if (irq_mode >= 2 && (op0 == 0x13 || op0 == 0x3C)) {
            // all lines inactive (RTL now, reference before it runs this instruction), then one waking line
            sched_at = -1;
            if (!t->irq_n)  { t->irq_n = 1;  r.set_input_line(M6809_IRQ_LINE, CLEAR_LINE); }
            if (!t->firq_n) { t->firq_n = 1; r.set_input_line(M6809_FIRQ_LINE, CLEAR_LINE); }
            if (!t->nmi_n)  { t->nmi_n = 1;  r.set_input_line(INPUT_LINE_NMI, CLEAR_LINE); }
            ref_irq = ref_firq = ref_nmi = -1;
            sp = Special{}; sp.kind = op0 == 0x13 ? 1 : 2; sp.w = 1 + rng() % 8; sp.cc = t->dbg_cc;
            int cands[3], nc = 0;
            if (sp.kind == 1) { cands[nc++] = 0; cands[nc++] = 1; }
            else {
                uint8_t m = mem[(uint16_t)(fpc + 1)];
                int which = rng() % 3; m &= ~(which == 0 ? 0x10 : which == 1 ? 0x40 : 0x50);
                mem[(uint16_t)(fpc + 1)] = m; r.mem[(uint16_t)(fpc + 1)] = m;
                uint8_t cca = t->dbg_cc & m;
                if (!(cca & 0x10)) cands[nc++] = 0;
                if (!(cca & 0x40)) cands[nc++] = 1;
            }
            if (r.m_lds_encountered) cands[nc++] = 2;
            sp.line = cands[rng() % nc];
            nx_irq = t->irq_n; nx_firq = t->firq_n; nx_nmi = t->nmi_n;
        } else if (irq_mode && iexp.size() >= 3) {
            // IRQ / FIRQ levels held for random stretches; NMI pulses (only once the reference has S loaded)
            static int hold_i = 0, hold_f = 0;
            nx_irq = t->irq_n; nx_firq = t->firq_n; nx_nmi = t->nmi_n;
            if (hold_i-- <= 0) { nx_irq = (rng() % 4 == 0) ? 0 : 1; hold_i = rng() % 40; }
            if (hold_f-- <= 0) { nx_firq = (rng() % 6 == 0) ? 0 : 1; hold_f = rng() % 40; }
            if (!t->nmi_n) nx_nmi = 1;
            else if (r.m_lds_encountered && rng() % 300 == 0) nx_nmi = 0;
            sched_at = ncyc + (long)iexp.size() - 3;
            if (sched_at <= ncyc) { apply_lines(); sched_at = -1; }
        }
        if (halt_mode && !sp.kind && iexp.size() >= 3 && !halt_on && halt_sched < 0 && rng() % 100 == 0) {
            halt_h = 1 + rng() % 12; halts++;
            halt_sched = ncyc + (long)iexp.size() - 3;
            if (halt_sched <= ncyc) { t->halt_n = 0; halt_on = true; halt_cnt = 0; halt_sched = -1; }
        }
        cyc.clear(); cyc.push_back(fetch_now);
        {   char hb[200];
            snprintf(hb, sizeof hb, "  fetch %ld PC %04X: %02X %02X %02X %02X  A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X DP=%02X CC=%02X",
                     fetches, fpc, mem[fpc], mem[(uint16_t)(fpc + 1)], mem[(uint16_t)(fpc + 2)], mem[(uint16_t)(fpc + 3)],
                     t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_y, t->dbg_u, t->dbg_s, t->dbg_dp, t->dbg_cc);
            hist.push_back(hb); if (hist.size() > 8) hist.pop_front(); }
    }
    {   int miss = 0, missp = 0; std::string ms;
        for (int pg = 0; pg < 3; pg++) for (int op = 0; op < 256; op++) {
            bool lg = pg == 0 ? (legal0(op) && op != 0x10 && op != 0x11 && !excluded(op)) : pg == 1 ? legal1(op) : legal2(op);
            if (lg && !cov[pg * 256 + op]) { miss++; char b[16]; snprintf(b, sizeof b, " %s%02X", pg == 0 ? "" : pg == 1 ? "10:" : "11:", op); ms += b; }
        }
        for (int pb = 0; pb < 256; pb++) if (legal_pb(pb) && !cov_pb[pb]) missp++;
        printf("coverage: %d documented opcodes never executed%s; %d legal postbytes never used; %ld loops broken\n",
               miss, ms.c_str(), missp, loops_broken); }
    printf("seed %u: %ld fetches, %ld errors; datasheet bus check %ld cycles (%ld bad); pins %ld cycles (%ld bad); MAME bus check %ld accesses (%ld bad); interrupt entries %ld, HALTs %ld\n",
           seed, fetches, errors, bus_checked, bus_err, pin_checked, pin_err, ref_checked, ref_err, ints, halts);
    if (dma_mode || mrdy_mode) printf("  DMA/BREQ: %ld requests, %ld DMA cycles, %ld bad; MRDY: %ld stretched enables, %ld bad\n",
           dma_reqs, dma_cycles, dma_err, mrdy_stretch, mrdy_err);
    printf("  quarter checks: %ld LIC/AVMA/BUSY changes (%ld not at Q rise); %ld line changes applied between E rise and Q fall\n",
           q_checked, q_err, q_applied);
    if (dma_err || mrdy_err || q_err) errors++;
    delete t;
    return errors ? 1 : 0;
}

int main(int argc, char **argv) {
    g_kon = getenv("TBKONAMI") && atoi(getenv("TBKONAMI"));     // needs the RTL built with KONAMI=1 (make KON=1)
    return g_kon ? run<konami1_device>(argc, argv) : run<mc6809e_device>(argc, argv);
}
