// tb_m6801.cpp -- lockstep: m6800sv (MODEL MC6801, mode 7, the whole chip) vs MAME's m6801_cpu_device
// (verify/m6800_ref.h), plus a cycle-by-cycle check of every RTL bus cycle against the MC6801 table (bus_expect_6801.h,
// generated from verify/datasheet/mc6801_cycles.txt).
//
// Memory: external 64 KB + the 2 KB on-chip ROM ($F800-$FFFF), the same images in both models.  At the start of every
// RTL op-code fetch the instruction about to run is made acceptable (documented op code; no data access, jump target
// or stack in $0000-$003F where the timer / SCI / RAM control / reserved registers live -- MAME runs the timer per
// instruction, the 6801 per E cycle, so those registers are checked by directed tests instead); patches go to the
// reference after it ran the previous instruction.  At every RTL fetch: PC, A B X SP CC, the cycle count and every
// write (address, data, internal ones included) of the previous instruction against the reference.
// usage: tb_m6801 [seed] [instructions] [gap] [irq]
#include "Vtb_top01.h"
#include "verilated.h"
#include "../m6800_ref.h"
#include "bus_expect_6801.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>
#include <string>
#include <vector>

static bool legal01(int op) { return BUS_EXPECT[op].n != 0; }

int main(int argc, char **argv) {
    unsigned seed = argc > 1 ? strtoul(argv[1], 0, 0) : 1;
    long ninst = argc > 2 ? strtol(argv[2], 0, 0) : 100000;
    int gap = argc > 3 ? atoi(argv[3]) : 0;
    int irq_mode = argc > 4 ? atoi(argv[4]) : 0;
    std::mt19937 rng(seed);
    std::vector<uint8_t> mem(65536), rom(2048);
    for (auto &b : mem) b = rng() & 0xFF;
    for (auto &b : rom) b = rng() & 0xFF;
    // vectors (ROM, mode 7): reset -> $4000, interrupts into the external area
    auto vec = [&](int a, int v) { rom[a - 0xF800] = v >> 8; rom[a - 0xF800 + 1] = v & 0xFF; };
    vec(0xFFFE, 0x4000); vec(0xFFFC, 0x5000); vec(0xFFFA, 0x5100); vec(0xFFF8, 0x5200);
    for (int v = 0xFFF0; v < 0xFFF8; v += 2) vec(v, 0x5300 + (v & 0xF) * 0x10);

    m6800_ref<m6801_cpu_device> r;
    r.power_up();
    for (int i = 0; i < 65536; i++) r.mem[i] = mem[i];
    for (int i = 0; i < 2048; i++) r.rom()[i] = rom[i];
    for (int i = 0; i < 128; i++) r.iram()[i] = 0;
    const uint8_t P1 = 0xA5, P2 = 0x1F, P3 = 0x3C, P4 = 0x5A;
    r.port_in[0] = P1; r.port_in[1] = 0xE0 | P2; r.port_in[2] = P3; r.port_in[3] = P4;
    r.reset();
    r.bus_log.clear();

    Vtb_top01 *t = new Vtb_top01;
    t->irq_n = 1; t->nmi_n = 1; t->cen4 = 1; t->reset_n = 0; t->clk = 0; t->is3_n = 1;
    t->p1_in = P1; t->p2_in = P2; t->p3_in = P3; t->p4_in = P4;
    long ncyc = 0, rtl_int = 0, pins_cyc = -1, fixed_at = -1;
    int pins_lag = 0;
    struct Cy { uint16_t a; uint8_t d; bool w; bool wait; };
    std::vector<Cy> bus;                                   // RTL cycles since the current instruction's fetch
    std::deque<std::pair<uint16_t, uint8_t>> rtl_wr;
    std::vector<uint16_t> patches;                         // addresses patched in mem[] / rom[] (reference: after its step)
    bool stop = false; std::string stop_why;

    auto rd_code = [&](uint16_t a) -> uint8_t { return a >= 0xF800 ? rom[a - 0xF800] : mem[a]; };
    auto wr_code = [&](uint16_t a, uint8_t v) {
        if (a >= 0xF800) rom[a - 0xF800] = v; else mem[a] = v;
        patches.push_back(a);
    };
    auto pick = [&]() { int v; do v = rng() & 255; while (!legal01(v) || (!irq_mode && v == 0x3E)); return v; };
    auto bad_ea = [&](int ea) { return (ea & 0xFFFF) < 0x40; };
    bool fix_after_comb = false;                           // the previous instruction was TAP / CLI
    auto fix = [&](uint16_t pc0) {
        if (pc0 < 0x0100 && pc0 >= 0x0080) { stop = true; stop_why = "code fetched from on-chip RAM (RTS / RTI to a stacked address)"; return; }
        if (pc0 < 0x0080) { stop = true; stop_why = "code fetched from the register area"; return; }
        if (pc0 >= 0xFFED) { stop = true; stop_why = "code ran into the vector area"; return; }
        if (pc0 >= 0xFFD0) {                                // keep code out of the vectors: jump back
            int v = 0x1000 + rng() % 0xC000; wr_code(pc0, 0x7E); wr_code(pc0 + 1, v >> 8); wr_code(pc0 + 2, v & 0xFF); return;
        }
        for (int tries = 0; tries < 50; tries++) {
            int op = rd_code(pc0);
            bool ok = legal01(op) && (irq_mode || op != 0x3E);
            int b1 = rd_code(pc0 + 1), b2 = rd_code(pc0 + 2);
            int hi = op >> 4;
            int ea = -1;
            bool dir = (hi == 0x9 || hi == 0xD), ext = (hi == 0x7 || hi == 0xB || hi == 0xF), idx = (hi == 0x6 || hi == 0xA || hi == 0xE);
            if (dir) ea = b1; else if (ext) ea = b1 << 8 | b2; else if (idx) ea = t->dbg_x + b1;
            if (ok && ea >= 0 && (bad_ea(ea) || bad_ea(ea + 1))) ok = false;
            // MAME chains TAP / CLI: TAP; TAP; X would run X before the bench could patch it
            if (ok && fix_after_comb && (op == 0x06 || op == 0x0E)) ok = false;
            // the stack: keep it out of the register area (pushes of 12 bytes)
            bool stk = op == 0x36 || op == 0x37 || op == 0x3C || op == 0x3F || op == 0x3E || op == 0x8D ||
                       op == 0x9D || op == 0xAD || op == 0xBD || op == 0x32 || op == 0x33 || op == 0x38 || op == 0x39 || op == 0x3B;
            if (ok && stk && t->dbg_sp < 0x0060) ok = false;
            bool lds = op == 0x8E || op == 0x9E || op == 0xAE || op == 0xBE || op == 0x35;   // LDS / TXS fix SP
            if (ok && irq_mode && t->dbg_sp < 0x0060 && !lds) ok = false;  // interrupts push anywhere: keep SP clear
            // jump / branch targets into the register area
            if (ok && (op == 0x7E || op == 0xBD) && (b1 << 8 | b2) < 0x0100) ok = false;
            if (ok && (op == 0x6E || op == 0xAD) && ((t->dbg_x + b1) & 0xFFFF) < 0x0100) ok = false;
            if (ok && op == 0x9D) ok = false;                  // JSR direct: always into page 0
            if (ok && (hi == 0x2 || op == 0x8D) && ((pc0 + 2 + (int8_t)b1) & 0xFFFF) < 0x0100) ok = false;
            if (ok) return;
            if (t->dbg_sp < 0x0060 && (rng() & 1)) {         // move the stack: LDS #imm
                int v = 0x0100 + rng() % 0xF000;
                wr_code(pc0, 0x8E); wr_code(pc0 + 1, v >> 8); wr_code(pc0 + 2, v & 0xFF);
            } else wr_code(pc0, pick());
            if (!ok && tries > 40) wr_code(pc0, 0x01);          // NOP
        }
    };

    auto clk1 = [&]() {
        if (t->reset_n && pins_cyc == ncyc && fixed_at != ncyc && t->a == (uint16_t)t->dbg_pc && !t->dbg_waiting) {
            // (the fix happens at the start of every cycle whose address is the PC: harmless for operand reads)
        }
        t->d = mem[t->a];
        t->rom_d = rom[t->rom_a];
        t->eval();
        if (t->cyc_end && t->reset_n) {
            ncyc++;
            bus.push_back({(uint16_t)t->a, (uint8_t)t->dout, !t->rw, (bool)t->dbg_waiting});
            if (!t->rw) { rtl_wr.push_back({(uint16_t)t->a, (uint8_t)t->dout}); if (t->x_cs) mem[t->a] = t->dout; }
            pins_lag = 2;
        }
        t->clk = 1; t->eval();
        if (pins_lag && --pins_lag == 0) pins_cyc = ncyc;
        if (t->dbg_int) rtl_int++;
        t->clk = 0; t->eval();
    };
    for (int i = 0; i < 8; i++) clk1();
    t->reset_n = 1;

    long fetches = 0, errors = 0, bus_checked = 0, bus_err = 0, ints = 0, waits = 0, since = 0, skips = 0;
    long n0 = -1; int64_t r0 = 0;
    struct IS { uint16_t pc, x, sp; uint8_t op, b1, b2; bool valid; } ist{0, 0, 0, 0, 0, 0, false};
    bool prev_combined = false, ref_ahead = false; uint8_t prev_op = 0;
    long rtl_int_seen = 0;
    long sched_at = -1; int nx_irq = 1, nx_nmi = 1, pend_irq = -1, pend_nmi = -1, hold_i = 0;
    int wai_w = -1, wai_line = 0; long wai_assert_cyc = -1; long wai_exit_expect = 0; long nmi_high_at = 0;
    std::deque<std::string> hist;

    // WAI: both lines inactive now (RTL; reference before it runs the WAI), then one waking line in the wait
    auto wai_setup = [&]() {
        wai_w = rng() % 12; wai_line = (t->dbg_cc & 0x10) ? 1 : (rng() & 1);
        sched_at = -1; pend_irq = pend_nmi = -1;
        if (!t->irq_n) { t->irq_n = 1; r.set_input_line(M6800_IRQ_LINE, CLEAR_LINE); }
        if (!t->nmi_n) { t->nmi_n = 1; nmi_high_at = ncyc; r.set_input_line(INPUT_LINE_NMI, CLEAR_LINE); }
        nx_irq = 1; nx_nmi = 1;
    };
    auto eval_sym = [&](const char *s, const IS &st, uint16_t vecv, int sp0, uint16_t nextpc) -> int {
        int ea_dir = st.b1, ea_ext = st.b1 << 8 | st.b2;
        int hi = st.op >> 4;
        bool idx = hi == 0x6 || hi == 0xA || hi == 0xE;
        int ea = idx ? (uint16_t)(st.x + st.b1) : (hi == 0x9 || hi == 0xD || st.op == 0x9D) ? ea_dir : ea_ext;
        int brt = (uint16_t)(st.pc + 2 + (int8_t)st.b1);
        if (!strncmp(s, "OP", 2)) return (uint16_t)(st.pc + (s[2] == '+' ? atoi(s + 3) : 0));
        if (!strncmp(s, "SP", 2)) return (uint16_t)(sp0 + (s[2] == '+' ? atoi(s + 3) : s[2] == '-' ? -atoi(s + 3) : 0));
        if (!strcmp(s, "EA")) return ea;
        if (!strcmp(s, "EA+1")) return (uint16_t)(ea + 1);
        if (!strcmp(s, "X+OFF")) return (uint16_t)(st.x + st.b1);
        if (!strcmp(s, "X+OFF+1")) return (uint16_t)(st.x + st.b1 + 1);
        if (!strcmp(s, "SUBADDR")) return st.op == 0x8D ? brt : ea;
        if (!strcmp(s, "FFFF")) return 0xFFFF;
        if (!strcmp(s, "FFFA")) return 0xFFFA;
        if (!strcmp(s, "FFFB")) return 0xFFFB;
        if (!strcmp(s, "FFFE")) return 0xFFFE;
        if (!strcmp(s, "VEC")) return vecv;
        if (!strcmp(s, "VEC+1")) return vecv | 1;
        if (!strcmp(s, "NEXTPC")) return nextpc;
        if (!strcmp(s, "PREVREG")) return (st.op == 0x31 || st.op == 0x34) ? st.sp : st.x;
        return -1;
    };
    auto check = [&](const bus_seq &q, const IS &st, size_t from, uint16_t vecv, int sp0, uint16_t nextpc, const char *what) {
        for (int i = 0; i < q.n; i++) {
            if (from + i >= bus.size()) { if (bus_err < 5) printf("bus: %s %02X ended after %d cycles (table %d)\n", what, st.op, i, q.n); bus_err++; return; }
            const Cy &c = bus[from + i];
            int ea = eval_sym(q.r[i].addr, st, vecv, sp0, nextpc);
            bool bad = (q.r[i].rw - '0') != !c.w || (ea >= 0 && c.a != ea);
            if (bad && bus_err < 5) printf("bus: %s op %02X at %04X cycle %d: table %s=%04X %c | rtl %04X %c\n", what, st.op,
                                           st.pc, i + 1, q.r[i].addr, ea, q.r[i].rw == '1' ? 'R' : 'W', c.a, c.w ? 'W' : 'R');
            bus_err += bad; bus_checked++;
        }
    };

    while (fetches < ninst && errors < 10 && !stop) {
        int idle = gap ? rng() % (gap + 1) : 0;
        t->cen4 = 0; for (int i = 0; i < idle; i++) clk1();
        t->cen4 = 1;
        // patch the instruction at the start of its fetch cycle (pins of the new cycle valid, address = PC)
        clk1();
        if (pins_cyc == ncyc && fixed_at != ncyc && t->dbg_fetchcyc) {
            fix_after_comb = prev_combined; fix(t->a); fixed_at = ncyc;
        }
        if (sched_at >= 0 && ncyc >= sched_at) {
            if (nx_irq != (int)t->irq_n) { t->irq_n = nx_irq; pend_irq = !nx_irq; }
            if (nx_nmi != (int)t->nmi_n) { t->nmi_n = nx_nmi; pend_nmi = !nx_nmi; if (nx_nmi) nmi_high_at = ncyc; }
            sched_at = -1;
        }
        // WAI: wake it with NMI or IRQ1 at the start of wait cycle w
        if (t->dbg_waiting && wai_w >= 0 && wai_assert_cyc < 0) {
            static long first_wait = 0; static bool in = false;
            if (!in) { in = true; first_wait = ncyc; }
            if (ncyc - first_wait >= wai_w) {
                wai_assert_cyc = ncyc;
                if (wai_line) t->nmi_n = 0; else t->irq_n = 0;
                if (getenv("TBDBG")) printf("    WAI wake: %s low at cycle %ld (fetch %ld)\n", wai_line ? "NMI" : "IRQ1", ncyc, fetches);
                in = false;
            }
        }
        if (++since > 400000) { printf("HANG: no fetch for 400000 clk (PC %04X)\n", t->dbg_pc); errors++; break; }
        if (!t->dbg_ifetch) continue;
        since = 0; fetches++;
        uint16_t fpc = t->dbg_pc - 1;
        Cy fetch_now = bus.back(); bus.pop_back();
        // ---- datasheet check of the previous instruction (+ interrupt entry / WAI exit)
        if (ist.valid) {
            const bus_seq &q = BUS_EXPECT[ist.op];
            size_t nq = q.n;
            if (ist.op == 0x3E) {                              // WAI: 9 rows, wait cycles (SP reads), WAIX
                check(q, ist, 0, 0, ist.sp, 0, "wai");
                size_t k = nq; uint16_t spw = (uint16_t)(ist.sp - 7);
                while (k < bus.size() && bus[k].wait) { if (bus[k].a != spw || bus[k].w) { if (bus_err < 5) printf("bus: WAI wait cycle %04X\n", bus[k].a); bus_err++; } bus_checked++; k++; }
                if (k + 3 <= bus.size()) { uint16_t vv = bus[k + 1].a & 0xFFFE; check(BUS_WAIX, ist, k, vv, spw, 0, "waix"); }
                if (wai_assert_cyc >= 0) {
                    // request in wait cycle A (= wai_assert_cyc + 1): NMI -> A+1 SP (I set), A+2 / A+3 vector, fetch at
                    // A+4 (RM Figure 5-15, 5 cycles to the first op code); IRQ1 one synchronising cycle more
                    long exp = wai_line ? 5 : 6;
                    long got = ncyc - wai_assert_cyc;
                    if (got != exp) { if (bus_err < 5) printf("WAI exit: %ld cycles from the request cycle to the fetch (datasheet %ld)\n", got, exp); bus_err++; }
                }
            } else {
                check(q, ist, 0, 0, ist.sp, 0, "insn");
                if (bus.size() == nq + 12) {
                    uint16_t vv = bus[nq + 10].a & 0xFFFE;
                    IS e = ist; e.pc = bus[nq].a;
                    check(BUS_IRQ, e, nq, vv, bus[nq + 2].a, bus[nq].a, "irq");   // SP = the first push address
                } else if (bus.size() != nq) { if (bus_err < 5) printf("bus: op %02X at %04X: %zu cycles, table %zu\n", ist.op, ist.pc, bus.size(), nq); bus_err++; }
            }
        }
        // ---- reference
        bool ref_ahead_was = ref_ahead;
        if (fetches > 1 && !ref_ahead) {
            // after TAP / CLI MAME also runs THIS instruction inside the same step: give it the patch first
            // (TAP / CLI read no memory, so the early patch cannot change what they do)
            if (prev_combined) {
                for (uint16_t a : patches) { if (a >= 0xF800) r.rom()[a - 0xF800] = rom[a - 0xF800]; else r.mem[a] = mem[a]; }
                patches.clear();
            }
            r.step(); r.m_cc |= 0xC0;
            if (pend_irq >= 0) { r.set_input_line(M6800_IRQ_LINE, pend_irq); pend_irq = -1; }
            if (pend_nmi >= 0) { r.set_input_line(INPUT_LINE_NMI, pend_nmi); pend_nmi = -1; }
        }
        if (fetches > 1 && (!ref_ahead || (prev_op == 0x3E && wai_assert_cyc >= 0))) {
            // (a WAI the reference already ran inside a TAP / CLI step still needs its wake-up here)
            if (prev_op == 0x3E && wai_assert_cyc >= 0) {
                r.set_input_line(wai_line ? INPUT_LINE_NMI : M6800_IRQ_LINE, ASSERT_LINE);
                for (int k = 0; k < 64 && r.pc() != fpc; k++) { r.step(); r.m_cc |= 0xC0; }
                if (getenv("TBDBG")) printf("    WAI release at fetch %ld, ref PC %04X\n", fetches, r.pc());
                if (wai_line) { t->nmi_n = 1; nmi_high_at = ncyc; r.set_input_line(INPUT_LINE_NMI, CLEAR_LINE); }
                else { t->irq_n = 1; r.set_input_line(M6800_IRQ_LINE, CLEAR_LINE); }
                nx_irq = t->irq_n; nx_nmi = t->nmi_n;
                ints++; waits++;
                n0 = ncyc; r0 = r.cycles_total();
            } else {
                int refent = 0;
                for (size_t k = 1; k < r.bus_log.size(); k++)
                    if (!r.bus_log[k].write && r.bus_log[k - 1].write && (r.bus_log[k].addr & 0xFFF0) == 0xFFF0 &&
                        r.bus_log[k].addr != 0xFFFA) refent++;            // (SWI's own vector is not an entry)
                if (rtl_int - rtl_int_seen > refent) { r.step(); r.m_cc |= 0xC0; ints++; }
            }
        }
        if (prev_op == 0x3E && wai_assert_cyc >= 0) ref_ahead = false;
        rtl_int_seen = rtl_int;
        for (uint16_t a : patches) { if (a >= 0xF800) r.rom()[a - 0xF800] = rom[a - 0xF800]; else r.mem[a] = mem[a]; }
        patches.clear();
        bool combined_here = prev_combined && !ref_ahead_was && r.last_cycles > 2 && r.pc() == fpc;
        if (fetches > 1 && (r.pc() != fpc || combined_here)) {
            // MAME ran TAP / CLI + this instruction in one step; its CC keeps bits 7 / 6 as written (the 6801 reads
            // them as 1), so a TPA inside that step gives A bits 7 / 6 = 0: correct the reference
            if (prev_combined && rd_code(fpc) == 0x07) r.m_d.b.h |= 0xC0;
            if (prev_combined) { skips++; ref_ahead = true; prev_combined = rd_code(fpc) == 0x06 || rd_code(fpc) == 0x0E;
                                 prev_op = rd_code(fpc); ist = {fpc, t->dbg_x, t->dbg_sp, rd_code(fpc), rd_code(fpc + 1), rd_code(fpc + 2), true};
                                 wai_assert_cyc = -1; wai_w = -1; if (prev_op == 0x3E) wai_setup();
                                 { Cy l = fetch_now; bus.clear(); bus.push_back(l); } continue; }
            printf("PC diverged: RTL fetch %04X ref PC %04X (fetch %ld)\n", fpc, r.pc(), fetches);
            for (auto &h : hist) printf("%s\n", h.c_str());
            errors++; break;
        }
        ref_ahead = false;
        if (fetches > 1) {
            bool ok = r.a() == t->dbg_a && r.b() == t->dbg_b && r.x() == t->dbg_x && r.sp() == t->dbg_sp && (r.cc() | 0xC0) == t->dbg_cc;
            if (n0 < 0) { n0 = ncyc; r0 = r.cycles_total(); }
            long rc = (long)(r.cycles_total() - r0), tc = ncyc - n0;
            if (rc != tc) { printf("cycle count: ref %ld rtl %ld (PC %04X)\n", rc, tc, fpc); ok = false; n0 = ncyc; r0 = r.cycles_total(); }
            for (auto &ev : r.bus_log) if (ev.write) {
                // a stacked CC: the 6801 stores bits 7 / 6 as 1 (RM: CC bits 6, 7 read 1), MAME as written; keep the
                // reference's memory equal to the RTL's so later pulls agree
                bool cc67 = !rtl_wr.empty() && rtl_wr.front().first == ev.addr && rtl_wr.front().second != ev.data &&
                            ((rtl_wr.front().second ^ ev.data) & 0x3F) == 0 && (rtl_wr.front().second & 0xC0) == 0xC0;
                if (rtl_wr.empty() || rtl_wr.front().first != ev.addr || (rtl_wr.front().second != ev.data && !cc67)) {
                    printf("write mismatch: ref %04X=%02X rtl %04X=%02X\n", ev.addr, ev.data, rtl_wr.empty() ? 0 : rtl_wr.front().first,
                           rtl_wr.empty() ? 0 : rtl_wr.front().second);
                    ok = false; break;
                }
                if (cc67) {
                    bool later = false;
                    for (auto *e2 = &ev + 1; e2 < r.bus_log.data() + r.bus_log.size(); e2++) later |= e2->write && e2->addr == ev.addr;
                    if (!later) { if (ev.addr >= 0x80 && ev.addr < 0x100) r.iram()[ev.addr - 0x80] = rtl_wr.front().second;
                                  else r.mem[ev.addr] = rtl_wr.front().second; }
                }
                rtl_wr.pop_front();
            }
            if (!ok) {
                printf("MISMATCH fetch %ld PC %04X: ref A=%02X B=%02X X=%04X S=%04X CC=%02X | rtl A=%02X B=%02X X=%04X S=%04X CC=%02X\n",
                       fetches, fpc, r.a(), r.b(), r.x(), r.sp(), r.cc() | 0xC0, t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_sp, t->dbg_cc);
                if (!errors) for (auto &h : hist) printf("%s\n", h.c_str());
                errors++;
            }
        }
        r.bus_log.clear(); rtl_wr.clear();
        // ---- the instruction now starting
        uint8_t op = rd_code(fpc);
        ist = {fpc, t->dbg_x, t->dbg_sp, op, rd_code(fpc + 1), rd_code(fpc + 2), true};
        { Cy l = fetch_now; bus.clear(); bus.push_back(l); }
        wai_assert_cyc = -1; wai_w = -1;
        if (op == 0x3E) wai_setup();
        if (irq_mode && op != 0x06 && op != 0x0E && op != 0x3B && op != 0x3E && BUS_EXPECT[op].n >= 3) {
            nx_irq = t->irq_n; nx_nmi = t->nmi_n;
            if (hold_i-- <= 0) { nx_irq = (rng() % 5 == 0) ? 0 : 1; hold_i = rng() % 30; }
            // NMI pulses; a new falling edge only after NMI has been high for at least one whole cycle
            if (!t->nmi_n) nx_nmi = 1; else if (ncyc > nmi_high_at + 1 && rng() % 400 == 0) nx_nmi = 0;
            sched_at = ncyc + BUS_EXPECT[op].n - 3;
            if (sched_at <= ncyc) {
                if (nx_irq != (int)t->irq_n) { t->irq_n = nx_irq; pend_irq = !nx_irq; }
                if (nx_nmi != (int)t->nmi_n) { t->nmi_n = nx_nmi; pend_nmi = !nx_nmi; if (nx_nmi) nmi_high_at = ncyc; }
                sched_at = -1;
            }
        }
        prev_op = op; prev_combined = (op == 0x06 || op == 0x0E);
        char hb[160];
        snprintf(hb, sizeof hb, "  fetch %ld PC %04X: %02X %02X %02X  A=%02X B=%02X X=%04X S=%04X CC=%02X irq_n=%d nmi_n=%d",
                 fetches, fpc, op, ist.b1, ist.b2, t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_sp, t->dbg_cc, t->irq_n, t->nmi_n);
        hist.push_back(hb); if (hist.size() > 8) hist.pop_front();
    }
    if (stop) { printf("stopped: %s (fetch %ld)\n", stop_why.c_str(), fetches); for (auto &h : hist) printf("%s\n", h.c_str()); }
    printf("seed %u: %ld fetches, %ld errors, %ld TAP/CLI combined; datasheet bus check %ld cycles (%ld bad); interrupt entries %ld, WAI exits %ld\n",
           seed, fetches, errors, skips, bus_checked, bus_err, ints, waits);
    delete t;
    return (errors || bus_err) ? 1 : 0;
}
