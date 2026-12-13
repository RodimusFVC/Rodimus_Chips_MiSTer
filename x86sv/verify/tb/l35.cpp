// Copyright (C) 2026 Rodimus
// V35 lockstep runner: x86sv35 (Verilator, tb_v35) against MAME's V35 (verify/v35ref/v35_ref.h), same program image.
// Compared at every instruction boundary: AW CW DW BW SP BP IX IY DS1 PS SS DS0, PSW, RB, next IP; and every external
// memory write. Also printed per instruction: the RTL's clocks (fCLK) between opcode pops (MAME's V35 counts are the
// V30's, not a timing reference).
//   l35 [-p prog] [-v] [-t]      prog: basic | banks | btclr | decrypt | traps | all (default all)
// Known, intended differences (V35 hardware / instructions UM over MAME) are listed with each program.
#include "Vtb_v35.h"
#include "verilated.h"
#include <bit>
#if !defined(__cpp_lib_bitops)          // Verilator's -std may be below C++20: the reference header uses std::popcount
namespace std { template <class T> constexpr int popcount(T x) noexcept { return __builtin_popcountll((unsigned long long)x); } }
#endif
#include "v35_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static Vtb_v35 *top;
static uint8_t mem[1 << 20];
static bool verbose = false, timing = false;
static int trace = 0;

static const uint8_t PFX[] = {0x26, 0x2E, 0x36, 0x3E, 0xF0, 0xF2, 0xF3, 0x64, 0x65};
static bool is_pfx(uint8_t b) { for (uint8_t p : PFX) if (p == b) return true; return false; }
static void tick() { top->eval(); top->clk = 1; top->eval(); top->clk = 0; top->eval(); }
static uint32_t get_w(const uint32_t *w, int bit, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) { int b = bit + i; v |= ((w[b / 32] >> (b % 32)) & 1u) << i; }
    return v;
}

// ---------------------------------------------------------------- tiny emitter
struct Asm {
    uint32_t base; std::vector<uint8_t> b;
    explicit Asm(uint32_t a) : base(a) {}
    Asm &o(std::initializer_list<int> v) { for (int x : v) b.push_back((uint8_t)x); return *this; }
    Asm &w(int v) { b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF); return *this; }
    uint32_t pc() const { return base + (uint32_t)b.size(); }
    void put() const { for (size_t i = 0; i < b.size(); i++) mem[(base + i) & 0xFFFFF] = b[i]; }
};

struct Snap { uint16_t r[12]; uint16_t psw, ip; uint8_t rb; uint64_t clk; };
static const char *rn[12] = {"AW", "CW", "DW", "BW", "SP", "BP", "IX", "IY", "DS1", "PS", "SS", "DS0"};

struct Wr { uint32_t a; uint8_t d; };
// pin events, fired while the CPU sits in its n-th HALT (both models enter the handler at the same boundary):
// line 0 NMI (falling edge, INTM default), 1-3 INTP0-2 (rising edge: the programs set INTM ES = 1)
struct Ev { int hlt; int line; };          // line 4: the INT pin (P14, PMC1.4), held until the first INTAK
static int g_intvec = 0xFF;
static long g_nmi_at = -1;                   // RTL only: an NMI pulse (P10 low, 8 clocks) at this clock
static uint16_t g_mark_ip = 0;               // RTL only: the clock at which the opcode at this IP is taken
static long g_mark_clk = -1;
static long g_hold_at = -1, g_hold_len = 0;  // RTL only: HLDRQ (P27) high from this clock for this many clocks
static int g_hldak_clk = 0, g_hold_bus = 0;  // clocks with HLDAK (P26) low / bus activity seen while it is low                  // vector type the INT device gives in the acknowledge cycle
static std::vector<Ev> g_ev;
static std::vector<uint16_t> g_entry;     // handler entry IPs: the RTL's entry boundary (MAME merges it with the first insn)
static const int P1_IDLE = 0xE1;            // P10 (NMI) high, P14 (INT / POLL) low, P15-P17 high
// DMA tests (RTL only): DMARQ pulses on P2 bit `bit` while the CPU sits in its n-th HALT, from clock `at` for `len`
// clocks; the device drives 0xA0 + (DMAAK cycles so far) on an I/O -> memory cycle (the V35 leaves the bus to it)
struct Dq { int hlt; int bit; int at; int len; };
static std::vector<Dq> g_dq;
static std::vector<int> g_dmarun, g_dmaexp;  // clocks of each DMA run (drun high) / expected (UM 6.6.2)
static std::vector<int> g_dlat, g_dlat_exp;  // DMARQ rising edge -> DMA run start (UM 6.6.2: 14 + N; N = 0 in HALT)
static int g_dmaak, g_tcp, g_dmaak_exp = -1, g_tcp_exp = -1;   // DMAAK cycles / TC pulses seen on P2 / expected
// serial tests (RTL only): TxD0 looped back to RxD0; TxD0 edges kept and decoded at the expected bit time (every edge
// of a frame must fall on a whole bit from its start edge); I/O interface mode: TxD0 sampled at SCK0 (P16) rising
// edges, and a device shifting a byte into RxD0 MSB first, changing on CTS0 (internal reception clock) falling edges
static bool g_sloop = false;
static std::vector<std::pair<uint64_t, int>> g_txe;
static int g_sbit = 0;
static std::vector<int> g_sexp, g_iogot, g_ioexp;
static int g_iodev = -1;

struct Known { size_t at; uint16_t psw_mask; const char *why; };   // PSW bits not compared at one boundary

static int run_prog(const char *name, uint32_t entry_ps, uint32_t entry_ip, int max_insn, bool sec,
                    const uint8_t *tab, uint16_t psw_ignore, std::vector<uint32_t> check_ram,
                    std::vector<Known> known = {}, bool rtl_only = false,
                    std::vector<std::pair<uint32_t, uint8_t>> expect = {}) {
    (void)entry_ps; (void)entry_ip;
    // MAME
    static uint8_t mcopy[1 << 20];
    memcpy(mcopy, mem, sizeof mem);
    std::vector<Snap> ms;
    std::vector<Wr> mw;
    bool mhalt = false;
    if (!rtl_only) {
    v35_model *m = new v35_model;
    m->power_up();
    for (uint32_t a = 0; a < (1u << 20); a++) m->poke(a, mcopy[a]);
    if (sec && tab) m->set_decryption_table(tab);
    m->reset();
    int mh = 0, mhs = 0; bool mwas = false, mclr = false; int mline = 0;
    for (int k = 0; k < max_insn * 40000 && (int)ms.size() < max_insn; k++) {
        uint16_t ip0 = m->ip();
        size_t ev0 = m->acc_log.size();
        if (mclr) { m->set_input_line(mline, CLEAR_LINE); mclr = false; }
        if (m->m_halted) {
            if (!mwas) { mh++; mhs = 0; }
            mwas = true;
            bool evh = false;
            for (auto &e : g_ev) if (e.hlt == mh) evh = true;
            if (++mhs == 20 && evh) {
                for (auto &e : g_ev) if (e.hlt == mh) {
                    if (e.line == 4) { m->irq_ack = [](int, offs_t) { return g_intvec; }; m->set_input_line(0, HOLD_LINE); continue; }
                    mline = e.line == 0 ? INPUT_LINE_NMI : NEC_INPUT_LINE_INTP0 + e.line - 1;
                    m->set_input_line(mline, ASSERT_LINE); mclr = true;
                }
            }
            if (!evh && mhs > 20000) break;         // no event and no wake-up (timer): the end
        } else mwas = false;
        m->step();
        for (size_t e = ev0; e < m->acc_log.size(); e++) {
            const acc_ev &x = m->acc_log[e];
            if (x.write && x.space == 0 && !x.internal) {
                if (x.width == 1) mw.push_back({x.addr & 0xFFFFF, (uint8_t)x.data});
                else { mw.push_back({x.addr & 0xFFFFF, (uint8_t)x.data}); mw.push_back({(x.addr + 1) & 0xFFFFF, (uint8_t)(x.data >> 8)}); }
            }
        }
        if (m->ip() == ip0) continue;           // REP element continued / halted: the same instruction
        Snap s;
        s.r[0] = m->aw(); s.r[1] = m->cw(); s.r[2] = m->dw(); s.r[3] = m->bw(); s.r[4] = m->sp(); s.r[5] = m->bp();
        s.r[6] = m->ix(); s.r[7] = m->iy(); s.r[8] = m->ds1(); s.r[9] = m->ps(); s.r[10] = m->ss(); s.r[11] = m->ds0();
        s.psw = m->psw(); s.ip = m->ip(); s.rb = m->rb(); s.clk = 0;
        ms.push_back(s);
    }
    mhalt = m->m_halted;
    delete m;
    }

    // RTL (a fresh model per program: internal RAM is not cleared by reset, as on the chip)
    memcpy(mem, mcopy, sizeof mem);
    delete top; top = new Vtb_v35; top->clk = 0; top->eval();
    top->reset = 1; top->tl_en = 0; top->tl_fast = 0; top->din = 0; top->p1_i = P1_IDLE; top->sec = sec ? 1 : 0;
    top->p2_i = 0x00; top->rxd = 3; top->cts_i = 0;
    g_txe.clear(); g_iogot.clear();
    int txq = 1, sckq = 1, rckq = 1, iosh = 0, ion = 0, devn = 0;
    bool int_hold = false;
    g_dmarun.clear(); g_dlat.clear(); g_dmaak = 0; g_tcp = 0; g_hldak_clk = 0; g_hold_bus = 0;
    int drl = 0; bool ak_q = false, tc_q = false; long dq_at = -1;
    tick(); tick();
    top->reset = 0;
    std::vector<Snap> rs;
    std::vector<Wr> rw;
    uint64_t clk = 0, last = 0;
    int opn = 0, pfxn = 0, rh = 0; long rhc = -1; int rpulse = 0;
    for (int guard = 0; guard < 8000000 && (int)rs.size() < max_insn; guard++) {
        uint32_t a = top->addr & 0xFFFFF;
        top->din = top->iostb_n ? (uint16_t)(mem[a & ~1u] | (mem[(a | 1u) & 0xFFFFF] << 8)) : 0xFFFF;
        bool intak = ((top->p1_oe >> 3) & 1) && !((top->p1_o >> 3) & 1);
        if (intak) { top->din = (uint16_t)(g_intvec * 0x0101); if (int_hold) { int_hold = false; top->p1_i = P1_IDLE; } }
        top->dec_q = tab ? tab[top->dec_a] : top->dec_a;
        top->eval();
        bool pop = false;
        if (top->cpu_ce) {
            clk++;
            bool ak = ((top->p2_oe >> 1) & 1 && !((top->p2_o >> 1) & 1)) || ((top->p2_oe >> 4) & 1 && !((top->p2_o >> 4) & 1));
            bool tcl = ((top->p2_oe >> 2) & 1 && !((top->p2_o >> 2) & 1)) || ((top->p2_oe >> 5) & 1 && !((top->p2_o >> 5) & 1));
            if (top->tstate == 3 && !top->r_w && !top->mstb_n) {
                uint16_t wv = top->d_oe ? top->dout : (uint16_t)((0xA0 + g_dmaak) * 0x0101);   // device data on DMAAK
                if (!(a & 1)) { mem[a] = wv & 0xFF; rw.push_back({a, (uint8_t)(wv & 0xFF)}); }
                if (!top->ube_n) { uint32_t b = (a | 1u) & 0xFFFFF; mem[b] = wv >> 8; rw.push_back({b, (uint8_t)(wv >> 8)}); }
            }
            if (ak_q && !ak) g_dmaak++;                 // a DMAAK cycle ended
            if (tcl && !tc_q) g_tcp++;
            ak_q = ak; tc_q = tcl;
            // serial pins
            if ((top->txd & 1) != txq) { txq = top->txd & 1; g_txe.push_back({clk, txq}); }
            int sck = ((top->p1_oe >> 6) & 1) ? ((top->p1_o >> 6) & 1) : 1;
            if (sck && !sckq) { iosh = (iosh << 1) | (top->txd & 1); if (++ion == 8) { g_iogot.push_back(iosh & 0xFF); ion = 0; iosh = 0; } }
            sckq = sck;
            int rck = top->cts0_oe ? top->cts0_o : 1;
            if (!rck && rckq && g_iodev >= 0 && devn < 8) { top->rxd = (top->rxd & 2) | ((g_iodev >> (7 - devn)) & 1); devn++; }
            rckq = rck;
            if (g_sloop) top->rxd = (top->rxd & 2) | (top->txd & 1);
            if (top->dbg_drun && drl == 0 && dq_at >= 0) { g_dlat.push_back((int)(clk - dq_at)); dq_at = -1; }
            if (top->dbg_drun) drl++;
            else if (drl) { g_dmarun.push_back(drl); drl = 0; }
            if ((int)clk <= trace)
                printf("    t%-4llu ts%d a%05X din%04X rw%d mstb%d pop%d qb%02X ip%04X dw%d dr%d p2 %02X\n", (unsigned long long)clk,
                       top->tstate, a, top->din, top->r_w, top->mstb_n, top->dbg_pop, top->dbg_qb, get_w(top->dbg_regs, 192, 16),
                       top->dbg_dwant, top->dbg_drun, top->p2_o & top->p2_oe);
            uint8_t qb = (sec && tab && top->dec_sec) ? tab[top->dbg_qb] : top->dbg_qb;
            pop = top->dbg_pop && !is_pfx(qb);
            if (pop && qb == 0xF4) { rh++; rhc = 0; }                   // HALT taken: count clocks in it
            else if (pop) rhc = -1;
            if (rhc >= 0) {
                bool evh = false;
                for (auto &e : g_ev) if (e.hlt == rh) evh = true;
                for (auto &e : g_dq) if (e.hlt == rh) evh = true;
                ++rhc;
                if (rhc == 200 && evh)
                    for (auto &e : g_ev) if (e.hlt == rh) {
                        if (e.line == 4) { top->p1_i = P1_IDLE | 0x10; int_hold = true; continue; }
                        top->p1_i = e.line == 0 ? (P1_IDLE & ~1) : (P1_IDLE | (1 << e.line)); rpulse = 8;
                    }
                for (auto &e : g_dq) if (e.hlt == rh) {
                    if (rhc == e.at) { top->p2_i |= 1 << e.bit; dq_at = (long)clk; }   // high before this clock's edge
                    if (rhc == e.at + e.len) top->p2_i &= ~(1 << e.bit);
                }
                if (!evh && rhc > 400000) break;
            }
            if (rpulse && --rpulse == 0) top->p1_i = P1_IDLE;
            if ((long)clk == g_nmi_at) { top->p1_i = P1_IDLE & ~1; rpulse = 8; }
            if ((long)clk == g_hold_at) top->p2_i |= 0x80;
            if (g_hold_at >= 0 && (long)clk == g_hold_at + g_hold_len) top->p2_i &= ~0x80;
            if (((top->p2_oe >> 6) & 1) && !((top->p2_o >> 6) & 1)) {
                g_hldak_clk++;
                if (!top->mreq_n || !top->mstb_n || !top->iostb_n || top->d_oe) g_hold_bus++;
            }
            if (top->dbg_pop && is_pfx(qb)) pfxn++;
        }
        if (pop && ++opn >= 2) {
            tick();                         // the finished instruction's write-back is applied with this edge
            Snap s; uint32_t *d = top->dbg_regs;
            // dbg_regs: moo order ax bx cx dx cs ss ds es sp bp si di ip flags
            s.r[0] = get_w(d, 0, 16); s.r[3] = get_w(d, 16, 16); s.r[1] = get_w(d, 32, 16); s.r[2] = get_w(d, 48, 16);
            s.r[9] = get_w(d, 64, 16); s.r[10] = get_w(d, 80, 16); s.r[11] = get_w(d, 96, 16); s.r[8] = get_w(d, 112, 16);
            s.r[4] = get_w(d, 128, 16); s.r[5] = get_w(d, 144, 16); s.r[6] = get_w(d, 160, 16); s.r[7] = get_w(d, 176, 16);
            s.psw = get_w(d, 208, 16); s.rb = (s.psw >> 12) & 7; s.clk = clk - last; last = clk;
            s.ip = get_w(d, 192, 16) - pfxn;  // the opcode's address minus its prefixes = the instruction start
            pfxn = 0;
            if (g_mark_ip && g_mark_clk < 0 && s.ip == g_mark_ip) g_mark_clk = (long)clk;   // the opcode at g_mark_ip taken
            rs.push_back(s);
            continue;
        }
        if (pop) { last = clk; pfxn = 0; }
        tick();
    }

    if (rtl_only) {                       // directed: expected RAM values (from NEC's manuals)
        int eb = 0;
        if (timing || verbose) for (size_t i = 0; i < rs.size(); i++)
            printf("  %s #%zu PS:IP %04X:%04X clk %llu\n", name, i, rs[i].r[9], rs[i].ip, (unsigned long long)rs[i].clk);
        for (auto &e : expect)
            if (mem[e.first] != e.second) { eb++; printf("  %s ram %05X exp %02X got %02X\n", name, e.first, e.second, mem[e.first]); }
        if (!g_dmaexp.empty() || verbose || timing) {
            printf("  %s DMA runs:", name);
            for (int r : g_dmarun) printf(" %d", r);
            printf("  (expected:");
            for (int r : g_dmaexp) printf(" %d", r);
            printf(")  DMAAK %d TC %d  DMARQ->run", g_dmaak, g_tcp);
            for (int l : g_dlat) printf(" %d", l);
            printf("\n");
        }
        if (!g_dmaexp.empty() && g_dmarun != g_dmaexp) eb++;
        if (g_sbit) {                       // decode TxD0 (8N1) and check every edge against the bit grid
            std::vector<int> got; bool grid = true;
            auto level = [&](uint64_t t) { int l = 1; for (auto &e : g_txe) { if (e.first > t) break; l = e.second; } return l; };
            for (size_t i = 0; i < g_txe.size(); i++) {
                if (g_txe[i].second != 0) continue;
                uint64_t t0 = g_txe[i].first; int v = 0;
                for (int k = 0; k < 8; k++) v |= level(t0 + (uint64_t)g_sbit * (k + 1) + g_sbit / 2) << k;
                got.push_back(v);
                size_t j = i + 1;
                for (; j < g_txe.size() && g_txe[j].first < t0 + (uint64_t)g_sbit * 10; j++)
                    if ((g_txe[j].first - t0) % g_sbit) { grid = false; printf("  %s TxD0 edge at +%llu (bit %d)\n", name,
                        (unsigned long long)(g_txe[j].first - t0), g_sbit); }
                i = j - 1;
            }
            printf("  %s TxD0 bytes:", name); for (int v : got) printf(" %02X", v); printf("  (bit %d clocks)\n", g_sbit);
            if (got != g_sexp || !grid) eb++;
        }
        if (!g_ioexp.empty()) {
            printf("  %s SCK0 bytes:", name); for (int v : g_iogot) printf(" %02X", v); printf("\n");
            if (g_iogot != g_ioexp) eb++;
        }
        if (!g_dlat_exp.empty() && g_dlat != g_dlat_exp) { eb++; printf("  %s DMARQ latency differs\n", name); }
        if (g_dmaak_exp >= 0 && g_dmaak != g_dmaak_exp) { eb++; printf("  %s DMAAK cycles %d, expected %d\n", name, g_dmaak, g_dmaak_exp); }
        if (g_tcp_exp >= 0 && g_tcp != g_tcp_exp) { eb++; printf("  %s TC pulses %d, expected %d\n", name, g_tcp, g_tcp_exp); }
        bool ok = eb == 0 && !rs.empty();
        printf("%-8s %s  (RTL only, %zu boundaries, %zu expected values)\n", name, ok ? "PASS" : "FAIL", rs.size(), expect.size());
        return ok ? 0 : 1;
    }
    // compare
    int bad = 0;
    // drop the RTL's interrupt-entry boundaries (MAME runs the first handler instruction in the entry's step)
    {
        std::vector<Snap> r2; size_t j = 0;
        for (size_t i = 0; i < rs.size(); i++) {
            bool ent = false;
            for (uint16_t e : g_entry) if (rs[i].ip == e) ent = true;
            if (ent && !(j < ms.size() && ms[j].ip == rs[i].ip && ms[j].r[9] == rs[i].r[9])) continue;
            r2.push_back(rs[i]); j++;
        }
        rs.swap(r2);
        // MAME logs the boundary after HALT (IP = HLT + 1); the RTL's next boundary comes after the interrupt entry
        std::vector<Snap> m2; size_t k = 0;
        for (size_t i = 0; i < ms.size(); i++) {
            uint32_t pa = (((uint32_t)ms[i].r[9] << 4) + (uint16_t)(ms[i].ip - 1)) & 0xFFFFF;
            if (mcopy[pa] == 0xF4 && !(k < rs.size() && rs[k].ip == ms[i].ip && rs[k].r[9] == ms[i].r[9])) continue;
            m2.push_back(ms[i]); k++;
        }
        ms.swap(m2);
    }
    size_t n = ms.size() < rs.size() ? ms.size() : rs.size();
    for (size_t i = 0; i < n && bad < 6; i++) {
        const Snap &x = ms[i], &y = rs[i];
        std::string d;
        for (int r = 0; r < 12; r++) if (x.r[r] != y.r[r]) { char b[48]; snprintf(b, sizeof b, " %s %04X/%04X", rn[r], x.r[r], y.r[r]); d += b; }
        uint16_t pm = psw_ignore;
        for (auto &k : known) if (k.at == i) { pm |= k.psw_mask; printf("  %s #%zu known: %s (PSW MAME %04X RTL %04X)\n", name, i, k.why, x.psw, y.psw); }
        if ((x.psw ^ y.psw) & ~pm) { char b[48]; snprintf(b, sizeof b, " PSW %04X/%04X", x.psw, y.psw); d += b; }
        if (x.ip != y.ip) { char b[48]; snprintf(b, sizeof b, " IP %04X/%04X", x.ip, y.ip); d += b; }
        if (verbose || timing || !d.empty())
            printf("  %s #%zu PS:IP %04X:%04X clk %llu%s%s\n", name, i, y.r[9], y.ip, (unsigned long long)y.clk,
                   d.empty() ? "" : "  MAME/RTL", d.c_str());
        if (!d.empty()) bad++;
    }
    if (ms.size() != rs.size()) { printf("  %s: boundaries MAME %zu RTL %zu%s\n", name, ms.size(), rs.size(), mhalt ? " (MAME halted)" : ""); }
    size_t wn = mw.size() < rw.size() ? mw.size() : rw.size();
    int wbad = 0;
    for (size_t i = 0; i < wn; i++)
        if (mw[i].a != rw[i].a || mw[i].d != rw[i].d) {
            if (wbad++ < 4) printf("  %s write #%zu MAME %05X=%02X RTL %05X=%02X\n", name, i, mw[i].a, mw[i].d, rw[i].a, rw[i].d);
        }
    if (mw.size() != rw.size()) printf("  %s: writes MAME %zu RTL %zu\n", name, mw.size(), rw.size());
    for (uint32_t a : check_ram) printf("  %s ram %05X = %02X\n", name, a, mem[a]);
    bool ok = bad == 0 && wbad == 0 && mw.size() == rw.size() && n > 0;
    printf("%-8s %s  (%zu boundaries, %zu writes)\n", name, ok ? "PASS" : "FAIL", n, rw.size());
    return ok ? 0 : 1;
}

// reset: PS:IP = FFFF:0000 -> JMP FAR 0000:0100
static void reset_vec() { Asm v(0xFFFF0); v.o({0xEA}).w(0x0100).w(0x0000); v.put(); }

// common prologue: SS = 0, SP = 8000, DS0 = F000 (SFRs at IDB FF), PRC = 40 (RAMEN, PCK fX/2), DS0 = 0
static void prologue(Asm &a) {
    a.o({0xB8}).w(0).o({0x8E, 0xD0}).o({0xBC}).w(0x8000);              // MOV AW,0 / MOV SS,AW / MOV SP,8000
    a.o({0xB8}).w(0xF000).o({0x8E, 0xD8});                              // MOV AW,F000 / MOV DS0,AW
    a.o({0xC6, 0x06}).w(0xFFEB).o({0x40});                              // MOV byte [FFEB],40 (PRC)
}

static int prog_basic() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);
    a.o({0xB8}).w(0).o({0x8E, 0xD8});                                   // DS0 = 0
    a.o({0xB8}).w(0x1234).o({0xB9}).w(0x0005).o({0xBA}).w(0x00F0).o({0xBB}).w(0x9000);
    a.o({0x01, 0xC8, 0x29, 0xD0, 0x31, 0xC1, 0x21, 0xCB, 0x09, 0xC2});  // ADD SUB XOR AND OR (reg, reg)
    a.o({0x89, 0x07, 0x89, 0x4F, 0x02, 0x89, 0x97, 0x04, 0x00});        // MOV [BW],AW / [BW+2],CW / [BW+4],DW
    a.o({0x03, 0x07, 0x2B, 0x47, 0x02, 0x80, 0x07, 0x11, 0x83, 0x47, 0x02, 0xFF}); // ADD/SUB r,m ; ADD m,imm
    // MULU CW / DIVU CW, then ADD AW,0: MAME's V25 DIV flag quirk (m_has_div_quirk, "unconfirmed for V25/V35") leaves
    // CF = OF = 1; x86sv keeps the V20 silicon flags (REPORT checkpoint 8) - known difference, flags redefined after it
    a.o({0xF7, 0xE1, 0xF7, 0xF1, 0x05, 0x00, 0x00});
    a.o({0xD1, 0xE0, 0xD3, 0xC8, 0xC1, 0xE2, 0x03});                    // SHL / ROR CL / SHL imm
    a.o({0x50, 0x51, 0x5A, 0x59, 0x9C, 0x58});                          // PUSH/POP, PUSH PSW, POP AW
    a.o({0xBE}).w(0x9000).o({0xBF}).w(0x9100).o({0xB9}).w(0x0003).o({0xFC, 0xF3, 0xA5});   // REP MOVSW x3
    a.o({0xB0, 0x77, 0xB9}).w(0x0004).o({0xF3, 0xAA});                  // REP STOSB x4
    a.o({0xE8}).w(0x0003).o({0xEB, 0x04});                              // CALL +3, JMP +4
    a.o({0x40, 0x41, 0xC3});                                            // sub: INC INC RET
    a.o({0x90, 0x90, 0x90, 0x90});
    a.o({0x0F, 0x14, 0xC0, 0x0F, 0x1A, 0xC1, 0x03});                    // SET1 AL,CL / CLR1 CL,3 (0F bit ops)
    a.o({0x0F, 0x28, 0xC2});                                            // ROL4 DL
    a.o({0xF4});                                                        // HALT
    a.put();
    return run_prog("basic", 0, 0x100, 80, false, nullptr, 0, {},
                    {{26, 0x0880, "DIVU flags (V, S): MAME m_has_div_quirk (unconfirmed for V25/V35) vs V20 silicon"}});
}

// register banks: BRKCS into bank 3 (vector PC 0200), MOVSPA, register writes, RETRBI; TSKSW to bank 4; MOVSPB;
// register slots through memory (bank 7 AW at FFEFE); FLAG F0 / F1; IDB relocation
static int prog_banks() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);
    // bank 3: vector PC 0200, PS 0000, DS0 0000 (slots +02 +0C +08 at FFE60)
    a.o({0xC7, 0x06}).w(0xFE62).w(0x0200).o({0xC7, 0x06}).w(0xFE6C).w(0x0000).o({0xC7, 0x06}).w(0xFE68).w(0x0000);
    // bank 4: PSW save F202, PC save 0300, PS 0000, DS0 0000 (FFE80: +04 +06 +0C +08)
    a.o({0xC7, 0x06}).w(0xFE84).w(0xF202).o({0xC7, 0x06}).w(0xFE86).w(0x0300).o({0xC7, 0x06}).w(0xFE8C).w(0x0000);
    a.o({0xC7, 0x06}).w(0xFE88).w(0x0000);
    a.o({0xC7, 0x06}).w(0xFEFE).w(0x4321);                              // bank 7 AW through memory
    a.o({0xC6, 0x06}).w(0xFFEA).o({0x28});                              // FLAG: F1 F0 = 1
    a.o({0x9C});                                                        // PUSH PSW
    a.o({0xBB}).w(0x0003).o({0x0F, 0x2D, 0xC3});                        // MOV BW,3 / BRKCS BW
    a.o({0xA1}).w(0xFEFE);                                              // back: MOV AW,[FEFE] (bank 7 AW slot = AW)
    a.o({0xB8}).w(0).o({0x8E, 0xD8});                                   // DS0 = 0
    a.o({0xA3}).w(0x9000).o({0x89, 0x0E}).w(0x9002).o({0x89, 0x26}).w(0x9004);
    a.o({0xBA}).w(0x0004).o({0x0F, 0x94, 0xFA});                        // MOV DW,4 / TSKSW DW -> bank 4 at 0300
    a.o({0xF4});
    a.put();
    Asm h(0x0200);                                                      // bank 3 handler
    h.o({0x0F, 0x25});                                                  // MOVSPA
    h.o({0xB8}).w(0xAAAA).o({0xB9}).w(0x5555).o({0x50, 0x5A});          // AW CW, PUSH AW / POP DW
    h.o({0x89, 0x16}).w(0x9010);                                        // MOV [9010],DW (DS0 = 0 in bank 3)
    h.o({0x0F, 0x91});                                                  // RETRBI
    h.put();
    Asm t(0x0300);                                                      // bank 4 task
    t.o({0x8C, 0xD0, 0x8E, 0xD0});                                      // MOV AW,SS / MOV SS,AW
    t.o({0xBC}).w(0x6000).o({0xBB}).w(0x0005).o({0x0F, 0x95, 0xFB});    // SP 6000, MOVSPB BW (bank 5)
    t.o({0xB8}).w(0xF000).o({0x8E, 0xD8}).o({0xA1}).w(0xFEB6);          // DS0 F000 / MOV AW,[FEB6] (bank 5 SP)
    t.o({0xC6, 0x06}).w(0xFFFF).o({0x10});                              // IDB = 10: SFRs at 10F00
    t.o({0xB8}).w(0x1000).o({0x8E, 0xD8}).o({0xA0}).w(0x0FEB);          // DS0 1000 / MOV AL,[0FEB] (PRC at 10FEB)
    t.o({0xF4});
    t.put();
    return run_prog("banks", 0, 0x100, 60, false, nullptr, 0, {0x9010, 0x9011});
}


// secure part: opcode bytes (first bytes, prefixes) stored encrypted (T[b] = b ^ 5A), operands plain. BRKN 80 -> native
// handler (plain), BRKS 81 from it -> secure handler; RETI restores MF from the stack each time.
static uint8_t dtab[256];
static int prog_decrypt() {
    for (int i = 0; i < 256; i++) dtab[i] = (uint8_t)(i ^ 0x5A);
    memset(mem, 0x90, sizeof mem);
    auto E = [](int b) { return b ^ 0x5A; };
    { Asm v(0xFFFF0); v.o({E(0xEA)}).w(0x0100).w(0x0000); v.put(); }
    mem[0x200] = 0x00; mem[0x201] = 0x04; mem[0x202] = 0; mem[0x203] = 0;     // vector 80: 0000:0400
    mem[0x204] = 0x00; mem[0x205] = 0x05; mem[0x206] = 0; mem[0x207] = 0;     // vector 81: 0000:0500
    Asm a(0x0100);
    a.o({E(0xB8)}).w(0).o({E(0x8E), 0xD0}).o({E(0xBC)}).w(0x8000);
    a.o({E(0xB8)}).w(0xF000).o({E(0x8E), 0xD8}).o({E(0xC6), 0x06}).w(0xFFEB).o({0x40});
    a.o({E(0xB8)}).w(0).o({E(0x8E), 0xD8});
    a.o({E(0xB9)}).w(0x1111);
    a.o({E(0x63), 0x80});                                                // BRKN 80
    a.o({E(0x2E), E(0x89), 0x0E}).w(0x9000);                             // PS: MOV [9000],CW (prefix encrypted too)
    a.o({E(0x89), 0x16}).w(0x9002);                                      // MOV [9002],DW
    a.o({E(0xF4)});
    a.put();
    Asm n(0x0400);                                                       // native handler
    n.o({0xB9}).w(0x2222).o({0xF1, 0x81}).o({0x83, 0xC1, 0x01, 0xCF});   // MOV CW / BRKS 81 / ADD CW,1 / RETI
    n.put();
    Asm sh(0x0500);                                                      // secure handler
    sh.o({E(0xBA)}).w(0x3333).o({E(0xCF)});
    sh.put();
    return run_prog("decrypt", 0, 0x100, 40, true, dtab, 0, {0x9000, 0x9001, 0x9002, 0x9003});
}

// FPO1 / I/O traps (HW UM 4.11.2-3; not in MAME): the handler stores the stacked PC; it must be the instruction start
// (the prefix's address with a prefix)
static int prog_traps() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    mem[0x1C] = 0x00; mem[0x1D] = 0x06; mem[0x1E] = 0; mem[0x1F] = 0;     // vector 7 (FPO): 0000:0600
    mem[0x4C] = 0x00; mem[0x4D] = 0x07; mem[0x4E] = 0; mem[0x4F] = 0;     // vector 19 (I/O): 0000:0700
    Asm a(0x0100); prologue(a);
    a.o({0xB8}).w(0).o({0x8E, 0xD8}).o({0xBB}).w(0x9000);                // DS0 0, BW = 9000 (store pointer)
    uint32_t fpo = a.pc(); a.o({0xD8, 0xC0});                            // FPO1 (register form)
    a.o({0x9C, 0x58, 0x25}).w(0xFFFD).o({0x50, 0x9D});                   // IBRK = 0 (PUSH PSW / POP AW / AND / PUSH / POP PSW)
    uint32_t io1 = a.pc(); a.o({0xE4, 0x10});                            // IN AL,10 -> trap
    uint32_t io2 = a.pc(); a.o({0xF3, 0x6C});                            // REP INM -> trap at the prefix
    a.o({0xF4});
    a.put();
    Asm h7(0x0600); h7.o({0x58, 0x89, 0x07, 0x43, 0x43, 0x05}).w(2).o({0x50, 0xCF}); h7.put();          // POP AW / MOV [BW],AW / BW+=2 / AW+=2 / PUSH / RETI
    Asm h19(0x0700); h19.o({0x58, 0x89, 0x07, 0x43, 0x43, 0x05}).w(2).o({0x50, 0xCF}); h19.put();
    // after IN's trap the handler returns to io1 + 2 = io2; REP INM: + 2 = the HLT
    return run_prog("traps", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                    {{0x9000, (uint8_t)fpo}, {0x9001, (uint8_t)(fpo >> 8)}, {0x9002, (uint8_t)io1}, {0x9003, (uint8_t)(io1 >> 8)},
                     {0x9004, (uint8_t)io2}, {0x9005, (uint8_t)(io2 >> 8)}});
}

// BTCLR (not in MAME): EXIC0 (F4C) = C7 -> BTCLR EXIC0,7 branches and clears bit 7; again: no branch
static int prog_btclr() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);                                          // DS0 = F000 (SFRs)
    a.o({0xC6, 0x06}).w(0xFF4C).o({0xC7});                               // EXIC0 = C7 (IF, IMK set: masked)
    a.o({0x0F, 0x9C, 0x4C, 0x07, 0x05});                                 // BTCLR EXIC0,7,+5
    a.o({0xC6, 0x06}).w(0x9010).o({0xEE});                               // (skipped) 5 bytes; DS0 F000: F9010
    a.o({0x0F, 0x9C, 0x4C, 0x07, 0x05});                                 // bit now 0: falls through
    a.o({0xC6, 0x06}).w(0x9011).o({0x11});                               // executed: F9011 = 11
    a.o({0xA0}).w(0xFF4C).o({0xA2}).w(0x9012);                           // MOV AL,[FF4C] / MOV [9012],AL -> 47
    a.o({0xF4});
    a.put();
    return run_prog("btclr", 0, 0x100, 30, false, nullptr, 0, {}, {}, true,
                    {{0xF9010, 0x90}, {0xF9011, 0x11}, {0xF9012, 0x47}});
}

// timing: WTC = 0, refresh off, then instruction samples (RTL clocks printed; Table 2-8 V35 counts for reference)
static int prog_timing() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);
    a.o({0xC7, 0x06}).w(0xFFE8).w(0x0000);                               // WTC = 0
    a.o({0xC6, 0x06}).w(0xFFE1).o({0x00});                               // RFM: refresh off
    a.o({0xB8}).w(0).o({0x8E, 0xD8});
    for (int i = 0; i < 4; i++) a.o({0xF7, 0xE1});                       // MULU CW x4 (32 each)
    for (int i = 0; i < 4; i++) a.o({0x01, 0xC8});                       // ADD AW,CW x4 (2 each, fetch-bound)
    for (int i = 0; i < 4; i++) a.o({0xD3, 0xE0});                       // SHL AW,CL (11 + 2n)
    for (int i = 0; i < 4; i++) a.o({0x8B, 0x07});                       // MOV AW,[BW] (EA + 7 = 10)
    for (int i = 0; i < 4; i++) a.o({0x89, 0x07});                       // MOV [BW],AW (RAMEN 1: EA + 5 = 8)
    a.o({0xF4});
    a.put();
    return run_prog("timing", 0, 0x100, 40, false, nullptr, 0, {}, {}, true, {});
}


// interrupts: INTP0 vectored (priority 3), timer 0 interval, NMI; each wakes the CPU from HALT; FINT + RETI
static int prog_irq() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    auto vec = [](int n, int off) { mem[n * 4] = off & 0xFF; mem[n * 4 + 1] = off >> 8; mem[n * 4 + 2] = 0; mem[n * 4 + 3] = 0; };
    vec(24, 0x0600); vec(28, 0x0700); vec(2, 0x0800);
    Asm a(0x0100); prologue(a);                                          // DS0 = F000
    a.o({0xB8}).w(0xF000).o({0x8E, 0xC0});                               // DS1 = F000 (SFRs, for the timer handler)
    a.o({0xC6, 0x06}).w(0xFF40).o({0x04});                               // INTM: INTP0 rising edge
    a.o({0xC6, 0x06}).w(0xFF4C).o({0x03});                               // EXIC0: vectored, unmasked, priority 3
    a.o({0xB8}).w(0).o({0x8E, 0xD8}).o({0xFB});                          // DS0 = 0, EI
    a.o({0xF4});                                                         // HALT 1 -> INTP0
    a.o({0xB8}).w(0xF000).o({0x8E, 0xD8});
    a.o({0xC7, 0x06}).w(0xFF82).w(0x0100);                               // MD0 = 100h: one tick per HALT
    a.o({0xC6, 0x06}).w(0xFF9C).o({0x02});                               // TMIC0: vectored, unmasked, priority 2
    a.o({0xC6, 0x06}).w(0xFF90).o({0x80});                               // TMC0: TS0, interval, fCLK / 6
    a.o({0xB8}).w(0).o({0x8E, 0xD8});
    a.o({0xF4});                                                         // HALT 2 -> timer 0
    a.o({0xF4});                                                         // HALT 3 -> timer 0 again (the handler stops it)
    a.o({0xF4});                                                         // HALT 4 -> NMI
    a.o({0xF4});                                                         // HALT 5: end
    a.put();
    Asm h0(0x0600); h0.o({0xFE, 0x06}).w(0x9000).o({0x0F, 0x92, 0xCF}); h0.put();   // INC byte [9000] / FINT / RETI
    // timer handler: INC [9002]; on the second tick stop timer 0 (DS1: MOV byte [FF90],0) - MAME's period (MD x 6) is
    // not NEC's ((MD + 1) x 6), so a free-running timer would land at different instructions in the two models
    Asm h1(0x0700);
    h1.o({0xFE, 0x06}).w(0x9002).o({0x80, 0x3E}).w(0x9002).o({0x92, 0x75, 0x06}).o({0x26, 0xC6, 0x06}).w(0xFF90).o({0x00});
    h1.o({0x0F, 0x92, 0xCF}); h1.put();
    Asm h2(0x0800); h2.o({0xFE, 0x06}).w(0x9004).o({0xCF}); h2.put();                // NMI: no FINT
    g_ev = {{1, 1}, {4, 0}}; g_entry = {0x0600, 0x0700, 0x0800};
    int r = run_prog("irq", 0, 0x100, 80, false, nullptr, 0, {0x9000, 0x9002, 0x9004});
    g_ev.clear(); g_entry.clear();
    return r;
}

// bank-switching interrupt: INTP1 with ENCS = 1, priority 5 -> bank 5 (vector PC 0A00), FINT + RETRBI
static int prog_irqbank() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);
    a.o({0xC7, 0x06}).w(0xFEA2).w(0x0A00).o({0xC7, 0x06}).w(0xFEAC).w(0x0000).o({0xC7, 0x06}).w(0xFEA8).w(0x0000);
    a.o({0xC6, 0x06}).w(0xFF40).o({0x10});                               // INTM: INTP1 rising edge
    a.o({0xC6, 0x06}).w(0xFF4C).o({0x45});                               // EXIC0: group priority 5 (masked itself)
    a.o({0xC6, 0x06}).w(0xFF4D).o({0x10});                               // EXIC1: ENCS, unmasked
    a.o({0xB8}).w(0).o({0x8E, 0xD8}).o({0xB9}).w(0x7777).o({0xFB});      // DS0 0, CW 7777, EI
    a.o({0xF4});                                                         // HALT 1 -> INTP1
    a.o({0x89, 0x0E}).w(0x9030);                                         // CW back from bank 7
    a.o({0xF4});
    a.put();
    Asm h(0x0A00); h.o({0xB9}).w(0x1234).o({0x89, 0x0E}).w(0x9020).o({0x0F, 0x92, 0x0F, 0x91}); h.put();
    g_ev = {{1, 2}}; g_entry = {0x0A00};
    int r = run_prog("irqbank", 0, 0x100, 40, false, nullptr, 0, {0x9020, 0x9030});
    g_ev.clear(); g_entry.clear();
    return r;
}

// ---- DMA (RTL only: MAME has no V35 DMA). Expected values from NEC's V25 / V35 hardware UM chapter 6; run lengths
// (clocks with the DMA controller holding the machine, WTC = 0) from UM 6.6.2: microprogram + transfers.
static void dma_setup(Asm &a) {
    a.o({0xC7, 0x06}).w(0xFFE8).w(0x0000);                               // WTC = 0
    a.o({0xC6, 0x06}).w(0xFFE1).o({0x00});                               // refresh off
}
static void dma_chan(Asm &a, int ch, int sar, int dar, int sh, int dh, int tc) {
    int b = 0xFE00 + ch * 8;                                             // bank 0 slots 4ch .. 4ch + 3 (IDB FF)
    a.o({0xC7, 0x06}).w(b).w(sar).o({0xC7, 0x06}).w(b + 2).w(dar);
    a.o({0xC7, 0x06}).w(b + 4).w((sh << 8) | dh).o({0xC7, 0x06}).w(b + 6).w(tc);
}
static void dma_store(Asm &a, int ch, int at) {                          // DMAM, DIC, TC, SAR, DAR -> F:at ..
    int b = 0xFE00 + ch * 8;
    a.o({0xA0}).w(0xFFA1 + 2 * ch).o({0xA2}).w(at);
    a.o({0xA0}).w(0xFFAC + ch).o({0xA2}).w(at + 1);
    a.o({0xA1}).w(b + 6).o({0xA3}).w(at + 2);
    a.o({0xA1}).w(b).o({0xA3}).w(at + 4);
    a.o({0xA1}).w(b + 2).o({0xA3}).w(at + 6);
}
static void dma_reset_globals() {
    g_dq.clear(); g_dmaexp.clear(); g_dlat_exp.clear(); g_dmaak_exp = -1; g_tcp_exp = -1;
    g_sloop = false; g_sbit = 0; g_sexp.clear(); g_ioexp.clear(); g_iodev = -1;
}

// burst, memory to memory, byte, channel 0 started by TDMA: 13 + 12 (n - 1) + 14 = 63 clocks for n = 4
static int prog_dmaburst() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    for (int i = 0; i < 4; i++) mem[0x09100 + i] = 0x11 * (i + 1);
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 0, 0x9100, 0x9200, 0x00, 0x00, 4);
    a.o({0xC6, 0x06}).w(0xFF12).o({0x04});                               // PMC2: P22 = TC0
    a.o({0xC6, 0x06}).w(0xFFA0).o({0x11});                               // DMAC0: SAR, DAR increment
    a.o({0xC6, 0x06}).w(0xFFA1).o({0x8C});                               // DMAM0: burst, byte, EDMA, TDMA
    for (int i = 0; i < 12; i++) a.o({0x90});
    dma_store(a, 0, 0x9300);
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_dmaexp = {63}; g_tcp_exp = 1; g_dmaak_exp = 0;
    int r = run_prog("dmaburst", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                     {{0x09200, 0x11}, {0x09201, 0x22}, {0x09202, 0x33}, {0x09203, 0x44}, {0x09204, 0x90},
                      {0xF9300, 0x80}, {0xF9301, 0xC7}, {0xF9302, 0x00}, {0xF9303, 0x00},
                      {0xF9304, 0x04}, {0xF9305, 0x91}, {0xF9306, 0x04}, {0xF9307, 0x92}});
    dma_reset_globals();
    return r;
}

// single-step, memory to memory, word, channel 1 (bank 0 slots 4-7): one transfer per instruction;
// 13 + 10 = 23 per transfer, the last 13 + 13 = 26
static int prog_dmass() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    for (int i = 0; i < 6; i++) mem[0x09110 + i] = i + 1;
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 1, 0x9110, 0x9210, 0x00, 0x00, 3);
    a.o({0xC6, 0x06}).w(0xFF12).o({0x20});                               // PMC2: P25 = TC1
    a.o({0xC6, 0x06}).w(0xFFA2).o({0x11});                               // DMAC1: SAR, DAR increment
    a.o({0xC6, 0x06}).w(0xFFA3).o({0x1C});                               // DMAM1: single-step, word, EDMA, TDMA
    for (int i = 0; i < 12; i++) a.o({0x90});
    dma_store(a, 1, 0x9300);
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_dmaexp = {23, 23, 26}; g_tcp_exp = 1; g_dmaak_exp = 0;
    int r = run_prog("dmass", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                     {{0x09210, 0x01}, {0x09211, 0x02}, {0x09212, 0x03}, {0x09213, 0x04}, {0x09214, 0x05}, {0x09215, 0x06},
                      {0x09216, 0x90}, {0xF9300, 0x10}, {0xF9301, 0xC7}, {0xF9302, 0x00}, {0xF9303, 0x00},
                      {0xF9304, 0x16}, {0xF9305, 0x91}, {0xF9306, 0x16}, {0xF9307, 0x92}});
    dma_reset_globals();
    return r;
}

// burst DMA inside REP MOVSB: the string instruction stops at an element and continues (HW UM 6.2); both copies right
static int prog_dmarep(bool trig = true) {
    memset(mem, 0x90, sizeof mem); reset_vec();
    for (int i = 0; i < 4; i++) mem[0x09100 + i] = 0x11 * (i + 1);
    for (int i = 0; i < 32; i++) mem[0xF9400 + i] = 0x40 + i;
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 0, 0x9100, 0x9200, 0x00, 0x00, 4);
    a.o({0xC6, 0x06}).w(0xFFA0).o({0x11});
    a.o({0xB8}).w(0xF000).o({0x8E, 0xC0});                               // DS1 = F000
    a.o({0xBE}).w(0x9400).o({0xBF}).w(0x9500).o({0xB9}).w(32).o({0xFC}); // IX 9400, IY 9500, CW 32, CLD
    a.o({0xC6, 0x06}).w(0xFFA1).o({(uint8_t)(trig ? 0x8C : 0x88)});      // DMAM0: burst, TDMA (control: no TDMA)
    a.o({0xF3, 0xA4});                                                   // REP MOVSB (the DMA lands inside it)
    dma_store(a, 0, 0x9300);
    a.o({0xF4});
    a.put();
    dma_reset_globals(); if (trig) g_dmaexp = {63};
    std::vector<std::pair<uint32_t, uint8_t>> ex;
    if (trig) ex = {{0x09200, 0x11}, {0x09201, 0x22}, {0x09202, 0x33}, {0x09203, 0x44}, {0xF9300, 0x80}, {0xF9301, 0xC7}};
    for (int i = 0; i < 32; i++) ex.push_back({0xF9500 + i, (uint8_t)(0x40 + i)});
    ex.push_back({0xF9520, 0x90});
    int r = run_prog(trig ? "dmarep" : "dmarep0", 0, 0x100, 60, false, nullptr, 0, {}, {}, true, ex);
    dma_reset_globals();
    return r;
}

// burst started by TDMA, then HALT: the DMA runs in HALT, its completion interrupt (DIC0 unmasked, vector 20) ends it
static int prog_dmairq() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    mem[20 * 4] = 0x00; mem[20 * 4 + 1] = 0x06; mem[20 * 4 + 2] = 0; mem[20 * 4 + 3] = 0;
    for (int i = 0; i < 2; i++) mem[0x09100 + i] = 0x77 + i;
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 0, 0x9100, 0x9200, 0x00, 0x00, 2);
    a.o({0xC6, 0x06}).w(0xFFA0).o({0x11});
    a.o({0xC6, 0x06}).w(0xFFAC).o({0x02});                               // DIC0: unmasked, priority 2
    a.o({0xFB});                                                         // EI
    a.o({0xC6, 0x06}).w(0xFFA1).o({0x8C});                               // DMAM0: burst, TDMA
    a.o({0xF4});                                                         // HALT: DMA, then INTD0
    a.o({0xC6, 0x06}).w(0x9402).o({0x55});                               // after the handler: F9402 = 55
    a.o({0xF4});
    a.put();
    Asm h(0x0600); h.o({0x2E, 0xFE, 0x06}).w(0x9400).o({0x0F, 0x92, 0xCF}); h.put();   // INC byte PS:[9400] / FINT / RETI
    dma_reset_globals(); g_dmaexp = {13 + 12 + 14};
    int r = run_prog("dmairq", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                     {{0x09200, 0x77}, {0x09201, 0x78}, {0x09400, 0x91}, {0xF9402, 0x55}});
    dma_reset_globals();
    return r;
}

// demand release, I/O -> memory, channel 0 on its pins (PMC2 = 07: DMARQ0, DMAAK0, TC0): DMARQ0 high in HALT;
// 13 + (14) (n - 1) + 7 = 76 clocks for n = 5; the device's bytes A0 .. A4; DF (unmasked, IE = 0) ends the HALT
static int prog_dmademand() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 0, 0x0000, 0x9600, 0x00, 0x00, 5);
    a.o({0xC6, 0x06}).w(0xFF12).o({0x07});                               // PMC2: P20 DMARQ0, P21 DMAAK0, P22 TC0
    a.o({0xC6, 0x06}).w(0xFFA0).o({0x10});                               // DMAC0: DAR increment
    a.o({0xC6, 0x06}).w(0xFFAC).o({0x07});                               // DIC0: unmasked (HALT release with IE = 0)
    a.o({0xC6, 0x06}).w(0xFFA1).o({0x28});                               // DMAM0: demand release I/O -> memory, EDMA
    a.o({0xF4});                                                         // HALT 1: DMARQ0 high
    dma_store(a, 0, 0x9300);
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_dq = {{1, 0, 200, 300}}; g_dmaexp = {76}; g_dmaak_exp = 5; g_tcp_exp = 1; g_dlat_exp = {14};
    int r = run_prog("dmademand", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                     {{0x09600, 0xA0}, {0x09601, 0xA1}, {0x09602, 0xA2}, {0x09603, 0xA3}, {0x09604, 0xA4}, {0x09605, 0x90},
                      {0xF9300, 0x20}, {0xF9301, 0x87}, {0xF9302, 0x00}, {0xF9306, 0x05}, {0xF9307, 0x96}});
    dma_reset_globals();
    return r;
}

// one transfer, I/O -> memory: each DMARQ0 rising edge one transfer; 15 + 3 per transfer, the last 14 + 3 + 4
static int prog_dmaone() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a); dma_setup(a);
    dma_chan(a, 0, 0x0000, 0x9700, 0x00, 0x00, 3);
    a.o({0xC6, 0x06}).w(0xFF12).o({0x07});
    a.o({0xC6, 0x06}).w(0xFFA0).o({0x10});
    a.o({0xC6, 0x06}).w(0xFFAC).o({0x07});
    a.o({0xC6, 0x06}).w(0xFFA1).o({0xA8});                               // DMAM0: one transfer I/O -> memory, EDMA
    a.o({0xF4});                                                         // HALT 1: three DMARQ0 pulses
    dma_store(a, 0, 0x9300);
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_dq = {{1, 0, 200, 20}, {1, 0, 300, 20}, {1, 0, 400, 20}};
    g_dmaexp = {18, 18, 21}; g_dmaak_exp = 3; g_tcp_exp = 1; g_dlat_exp = {14, 14, 14};
    int r = run_prog("dmaone", 0, 0x100, 60, false, nullptr, 0, {}, {}, true,
                     {{0x09700, 0xA0}, {0x09701, 0xA1}, {0x09702, 0xA2}, {0x09703, 0x90},
                      {0xF9300, 0xA0}, {0xF9301, 0x87}, {0xF9302, 0x00}, {0xF9306, 0x03}, {0xF9307, 0x97}});
    dma_reset_globals();
    return r;
}

// ---- macro service (RTL only: MAME has none). Timer 0 (TMIC0 MS/INT, TMMS0) moves MD0's low byte (SFR 82) to memory
// (channel 2 at E10: MSC, SFRP, SCHR, MSP, MSS) while the CPU sits in HALT; MSC = 0 (normal) or a match (character
// search) clears MS/INT and keeps IF: the vectored INTTU0 follows (HW UM 4.5.3). Times UM p.130, RAMEN = 1, t = 0:
// SFR -> memory normal 22, character search 38.
static int prog_ms(bool chr) {
    memset(mem, 0x90, sizeof mem); reset_vec();
    mem[28 * 4] = 0x00; mem[28 * 4 + 1] = 0x07; mem[28 * 4 + 2] = 0; mem[28 * 4 + 3] = 0;
    Asm a(0x0100); prologue(a); dma_setup(a);
    a.o({0xB8}).w(0xF000).o({0x8E, 0xC0});                               // DS1 = F000 (SFRs, for the handler)
    a.o({0xC7, 0x06}).w(0xFE10).w(0x8203);                               // channel 2: MSC 3, SFRP 82 (MD0 low)
    a.o({0xC7, 0x06}).w(0xFE12).w(0x0040);                               // SCHR 40
    a.o({0xC7, 0x06}).w(0xFE14).w(0x9800);                               // MSP 9800
    a.o({0xC7, 0x06}).w(0xFE16).w(0x0000);                               // MSS 0
    a.o({0xC7, 0x06}).w(0xFF82).w(0x0040);                               // MD0 = 40
    a.o({0xC6, 0x06}).w(0xFF94).o({(uint8_t)(chr ? 0x92 : 0x12)});      // TMMS0: normal / char search, SFR -> mem, ch 2
    a.o({0xC6, 0x06}).w(0xFF9C).o({0x22});                               // TMIC0: MS/INT, unmasked, priority 2
    a.o({0xFB});                                                         // EI
    a.o({0xC6, 0x06}).w(0xFF90).o({0x80});                               // TMC0: interval, fCLK / 6
    a.o({0xF4});                                                         // HALT: macro services, then INTTU0
    a.o({0xA0}).w(0xFF9C).o({0xA2}).w(0x9300);                           // TMIC0 -> F9300 (02: MS/INT, IF cleared)
    a.o({0xA1}).w(0xFE10).o({0xA3}).w(0x9302);                           // MSC / SFRP -> F9302
    a.o({0xA1}).w(0xFE14).o({0xA3}).w(0x9304);                           // MSP -> F9304
    a.o({0xF4});
    a.put();
    // handler: stop timer 0 (ES: TMC0 = 0), INC byte PS:[9900], FINT, RETI
    Asm h(0x0700); h.o({0x26, 0xC6, 0x06}).w(0xFF90).o({0x00}).o({0x2E, 0xFE, 0x06}).w(0x9900).o({0x0F, 0x92, 0xCF}); h.put();
    dma_reset_globals();
    std::vector<std::pair<uint32_t, uint8_t>> ex;
    if (!chr) {
        g_dmaexp = {22, 22, 22};
        ex = {{0x09800, 0x40}, {0x09801, 0x40}, {0x09802, 0x40}, {0x09803, 0x90}, {0x09900, 0x91},
              {0xF9300, 0x02}, {0xF9302, 0x00}, {0xF9303, 0x82}, {0xF9304, 0x03}, {0xF9305, 0x98}};
    } else {
        g_dmaexp = {38};
        ex = {{0x09800, 0x40}, {0x09801, 0x90}, {0x09900, 0x91},
              {0xF9300, 0x02}, {0xF9302, 0x02}, {0xF9303, 0x82}, {0xF9304, 0x01}, {0xF9305, 0x98}};
    }
    int r = run_prog(chr ? "mschr" : "msnorm", 0, 0x100, 60, false, nullptr, 0, {}, {}, true, ex);
    dma_reset_globals();
    return r;
}

// ---- serial interface (RTL only; MAME: asynchronous mode only, STF at the frame end, no SRF with an error - NEC's
// UM 11.2.2 / 11.9 differ). Expected values from HW UM chapter 11.
// asynchronous 8N1, channel 0, SCC0 = 0 (fCLK / 2), BRG0 = 4: one bit = 2 G ticks = 16 clocks; TxD0 looped to RxD0
static int prog_sioloop() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a); dma_setup(a);
    a.o({0xC6, 0x06}).w(0xFF69).o({0x00});                               // SCC0: fCLK / 2
    a.o({0xC6, 0x06}).w(0xFF6A).o({0x04});                               // BRG0 = 4
    a.o({0xC6, 0x06}).w(0xFF68).o({0xC9});                               // SCM0: TxRDY, RxE, 8 bits, 1 stop, async
    a.o({0xA0}).w(0xFF6E).o({0xA2}).w(0x9300);                           // STIC0 -> F9300: C7 (enabled, TxB empty)
    a.o({0xC6, 0x06}).w(0xFF6E).o({0x47});                               // clear STF
    a.o({0xC6, 0x06}).w(0xFF62).o({0x5A});                               // TxB0 = 5A
    a.o({0x90, 0x90});
    a.o({0xA0}).w(0xFF6E).o({0xA2}).w(0x9301);                           // STIC0 -> F9301: C7 (TxB -> shift register)
    a.o({0xA0}).w(0xFF6D).o({0xA8, 0x80, 0x74, 0xF9});                  // wait for SRF0
    a.o({0xA0}).w(0xFF60).o({0xA2}).w(0x9302);                           // RxB0 -> F9302: 5A
    a.o({0xA0}).w(0xFF6B).o({0xA2}).w(0x9303);                           // SCE0 -> F9303: 80 (RxD high, no error)
    a.o({0xA0}).w(0xFF6C).o({0xA2}).w(0x9304);                           // SEIC0 -> F9304: 47 (no SEF)
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_sloop = true; g_sbit = 16; g_sexp = {0x5A};
    int r = run_prog("sioloop", 0, 0x100, 400, false, nullptr, 0, {}, {}, true,
                     {{0xF9300, 0xC7}, {0xF9301, 0xC7}, {0xF9302, 0x5A}, {0xF9303, 0x80}, {0xF9304, 0x47}});
    dma_reset_globals();
    return r;
}

// I/O interface mode, channel 0: C3 shifted out MSB first on SCK0 (P16); then 8 internal reception clocks on CTS0
// (RSCK, TSK) take a device's A5 from RxD0
static int prog_sioio() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a); dma_setup(a);
    a.o({0xC6, 0x06}).w(0xFF0A).o({0x40});                               // PMC1: P16 = SCK0
    a.o({0xC6, 0x06}).w(0xFF69).o({0x00});
    a.o({0xC6, 0x06}).w(0xFF6A).o({0x04});
    a.o({0xC6, 0x06}).w(0xFF68).o({0x80});                               // SCM0: TxE, I/O interface mode
    a.o({0xC6, 0x06}).w(0xFF6E).o({0x47});                               // clear STF
    a.o({0xC6, 0x06}).w(0xFF62).o({0xC3});                               // TxB0 = C3
    a.o({0xB9}).w(0x0040).o({0xE2, 0xFE});                               // MOV CW,40 / LOOP $ (8 bits go out)
    a.o({0xC6, 0x06}).w(0xFF68).o({0xCC});                               // SCM0: TxE, RxE, TSK, RSCK (internal clock)
    a.o({0xA0}).w(0xFF6D).o({0xA8, 0x80, 0x74, 0xF9});                  // wait for SRF0
    a.o({0xA0}).w(0xFF60).o({0xA2}).w(0x9302);                           // RxB0 -> F9302: A5
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_ioexp = {0xC3}; g_iodev = 0xA5;
    int r = run_prog("sioio", 0, 0x100, 400, false, nullptr, 0, {}, {}, true, {{0xF9302, 0xA5}});
    dma_reset_globals();
    return r;
}

// overrun: even parity, two bytes back to back (the second written as soon as the first moves to the shift register),
// RxB not read: the second reception sets ERO with SEF and SRF (UM 11.7, 11.9), RxB = the second byte
static int prog_sioerr() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a); dma_setup(a);
    a.o({0xC6, 0x06}).w(0xFF69).o({0x00});
    a.o({0xC6, 0x06}).w(0xFF6A).o({0x04});
    a.o({0xC6, 0x06}).w(0xFF68).o({0xF9});                               // SCM0: TxRDY, RxE, even parity, 8 bits, async
    a.o({0xC6, 0x06}).w(0xFF6E).o({0x47});                               // clear STF (set by the enable)
    a.o({0xC6, 0x06}).w(0xFF62).o({0x11});                               // TxB0 = 11
    a.o({0xA0}).w(0xFF6E).o({0xA8, 0x80, 0x74, 0xF9});                  // wait for STF (11 in the shift register)
    a.o({0xC6, 0x06}).w(0xFF62).o({0x22});                               // TxB0 = 22 (sent right after 11)
    a.o({0xA0}).w(0xFF6C).o({0xA8, 0x80, 0x74, 0xF9});                  // wait for SEF0
    a.o({0xA0}).w(0xFF60).o({0xA2}).w(0x9302);                           // RxB0 -> F9302: 22
    a.o({0xA0}).w(0xFF6B).o({0xA2}).w(0x9303);                           // SCE0 -> F9303: 81 (RxD high, ERO)
    a.o({0xA0}).w(0xFF6D).o({0xA2}).w(0x9304);                           // SRIC0 -> F9304: C7 (SRF set as well)
    a.o({0xF4});
    a.put();
    dma_reset_globals(); g_sloop = true;
    int r = run_prog("sioerr", 0, 0x100, 600, false, nullptr, 0, {}, {}, true,
                     {{0xF9302, 0x22}, {0xF9303, 0x81}, {0xF9304, 0xC7}});
    dma_reset_globals();
    return r;
}

// INT pin (P14, PMC1.4) with INTAK on P13 (PMC1.3): an external controller's vector 30 (HW UM 4.7); IE = 1, from HALT
static int prog_intpin() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    mem[0x30 * 4] = 0x00; mem[0x30 * 4 + 1] = 0x0A; mem[0x30 * 4 + 2] = 0; mem[0x30 * 4 + 3] = 0;
    Asm a(0x0100); prologue(a);
    a.o({0xC6, 0x06}).w(0xFF0A).o({0x18});                               // PMC1: P14 = INT, P13 = INTAK
    a.o({0xB8}).w(0).o({0x8E, 0xD8}).o({0xFB});                          // DS0 0, EI
    a.o({0xF4});                                                         // HALT 1 -> INT
    a.o({0xC6, 0x06}).w(0x9502).o({0x66});                               // after the handler
    a.o({0xF4});
    a.put();
    Asm h(0x0A00); h.o({0xFE, 0x06}).w(0x9500).o({0xCF}); h.put();       // INC byte [9500] / IRET
    g_ev = {{1, 4}}; g_entry = {0x0A00}; g_intvec = 0x30;
    int r = run_prog("intpin", 0, 0x100, 40, false, nullptr, 0, {0x9500, 0x9502});
    g_ev.clear(); g_entry.clear(); g_intvec = 0xFF;
    return r;
}

// STOP (0F 9E, HW UM 12.3): every clock stops until an NMI edge; the time base then counts half the PRC.TB interval
// (TB = 00: 2^10 / 2 = 512 clocks) before the CPU runs and takes the NMI; SBF (STBC) is set by an instruction only
static int prog_stop() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    mem[8] = 0x00; mem[9] = 0x08; mem[10] = 0; mem[11] = 0;
    Asm a(0x0100); prologue(a);
    a.o({0xC6, 0x06}).w(0xFFE0).o({0x01});                               // STBC: SBF = 1
    a.o({0x0F, 0x9E});                                                   // STOP
    a.o({0xC6, 0x06}).w(0x9602).o({0x88});                               // after the NMI handler
    a.o({0xA0}).w(0xFFE0).o({0xA2}).w(0x9604);                           // STBC -> F9604: 01
    a.o({0xF4});
    a.put();
    Asm h(0x0800); h.o({0xC6, 0x06}).w(0x9600).o({0x77}).o({0xCF}); h.put();
    g_nmi_at = 4000; g_mark_ip = 0x0119; g_mark_clk = -1;      // 0119: the instruction after STOP
    int r = run_prog("stop", 0, 0x100, 40, false, nullptr, 0, {}, {}, true, {{0xF9600, 0x77}, {0xF9602, 0x88}, {0xF9604, 0x01}});
    long wk = g_mark_clk - g_nmi_at;
    printf("  stop: NMI at %ld, next opcode taken at %ld (+%ld; stabilization 512)\n", g_nmi_at, g_mark_clk, wk);
    if (g_mark_clk < 0 || wk < 512 || wk > 512 + 200) { printf("stop     FAIL  (wake-up time)\n"); r = 1; }
    g_nmi_at = -1; g_mark_ip = 0;
    return r;
}

// HOLD (P27 HLDRQ in, P26 HLDAK out, PMC2 C0): the bus is released at a cycle boundary and HLDAK goes low; no strobe or
// data drive while it is low; the program completes afterwards
static int prog_hold() {
    memset(mem, 0x90, sizeof mem); reset_vec();
    Asm a(0x0100); prologue(a);
    a.o({0xC6, 0x06}).w(0xFF12).o({0xC0});                               // PMC2: P26 HLDAK, P27 HLDRQ
    a.o({0xB9}).w(0x0080).o({0xE2, 0xFE});                               // MOV CW,80 / LOOP $ (HOLD arrives in here)
    a.o({0xC6, 0x06}).w(0x9700).o({0x5A});                               // F9700 = 5A
    a.o({0xF4});
    a.put();
    g_hold_at = 1200; g_hold_len = 300;
    int r = run_prog("hold", 0, 0x100, 300, false, nullptr, 0, {}, {}, true, {{0xF9700, 0x5A}});
    printf("  hold: HLDAK low %d clocks (HLDRQ %ld), bus activity while held %d\n", g_hldak_clk, g_hold_len, g_hold_bus);
    if (g_hldak_clk < g_hold_len - 10 || g_hldak_clk > g_hold_len + 10 || g_hold_bus) { printf("hold     FAIL  (HOLD)\n"); r = 1; }
    g_hold_at = -1; g_hold_len = 0;
    return r;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    std::string p = "all";
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-p" && i + 1 < argc) p = argv[++i];
        else if (a == "-v") verbose = true;
        else if (a == "-t") timing = true;
        else if (a == "-d" && i + 1 < argc) trace = atoi(argv[++i]);
    }
    top = new Vtb_v35;
    top->clk = 0; top->eval();
    int fails = 0;
    if (p == "all" || p == "basic") fails += prog_basic();
    if (p == "all" || p == "banks") fails += prog_banks();
    if (p == "all" || p == "decrypt") fails += prog_decrypt();
    if (p == "all" || p == "traps") fails += prog_traps();
    if (p == "all" || p == "btclr") fails += prog_btclr();
    if (p == "all" || p == "irq") fails += prog_irq();
    if (p == "all" || p == "irqbank") fails += prog_irqbank();
    if (p == "all" || p == "intpin") fails += prog_intpin();
    if (p == "all" || p == "stop") fails += prog_stop();
    if (p == "all" || p == "hold") fails += prog_hold();
    if (p == "all" || p == "dmaburst") fails += prog_dmaburst();
    if (p == "all" || p == "dmass") fails += prog_dmass();
    if (p == "all" || p == "dmarep") fails += prog_dmarep();
    if (p == "dmarep0") fails += prog_dmarep(false);
    if (p == "all" || p == "msnorm") fails += prog_ms(false);
    if (p == "all" || p == "mschr") fails += prog_ms(true);
    if (p == "all" || p == "sioloop") fails += prog_sioloop();
    if (p == "all" || p == "sioio") fails += prog_sioio();
    if (p == "all" || p == "sioerr") fails += prog_sioerr();
    if (p == "all" || p == "dmairq") fails += prog_dmairq();
    if (p == "all" || p == "dmademand") fails += prog_dmademand();
    if (p == "all" || p == "dmaone") fails += prog_dmaone();
    if (p == "timing") fails += prog_timing();
    delete top;
    return fails ? 1 : 0;
}
