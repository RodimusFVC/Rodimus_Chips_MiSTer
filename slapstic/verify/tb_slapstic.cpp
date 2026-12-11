// tb_slapstic.cpp — lockstep bench: rtl/slapstic.sv (24 instances in tb_top.sv) vs slap_ref.h (MAME transcription).
//
// Each instance is one board configuration (MAME set_range + CPU data width + bus width). The bench builds full
// CPU addresses, gives the reference the full address (MAME address-space tap) and the RTL the chip pins
// (cs = MAME's in-range test, a = the address lines A1..A14 / A0..A13). Compared after EVERY clock, every instance:
// bank (BS1:BS0) vs m_current_bank, state vs state_id(), loaded bank vs m_loaded_bank.
//
// usage: Vtb_top [all|directed|random] [--seed S] [--seeds K] [--cycles N]
#include "Vtb_top.h"
#include "verilated.h"
#include "slap_ref.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <random>

static const int N = 24;

struct CfgDef { const char *name; int chip; offs_t start, end, mirror; int dw, bus; };
// MAME driver configs (atetris / atarisy1 / gauntlet / atarig1 / cyberbal .cpp set_range), plus
// 115 / 117 (no MAME driver instantiates them) and System 2 with the board header's window 8000-FFFF
// (MAME's atarisy2 set_range 0100000-0100777 overlaps the chip address lines; see REPORT.md).
static const CfgDef CFGS[N] = {
    {"tetris_101",   101, 0x6000,  0x7fff,  0,        8,  16},
    {"sys1_103",     103, 0x80000, 0x87fff, 0,        16, 24},
    {"sys1_105",     105, 0x80000, 0x87fff, 0,        16, 24},
    {"sys1_107",     107, 0x80000, 0x87fff, 0,        16, 24},
    {"sys1_108",     108, 0x80000, 0x87fff, 0,        16, 24},
    {"sys1_109",     109, 0x80000, 0x87fff, 0,        16, 24},
    {"sys1_110",     110, 0x80000, 0x87fff, 0,        16, 24},
    {"gaunt_104",    104, 0x38000, 0x3ffff, 0x280000, 16, 24},
    {"gaunt_106",    106, 0x38000, 0x3ffff, 0x280000, 16, 24},
    {"gaunt_107",    107, 0x38000, 0x3ffff, 0x280000, 16, 24},
    {"gaunt_118",    118, 0x38000, 0x3ffff, 0x280000, 16, 24},
    {"g1_111",       111, 0x38000, 0x39fff, 0x6000,   16, 24},
    {"g1_112",       112, 0x38000, 0x39fff, 0x6000,   16, 24},
    {"g1_113",       113, 0x38000, 0x39fff, 0x6000,   16, 24},
    {"g1_114",       114, 0x38000, 0x39fff, 0x6000,   16, 24},
    {"hydra_116",    116, 0x78000, 0x79fff, 0x6000,   16, 24},
    {"cyberbal_116", 116, 0x18000, 0x1ffff, 0,        16, 24},
    {"synth_115",    115, 0x38000, 0x3ffff, 0,        16, 24},
    {"synth_117",    117, 0x38000, 0x3ffff, 0,        16, 24},
    {"sys2hdr_105",  105, 0x8000,  0xffff,  0,        16, 16},
    {"sys2hdr_107",  107, 0x8000,  0xffff,  0,        16, 16},
    {"sys2hdr_108",  108, 0x8000,  0xffff,  0,        16, 16},
    {"sys2hdr_109",  109, 0x8000,  0xffff,  0,        16, 16},
    {"sys2hdr_110",  110, 0x8000,  0xffff,  0,        16, 16},
};

static const char *SN[10] = {"IDLE","ACTIVE","ALT_VALID","ALT_SELECT","ALT_COMMIT","BIT_LOAD","BIT_ODD","BIT_EVEN","ADD_LOAD","ADD_SET"};
typedef atari_slapstic_device::mask_value MV;

static std::mt19937_64 rng(1);
static inline uint64_t R() { return rng(); }
static inline bool P(double p) { return (R() % 1000000) < (uint64_t)(p * 1000000); }

struct Inst {
    const CfgDef *d;
    slap_ref *ref;
    const atari_slapstic_device::slapstic_data *t;
    int cls;                    // 0: 101-102, 1: 103-110, 2: 111-118
    offs_t range_mask, range_value, shift, in_mask, bus_mask, lines_mask;
    std::deque<offs_t> q;       // queued accesses (full CPU addresses)
    int idle = 0;               // idle clocks before next access
    int rst_left = 0;
    // coverage
    uint64_t tr[10][10] = {};
    uint64_t commit[4][4] = {}; // [path: 0 direct, 1 alt, 2 bit, 3 add][bank]
    uint64_t bitops = 0, addops = 0, accesses = 0, resets = 0, outside = 0, inside = 0;
    int path = 0;               // path of the sequence that will commit (tracked from ref transitions)
    // history for divergence dumps
    struct H { uint64_t cyc; offs_t f; u8 s0, s1, b0, b1, l0, l1; };
    H hist[16]; unsigned hn = 0;

    bool is_inside(offs_t addr) const { return (addr & range_mask) == range_value; }
    offs_t chip_a(offs_t addr) const { return (addr >> shift) & 0x3fff; }

    // full CPU address with chip address lines = ca (only the chip's input lines are placed), inside or outside
    offs_t mk(offs_t ca, bool in) const {
        for (int tries = 0; tries < 200; tries++) {
            offs_t full = ((ca << shift) & in_mask) | (offs_t(R()) & bus_mask & ~in_mask);
            if (in) full = (full & ~range_mask) | range_value;
            full &= bus_mask;
            if (is_inside(full) == in) return full;
        }
        fprintf(stderr, "%s: cannot build %s address\n", d->name, in ? "inside" : "outside"); exit(2);
    }
    offs_t pick(const MV &mv) const { return ((mv.value & mv.mask) | (offs_t(R()) & ~mv.mask)) & lines_mask; }
    offs_t rnd_addr() const { return mk(offs_t(R()) & lines_mask, P(0.5)); }
    // one step: matches mv (in range or not), corrupted with probability pc
    offs_t step(const MV &mv, int where /*1 in, 0 out, 2 any*/, double pc) const {
        offs_t ca = pick(mv);
        bool in = where == 2 ? P(0.5) : where == 1;
        if (P(pc)) {
            if (P(0.5)) { offs_t m = mv.mask & lines_mask; if (m) { int b; do b = R() % 14; while (!((m >> b) & 1)); ca ^= offs_t(1) << b; } }
            else in = !in;
        }
        return mk(ca, in);
    }
    offs_t exact(offs_t ca, double pc) const {
        bool in = true;
        if (P(pc)) { if (P(0.5)) ca ^= offs_t(1) << (R() % 14); else in = false; }
        return mk(ca & lines_mask, in);
    }
};

static Inst I[N];

// ---------------- sequence generators ----------------
// pn = noise probability between steps, pc = per-step corruption probability
static void push(Inst &x, offs_t a, double pn) {
    while (P(pn)) x.q.push_back(P(0.15) ? x.exact(0, 0) : x.rnd_addr());
    x.q.push_back(a);
}
static void seq_direct(Inst &x, int b, double pn, double pc) {
    push(x, x.exact(0, pc), pn);
    push(x, x.exact(x.t->bank[b], pc), pn);
}
static void seq_alt(Inst &x, int target, double pn, double pc) {
    const auto *t = x.t;
    push(x, x.exact(0, pc), pn);
    push(x, x.step(t->alt1, x.cls == 0 ? 1 : 2, pc), pn);
    push(x, x.step(t->alt2, x.cls == 0 ? 0 : 1, pc), pn);
    // alt3: force the bank-select bits to the target where the mask leaves them free
    offs_t ca = x.pick(t->alt3);
    int sh = t->altshift;
    offs_t bm = offs_t(3) << sh;
    if (target >= 0) ca = (ca & ~(bm & ~offs_t(t->alt3.mask))) | ((offs_t(target) << sh) & ~offs_t(t->alt3.mask));
    bool in = x.cls == 2 ? P(0.5) : true;
    if (P(pc)) in = !in;
    push(x, x.mk(ca & x.lines_mask, in), pn);
    push(x, x.step(t->alt4, 1, pc), pn);
}
static void seq_bit(Inst &x, const std::vector<int> &ops, double pn, double pc) {
    const auto *t = x.t;
    push(x, x.exact(0, pc), pn);
    push(x, x.step(t->bit1, 1, pc), pn);
    push(x, x.step(t->bit2, 1, pc), pn);
    bool odd = true;
    for (int op : ops) {   // 0 clear0, 1 set0, 2 clear1, 3 set1
        const MV *odd_t[4]  = {&t->bit3c0, &t->bit3s0, &t->bit3c1, &t->bit3s1};
        const MV *even_t[4] = {&t->bit3s1, &t->bit3c1, &t->bit3s0, &t->bit3c0};
        bool use_odd = P(pc) ? !odd : odd;
        push(x, x.step(*(use_odd ? odd_t : even_t)[op], 1, pc), pn);
        odd = !odd;
    }
    push(x, x.step(t->bit4, 1, pc), pn);
}
static void seq_add(Inst &x, const std::vector<int> &ops, bool via_alt, double pn, double pc) {
    const auto *t = x.t;
    push(x, x.exact(0, pc), pn);
    if (via_alt) push(x, x.step(t->alt1, 2, pc), pn);
    push(x, x.step(t->add1, 1, pc), pn);
    push(x, x.step(t->add2, 1, pc), pn);
    for (int op : ops) push(x, x.step(op ? t->addplus2 : t->addplus1, 1, pc), pn);
    push(x, x.step(t->add3, 1, pc), pn);
    push(x, x.step(t->alt4, 1, pc), pn);
}
static void random_ops(std::vector<int> &v, int nmax, int kinds) { v.clear(); int n = R() % (nmax + 1); for (int i = 0; i < n; i++) v.push_back(R() % kinds); }

static void gen_random(Inst &x, double pn, double pc) {
    int r = R() % 100;
    std::vector<int> ops;
    if (r < 15) { int n = 1 + R() % 6; for (int i = 0; i < n; i++) x.q.push_back(x.rnd_addr()); }
    else if (r < 35) seq_direct(x, R() % 4, pn, pc);
    else if (r < 65) seq_alt(x, R() % 4, pn, pc);
    else if (x.cls != 2) { random_ops(ops, 5, 4); seq_bit(x, ops, pn, pc); }
    else { random_ops(ops, 5, 2); seq_add(x, ops, P(0.2), pn, pc); }
}

// directed: every path to every bank from every bank, clean; then every strict sequence with one break access
// inserted at every position
static void gen_directed(Inst &x) {
    std::vector<int> ops;
    for (int s = 0; s < 4; s++) {
        for (int b = 0; b < 4; b++) { seq_direct(x, s, 0, 0); seq_direct(x, b, 0, 0); }
        for (int b = 0; b < 4; b++) { seq_direct(x, s, 0, 0); seq_alt(x, b, 0, 0); }
        if (x.cls != 2) {
            for (int n = 0; n <= 3; n++) {
                int tot = 1; for (int i = 0; i < n; i++) tot *= 4;
                for (int k = 0; k < tot; k++) { ops.clear(); int v = k; for (int i = 0; i < n; i++) { ops.push_back(v % 4); v /= 4; }
                    seq_direct(x, s, 0, 0); seq_bit(x, ops, 0, 0); }
            }
        } else {
            for (int n = 0; n <= 4; n++) {
                for (int k = 0; k < (1 << n); k++) { ops.clear(); for (int i = 0; i < n; i++) ops.push_back((k >> i) & 1);
                    seq_direct(x, s, 0, 0); seq_add(x, ops, false, 0, 0); seq_direct(x, s, 0, 0); seq_add(x, ops, true, 0, 0); }
            }
        }
    }
    // break sweep: generate a clean sequence, then re-emit it with one disturbing access at position p
    for (int rep = 0; rep < 40; rep++) {
        for (int kind = 0; kind < 3; kind++) {
            if (kind == 2 && x.cls == 2) continue;
            std::deque<offs_t> save; save.swap(x.q);
            if (kind == 0) seq_alt(x, R() % 4, 0, 0);
            else if (kind == 1 && x.cls == 2) { random_ops(ops, 3, 2); seq_add(x, ops, P(0.3), 0, 0); }
            else if (kind == 1) { random_ops(ops, 3, 4); seq_bit(x, ops, 0, 0); }
            else { random_ops(ops, 3, 4); seq_bit(x, ops, 0, 0); }
            std::vector<offs_t> s(x.q.begin(), x.q.end()); x.q.swap(save);
            for (size_t p = 1; p <= s.size(); p++) {
                for (int dk = 0; dk < 5; dk++) {
                    seq_direct(x, R() % 4, 0, 0);   // known state
                    for (size_t i = 0; i < s.size(); i++) {
                        if (i == p) {
                            offs_t dist;
                            switch (dk) {
                                case 0: dist = x.mk(offs_t(R()) & x.lines_mask, true); break;
                                case 1: dist = x.mk(offs_t(R()) & x.lines_mask, false); break;
                                case 2: dist = x.mk(0, true); break;
                                case 3: dist = x.mk(x.t->bank[R() % 4], true); break;
                                default: dist = x.mk(x.chip_a(s[i]), !x.is_inside(s[i])); break; // same lines, other cs
                            }
                            x.q.push_back(dist);
                        }
                        x.q.push_back(s[i]);
                    }
                }
            }
        }
    }
}

// ---------------- harness ----------------
static Vtb_top *top;
static uint64_t cyc = 0;

static void set_bit(uint32_t *w, int bit, bool v) { if (v) w[bit >> 5] |= 1u << (bit & 31); else w[bit >> 5] &= ~(1u << (bit & 31)); }
static unsigned get_bits(const uint32_t *w, int lsb, int n) { unsigned r = 0; for (int i = 0; i < n; i++) r |= ((w[(lsb + i) >> 5] >> ((lsb + i) & 31)) & 1u) << i; return r; }

static void fail(int i, const char *what, unsigned rtl, unsigned ref) {
    Inst &x = I[i];
    fprintf(stderr, "DIVERGENCE %s (chip %d) cycle %llu: %s rtl=%u ref=%u\n", x.d->name, x.d->chip, (unsigned long long)cyc, what, rtl, ref);
    fprintf(stderr, "  last accesses (oldest first):\n");
    for (unsigned k = x.hn > 16 ? x.hn - 16 : 0; k < x.hn; k++) {
        const Inst::H &h = x.hist[k % 16];
        fprintf(stderr, "    cyc %llu addr %06x cs=%d a=%04x  %s -> %s  bank %u->%u loaded %u->%u\n", (unsigned long long)h.cyc, h.f,
                x.is_inside(h.f) ? 1 : 0, x.chip_a(h.f), SN[h.s0], SN[h.s1], h.b0, h.b1, h.l0, h.l1);
    }
    exit(1);
}

static void init_insts() {
    for (int i = 0; i < N; i++) {
        Inst &x = I[i];
        x.d = &CFGS[i];
        // one device per instance for the whole program (like the RTL): a run starts with a reset, which in MAME
        // (and the RTL) leaves m_loaded_bank alone
        if (!x.ref) x.ref = new slap_ref(x.d->chip, x.d->start, x.d->end, x.d->mirror, x.d->dw);
        x.t = atari_slapstic_device::slapstic_table[x.d->chip - 101];
        x.cls = x.d->chip <= 102 ? 0 : x.d->chip <= 110 ? 1 : 2;
        x.range_mask = ~((x.d->end - x.d->start) | x.d->mirror);
        x.range_value = x.d->start;
        x.shift = x.d->dw == 16 ? 1 : 0;
        int lines = x.d->chip == 101 ? 13 : 14;
        x.lines_mask = make_bitmask(lines);
        x.in_mask = make_bitmask(lines) << x.shift;
        x.bus_mask = make_bitmask(x.d->bus);
        // the chip-pin decomposition (cs && (A & m) == v) equals MAME's full-address test only if the range bits
        // and the chip's address lines do not overlap
        if (x.range_mask & x.in_mask & x.bus_mask) { fprintf(stderr, "%s: range overlaps the address lines\n", x.d->name); exit(2); }
        x.q.clear(); x.hn = 0;
        x.rst_left = 2;
        x.idle = 0;
    }
}

static void check_chipno() {
    const uint32_t *cn = (const uint32_t *)top->chipno;
    for (int i = 0; i < N; i++) {
        unsigned c = get_bits(cn, i * 8, 8) + 100;
        if ((int)c != CFGS[i].chip) { fprintf(stderr, "tb_top instance %d is chip %u, CFGS says %d\n", i, c, CFGS[i].chip); exit(2); }
    }
}

// one clock for all instances. mode: 0 = drain queues only (directed), 1 = random generation
static bool clock_all(int mode, double prst, double pn, double pc) {
    uint32_t rstw = 0, accw = 0, csw = 0;
    uint32_t aw[11] = {0};
    bool any_left = false;
    offs_t full[N]; bool acc[N], rs[N];
    for (int i = 0; i < N; i++) {
        Inst &x = I[i];
        rs[i] = false; acc[i] = false; full[i] = 0;
        if (x.rst_left == 0 && mode == 1 && P(prst)) x.rst_left = 1 + R() % 2;
        if (x.rst_left) { rs[i] = true; x.rst_left--; }
        if (mode == 1 && x.q.empty()) gen_random(x, pn, pc);
        if (!x.q.empty()) any_left = true;
        offs_t garbage = offs_t(R());
        if (x.idle > 0) { x.idle--; full[i] = garbage; }
        else if (!x.q.empty()) {
            // reset and access may coincide (reset wins on both sides); the access is consumed either way
            acc[i] = true; full[i] = x.q.front(); x.q.pop_front();
            x.idle = (R() % 4 == 0) ? R() % 3 : 0;
        } else full[i] = garbage;
        bool in = x.is_inside(full[i] & x.bus_mask);
        offs_t ca = x.chip_a(full[i] & x.bus_mask);
        if (rs[i]) rstw |= 1u << i;
        if (acc[i]) accw |= 1u << i;
        if (in) csw |= 1u << i;
        for (int b = 0; b < 14; b++) set_bit(aw, i * 14 + b, (ca >> b) & 1);
    }
    top->rst = rstw; top->access = accw; top->cs = csw;
    for (int w = 0; w < 11; w++) top->a[w] = aw[w];
    top->clk = 0; top->eval();
    top->clk = 1; top->eval();
    cyc++;
    // reference step + compare
    const uint32_t *stw = (const uint32_t *)top->st;
    uint64_t bankw = top->bank, ldw = top->ld;
    for (int i = 0; i < N; i++) {
        Inst &x = I[i];
        u8 s0 = x.ref->state_id(), l0 = x.ref->m_loaded_bank, b0 = x.ref->m_current_bank;
        if (rs[i]) { x.ref->device_reset(); x.resets++; }
        else if (acc[i]) {
            offs_t f = full[i] & x.bus_mask;
            x.ref->tap(f);
            u8 s1 = x.ref->state_id();
            x.accesses++; if (x.is_inside(f)) x.inside++; else x.outside++;
            x.tr[s0][s1]++;
            if (s0 == slap_ref::S_ACTIVE && s1 == slap_ref::S_IDLE) x.commit[0][x.ref->m_current_bank]++;
            if (s0 == slap_ref::S_ALT_SELECT && s1 == slap_ref::S_ALT_COMMIT) x.path = 1;
            if (s0 == slap_ref::S_ADD_LOAD && s1 == slap_ref::S_ADD_SET) x.path = 3;
            if (s0 == slap_ref::S_ALT_COMMIT && s1 == slap_ref::S_IDLE) x.commit[x.path][x.ref->m_current_bank]++;
            if ((s0 == slap_ref::S_BIT_SET_ODD || s0 == slap_ref::S_BIT_SET_EVEN) && s1 == slap_ref::S_IDLE) x.commit[2][x.ref->m_current_bank]++;
            if ((s0 == slap_ref::S_BIT_SET_ODD || s0 == slap_ref::S_BIT_SET_EVEN) && (s1 == slap_ref::S_BIT_SET_ODD || s1 == slap_ref::S_BIT_SET_EVEN) && s1 != s0) x.bitops++;
            if (s0 == slap_ref::S_ADD_SET && s1 == slap_ref::S_ADD_SET && x.ref->m_loaded_bank != l0) x.addops++;
            x.hist[x.hn++ % 16] = {cyc, f, s0, s1, b0, x.ref->m_current_bank, l0, x.ref->m_loaded_bank};
        }
        unsigned rb = (bankw >> (i * 2)) & 3, rl = (ldw >> (i * 2)) & 3, rst_ = get_bits(stw, i * 4, 4);
        if (rb != x.ref->m_current_bank) fail(i, "bank", rb, x.ref->m_current_bank);
        if (rst_ != x.ref->state_id()) fail(i, "state", rst_, x.ref->state_id());
        if (rl != x.ref->m_loaded_bank) fail(i, "loaded", rl, x.ref->m_loaded_bank);
    }
    return any_left;
}

static uint64_t T_tr[N][10][10], T_commit[N][4][4], T_bitops[N], T_addops[N], T_acc[N], T_rst[N], T_in[N], T_out[N];
static void accumulate() {
    for (int i = 0; i < N; i++) {
        for (int a = 0; a < 10; a++) for (int b = 0; b < 10; b++) T_tr[i][a][b] += I[i].tr[a][b];
        for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) T_commit[i][a][b] += I[i].commit[a][b];
        T_bitops[i] += I[i].bitops; T_addops[i] += I[i].addops; T_acc[i] += I[i].accesses; T_rst[i] += I[i].resets;
        T_in[i] += I[i].inside; T_out[i] += I[i].outside;
        memset(I[i].tr, 0, sizeof I[i].tr); memset(I[i].commit, 0, sizeof I[i].commit);
        I[i].bitops = I[i].addops = I[i].accesses = I[i].resets = I[i].inside = I[i].outside = 0;
    }
}

static void new_run(uint64_t seed) {
    rng.seed(seed);
    init_insts();
}

static void run_directed() {
    new_run(12345);
    for (int i = 0; i < N; i++) gen_directed(I[i]);
    uint64_t c0 = cyc;
    while (clock_all(0, 0, 0, 0)) {}
    for (int k = 0; k < 4; k++) clock_all(0, 0, 0, 0);
    printf("directed: %llu clocks, 0 divergences\n", (unsigned long long)(cyc - c0));
    accumulate();
}

static void run_random(uint64_t seed, uint64_t cycles) {
    new_run(seed);
    uint64_t c0 = cyc;
    double pn = 0.1, pc = 0.05, prst = 2e-5;
    for (uint64_t k = 0; k < cycles; k++) {
        if ((k & 0xfff) == 0) { // re-roll the stream character
            const double PN[] = {0, 0.02, 0.1, 0.3, 0.6}, PC[] = {0, 0.01, 0.05, 0.2, 0.5};
            pn = PN[R() % 5]; pc = PC[R() % 5];
        }
        clock_all(1, prst, pn, pc);
    }
    printf("random seed %llu: %llu clocks, 0 divergences\n", (unsigned long long)seed, (unsigned long long)(cyc - c0));
    accumulate();
}

// coverage: every transition MAME can make for the chip's class, every bank committed through every path
static int report_coverage() {
    static const int common[][2] = {{0,0},{0,1},{1,1},{1,0},{1,2},{2,1},{2,3},{3,1},{3,4},{4,1},{4,0},{4,4}};
    static const int bitw[][2] = {{1,5},{5,1},{5,5},{5,6},{6,7},{7,6},{6,1},{7,1},{6,0},{7,0},{6,6},{7,7}};
    static const int addv[][2] = {{1,8},{2,8},{8,1},{8,9},{9,9},{9,1},{9,4}};
    int holes = 0;
    printf("\ncoverage per instance (accesses / in / out / resets | min transition count over the class's %s | commits per path x bank)\n", "set");
    for (int i = 0; i < N; i++) {
        int cls = I[i].cls;
        uint64_t mn = ~0ull; int mna = -1, mnb = -1;
        auto chk = [&](int a, int b) { uint64_t v = T_tr[i][a][b]; if (v < mn) { mn = v; mna = a; mnb = b; } if (!v) { printf("  HOLE %s: %s -> %s never taken\n", CFGS[i].name, SN[a], SN[b]); holes++; } };
        // MAME table fact: on 117 add3 {3fff,1a42} is a subset of addplus1 {3e62,1a42}, which add_set tests first,
        // so ADD_SET -> ALT_COMMIT (and every add-path commit) is unreachable. Asserted to stay 0, not skipped.
        bool add_shadowed = CFGS[i].chip == 117;
        if (add_shadowed) {
            uint64_t z = T_tr[i][9][4]; for (int b = 0; b < 4; b++) z += T_commit[i][3][b];
            if (z) { printf("  UNEXPECTED %s: 117 add path reached ALT_COMMIT (%llu)\n", CFGS[i].name, (unsigned long long)z); holes++; }
        }
        for (auto &p : common) chk(p[0], p[1]);
        if (cls != 2) for (auto &p : bitw) chk(p[0], p[1]);
        else for (auto &p : addv) if (!(add_shadowed && p[0] == 9 && p[1] == 4)) chk(p[0], p[1]);
        int paths[3] = {0, 1, cls == 2 ? 3 : 2};
        uint64_t cmin = ~0ull;
        for (int p : paths) for (int b = 0; b < 4; b++) {
            if (add_shadowed && p == 3) continue; uint64_t v = T_commit[i][p][b]; if (v < cmin) cmin = v; if (!v) { printf("  HOLE %s: path %d bank %d never committed\n", CFGS[i].name, p, b); holes++; } }
        printf("  %-13s chip %d: %9llu acc %9llu in %9llu out %6llu rst | min tr %7llu (%s->%s) | min commit %7llu | %s ops %llu\n",
               CFGS[i].name, CFGS[i].chip, (unsigned long long)T_acc[i], (unsigned long long)T_in[i], (unsigned long long)T_out[i],
               (unsigned long long)T_rst[i], (unsigned long long)mn, SN[mna], SN[mnb], (unsigned long long)cmin,
               cls == 2 ? "add" : "bit", (unsigned long long)(cls == 2 ? T_addops[i] : T_bitops[i]));
    }
    printf("coverage holes: %d\n", holes);
    return holes;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    std::string what = argc > 1 && argv[1][0] != '-' ? argv[1] : "all";
    uint64_t seed = 1, seeds = 8, cycles = 4000000;
    for (int k = 1; k < argc; k++) {
        if (!strcmp(argv[k], "--seed") && k + 1 < argc) seed = strtoull(argv[++k], 0, 0);
        else if (!strcmp(argv[k], "--seeds") && k + 1 < argc) seeds = strtoull(argv[++k], 0, 0);
        else if (!strcmp(argv[k], "--cycles") && k + 1 < argc) cycles = strtoull(argv[++k], 0, 0);
    }
    top = new Vtb_top;
    top->clk = 0; top->eval();
    check_chipno();
    for (int i = 0; i < N; i++) I[i].ref = nullptr;
    if (what == "all" || what == "directed") run_directed();
    if (what == "all" || what == "random") for (uint64_t s = seed; s < seed + seeds; s++) run_random(s, cycles);
    int holes = report_coverage();
    printf("TOTAL: %llu clocks x %d instances, 0 divergences\n", (unsigned long long)cyc, N);
    delete top;
    return holes ? 3 : 0;
}
