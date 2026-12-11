// tb_m6800.cpp -- lockstep: m6800sv_core (RTL) vs MAME's m6800_cpu_device (verify/m6800_ref.h).
// Memory is filled with bytes drawn only from the documented opcode set (so every executed byte is legal), the same
// image in both models.  At every RTL op code fetch the registers and the cycle count since the first fetch are
// compared with the reference; every write (address, data) is compared in order.
// usage: tb_m6800 [seed] [instructions] [gap] [irq] [allops] [halt]   gap = max idle clk between cen4 enables (random);
//        irq = 1: random IRQ levels / NMI pulses, changed at fetches
#include "Vtb_top.h"
#include "verilated.h"
#include "../m6800_ref.h"
#include "bus_expect_6800.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <string>

static const int LEGAL[] = {
 0x01,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10,0x11,0x16,0x17,0x19,0x1B,
 0x20,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
 0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x39,0x3B,0x3F,
 0x40,0x43,0x44,0x46,0x47,0x48,0x49,0x4A,0x4C,0x4D,0x4F,0x50,0x53,0x54,0x56,0x57,0x58,0x59,0x5A,0x5C,0x5D,0x5F,
 0x60,0x63,0x64,0x66,0x67,0x68,0x69,0x6A,0x6C,0x6D,0x6E,0x6F,0x70,0x73,0x74,0x76,0x77,0x78,0x79,0x7A,0x7C,0x7D,0x7E,0x7F,
 0x80,0x81,0x82,0x84,0x85,0x86,0x88,0x89,0x8A,0x8B,0x8C,0x8D,0x8E,
 0x90,0x91,0x92,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0x9B,0x9C,0x9E,0x9F,
 0xA0,0xA1,0xA2,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xAB,0xAC,0xAD,0xAE,0xAF,
 0xB0,0xB1,0xB2,0xB4,0xB5,0xB6,0xB7,0xB8,0xB9,0xBA,0xBB,0xBC,0xBD,0xBE,0xBF,
 0xC0,0xC1,0xC2,0xC4,0xC5,0xC6,0xC8,0xC9,0xCA,0xCB,0xCE,
 0xD0,0xD1,0xD2,0xD4,0xD5,0xD6,0xD7,0xD8,0xD9,0xDA,0xDB,0xDE,0xDF,
 0xE0,0xE1,0xE2,0xE4,0xE5,0xE6,0xE7,0xE8,0xE9,0xEA,0xEB,0xEE,0xEF,
 0xF0,0xF1,0xF2,0xF4,0xF5,0xF6,0xF7,0xF8,0xF9,0xFA,0xFB,0xFE,0xFF };

int main(int argc, char **argv) {
    unsigned seed = argc > 1 ? strtoul(argv[1], 0, 0) : 1;
    long ninst = argc > 2 ? strtol(argv[2], 0, 0) : 100000;
    int gap = argc > 3 ? atoi(argv[3]) : 0;
    std::mt19937 rng(seed);
    std::vector<uint8_t> mem(65536);
    const int nleg = sizeof(LEGAL) / sizeof(LEGAL[0]);
    bool allops = argc > 5 ? atoi(argv[5]) : 1;              // 1: every byte value (undocumented ops = MAME's)
    int irq_mode0 = argc > 4 ? atoi(argv[4]) : 0;
    for (auto &b : mem) { b = allops ? rng() & 0xFF : LEGAL[rng() % nleg]; if (b == 0x3E && !irq_mode0) b = 0x01; }
    m6800_ref<m6800_cpu_device> r;
    r.power_up();
    for (int i = 0; i < 65536; i++) r.mem[i] = mem[i];
    r.reset();
    r.bus_log.clear();

    Vtb_top *t = new Vtb_top;
    t->halt_n = 1; t->irq_n = 1; t->nmi_n = 1; t->cen4 = 1; t->reset_n = 0; t->clk = 0;
    long ncyc = 0;                                   // completed bus cycles (cyc_end)
    long rtl_int = 0;                                // RTL interrupt entries (dbg_int pulses)
    long wai_nmi_at = -1;
    long watch = getenv("TBWATCH") ? strtol(getenv("TBWATCH"), 0, 16) : -1;
    long halt_cyc = 0, halt_bad = 0, halt_seen = 0;
    long since_fetch = 0, wai_rel_at = -10;
    bool wai_halted = false;
    long halt_from = 0, halt_len = 0, halts = 0; int halt_mode = argc > 6 ? atoi(argv[6]) : 0;
    struct cyc { uint16_t a; uint8_t rw, vma; };
    std::vector<cyc> bus;
    std::deque<std::pair<uint16_t, uint8_t>> rtl_wr;
    // one clk: inputs, look at the cycle that ends on this edge (cyc_end is combinational), then the edge
    auto clk1 = [&]() {
        t->din = mem[t->a];
        t->eval();
        if (t->cyc_end && t->reset_n) {
            ncyc++;
            if (getenv("TBWAI") && wai_nmi_at >= 0) printf("    cyc %ld a=%04X rw=%d vma=%d ba=%d nmi_n=%d\n", ncyc, t->a, t->rw, t->vma, t->ba, t->nmi_n);
            if (!t->rw && t->vma) { mem[t->a] = t->dout; rtl_wr.push_back({(uint16_t)t->a, (uint8_t)t->dout});
                if (watch >= 0 && t->a == watch) printf("    rtl write %04X=%02X (cycle %ld)\n", t->a, t->dout, ncyc); }
            if (t->ba) { halt_cyc++; if (t->vma || !t->rw) { printf("HALT/WAI idle cycle with VMA=%d R/W=%d\n", t->vma, t->rw); halt_bad++; } }
            else bus.push_back({(uint16_t)t->a, (uint8_t)t->rw, (uint8_t)t->vma});
        }
        t->clk = 1; t->eval();
        if (t->dbg_int) rtl_int++;
        t->clk = 0; t->eval();
    };
    for (int i = 0; i < 8; i++) clk1();
    t->reset_n = 1;

    // ---- datasheet bus check: every cycle of an instruction (and of an interrupt entry) vs its table rows
    struct istate { uint16_t pc, x, sp; uint8_t op, b1, b2; bool valid; } ist = {0, 0, 0, 0, 0, 0, false};
    long bus_checked = 0, bus_err = 0;
    auto eval = [&](const char *sym, const istate &s, uint16_t vec, int entry_sp, bool &skip) -> int {
        skip = false;
        uint16_t ea_dir = s.b1, ea_ext = (s.b1 << 8) | s.b2, off = s.b1;
        uint16_t brt = s.pc + 2 + (int8_t)s.b1;
        uint16_t sp0 = entry_sp >= 0 ? (uint16_t)entry_sp : s.sp;
        bool idx = (s.op & 0xF0) == 0x60 || (s.op & 0xB0) == 0xA0;   // 6x and Ax / Ex
        uint16_t ea = idx ? (uint16_t)(s.x + off) : (s.op & 0xB0) == 0x90 || s.op == 0x9D ? ea_dir : ea_ext;
        if (!strcmp(sym, "?")) { skip = true; return 0; }
        if (!strncmp(sym, "OP", 2)) return (uint16_t)(s.pc + (sym[2] == '+' ? atoi(sym + 3) : 0));
        if (!strncmp(sym, "SP", 2)) return (uint16_t)(sp0 + (sym[2] == '+' ? atoi(sym + 3) : sym[2] == '-' ? -atoi(sym + 3) : 0));
        if (!strcmp(sym, "X")) return s.x;
        if (!strcmp(sym, "X+OFFNC")) return (s.x & 0xFF00) | ((s.x + off) & 0xFF);
        if (!strcmp(sym, "X+OFF")) return (uint16_t)(s.x + off);
        if (!strcmp(sym, "X+OFF+1")) return (uint16_t)(s.x + off + 1);
        if (!strcmp(sym, "EA") || !strcmp(sym, "SUBADDR")) return ea;
        if (!strcmp(sym, "EA+1")) return (uint16_t)(ea + 1);
        if (!strcmp(sym, "FFFF")) return 0xFFFF;
        if (!strcmp(sym, "FFFA")) return 0xFFFA;
        if (!strcmp(sym, "FFFB")) return 0xFFFB;
        if (!strcmp(sym, "VEC")) return vec;
        if (!strcmp(sym, "VEC+1")) return vec | 1;
        if (!strcmp(sym, "BRADDR")) return brt;
        if (!strcmp(sym, "RETADDR")) return (uint16_t)(s.pc + 2);
        if (!strcmp(sym, "SUBR_NC")) return (s.pc & 0xFF00) | (brt & 0xFF);
        if (!strcmp(sym, "PREVREG")) return (s.op == 0x31 || s.op == 0x34) ? s.sp : s.x;
        if (!strcmp(sym, "NEWREG")) return (uint16_t)(s.op == 0x31 ? s.sp + 1 : s.op == 0x34 ? s.sp - 1 : s.op == 0x08 ? s.x + 1 : s.x - 1);
        if (!strcmp(sym, "NEWX")) return (uint16_t)(s.sp + 1);
        if (!strcmp(sym, "NEWSP")) return (uint16_t)(s.x - 1);
        skip = true; return 0;
    };
    auto check_seq = [&](const bus_seq &q, const istate &s, size_t from, uint16_t vec, int entry_sp, const char *what) {
        for (int i = 0; i < q.n; i++) {
            if (from + i >= bus.size()) { printf("bus: %s %02X ended after %d cycles (table %d)\n", what, s.op, i, q.n); bus_err++; return; }
            const cyc &c = bus[from + i];
            bool skip; int ea = eval(q.r[i].addr, s, vec, entry_sp, skip);
            int vma = q.r[i].vma == 'T' ? ((s.op & 0x0F) == 0x0D ? 0 : 1) : q.r[i].vma - '0';
            int rw = q.r[i].rw - '0';
            bool bad = (c.vma != vma) || (c.rw != rw) || (!skip && c.a != ea);
            if (bad && bus_err < 5)
                printf("bus: %s op %02X at %04X cycle %d: table %s=%04X vma %d rw %d | rtl %04X vma %d rw %d\n",
                       what, s.op, s.pc, i + 1, q.r[i].addr, skip ? 0 : ea, vma, rw, c.a, c.vma, c.rw);
            bus_err += bad; bus_checked++;
        }
    };

    long fetches = 0, errors = 0, skips = 0, n0 = -1;
    int64_t r0 = 0;
    bool prev_combined = false;
    uint8_t prev_op = 0;
    uint16_t prev_pc = 0;
    int undoc = 0;
    bool ref_ahead = false;
    long ref_int_seen = 0;
 int wai_wait = -1; bool wai_resync = false; long waits = 0;
    int pend_irq = -1, pend_nmi = -1, irq_hold = 0; long ints = 0;
    int irq_mode = argc > 4 ? atoi(argv[4]) : 0;
    std::deque<std::string> hist;
    while (fetches < ninst && errors < 10) {
        int idle = gap ? rng() % (gap + 1) : 0;
        t->cen4 = 0; for (int i = 0; i < idle; i++) clk1();
        t->cen4 = 1; clk1();
        if (!t->halt_n && t->ba && halt_cyc - halt_from >= halt_len) t->halt_n = 1;
        if (!t->halt_n && prev_op == 0x3E) wai_halted = true;
        if (++since_fetch > 400000) {
            printf("HANG: no op code fetch for 400000 clk (PC %04X, last op %02X, ba=%d nmi_n=%d irq_n=%d CC=%02X)\n",
                   (uint16_t)(t->dbg_pc - 1), prev_op, t->ba, t->nmi_n, t->irq_n, t->dbg_cc);
            errors++; break;
        }
        // WAI exit by the bench's NMI, only when IRQ cannot end the wait itself (IRQ low with I clear wakes it first)
        if (irq_mode && prev_op == 0x3E && t->ba && wai_nmi_at < 0 && (t->irq_n || (t->dbg_cc & 0x10))) {
            if (wai_wait < 0) wai_wait = rng() % 20;
            if (!t->nmi_n) { t->nmi_n = 1; wai_rel_at = ncyc; } // NMI still held from before: release first (edge),
            else if (ncyc > wai_rel_at + 1 && wai_wait-- <= 0) { t->nmi_n = 0; wai_nmi_at = ncyc; }  // >= 1 full cycle
        }
        if (!t->dbg_ifetch) continue;
        since_fetch = 0;
        fetches++;
        uint16_t fpc = t->dbg_pc - 1;
        {   // checkpoint 1 models documented opcodes only: stop at the first undocumented one a program wrote
            bool legal = allops; for (int k = 0; k < nleg; k++) legal |= (LEGAL[k] == mem[fpc]);
            if (!legal || (mem[fpc] == 0x3E && !irq_mode)) { undoc = 1; break; }   // WAI needs interrupts
        }
        if (n0 < 0) { n0 = ncyc; r0 = r.cycles_total(); }
        if (ist.valid && bus.size() >= 2 && ist.op != 0x3E) {
            const bus_seq &q = BUS_EXPECT[ist.op];
            check_seq(q, ist, 0, 0, -1, "insn");
            // anything between the instruction and this fetch = an interrupt entry
            if (bus.size() - 1 > (size_t)q.n && (int)(bus.size() - 1 - q.n) == BUS_IRQ.n) {
                uint16_t entry_sp = t->dbg_sp + 7;
                uint16_t vec = bus[q.n + 10].a & 0xFFFE;
                istate e = ist; e.pc = bus[q.n].a;
                long before = bus_err;
                check_seq(BUS_IRQ, e, q.n, vec, entry_sp, "irq");
                if (bus_err != before && getenv("TBIRQ")) {
                    printf("  irq dbg: fetch %04X dbg_sp %04X vec %04X ist.sp %04X ist.pc %04X cycles:", fpc, t->dbg_sp, vec, ist.sp, ist.pc);
                    for (size_t k = 0; k < bus.size(); k++) printf(" %04X%c%c", bus[k].a, bus[k].rw ? 'r' : 'w', bus[k].vma ? 'v' : '-');
                    printf("\n");
                }
            }
        }
        if (ist.valid && ist.op == 0x3E) bus_checked++;      // WAI: exit timing checked against Figure 11 above
        ist = {fpc, t->dbg_x, t->dbg_sp, mem[fpc], mem[(uint16_t)(fpc + 1)], mem[(uint16_t)(fpc + 2)], true};
        { cyc last = bus.back(); bus.clear(); bus.push_back(last); }
        // one reference step per RTL fetch, except: the first fetch, and the fetch after a TAP / CLI whose MAME step
        // already ran the following instruction too (README: "TAP and CLI run the NEXT instruction inside their handler")
        bool ref_ahead_was = ref_ahead;
        if (fetches > 1 && !ref_ahead) {
            r.step(); r.m_cc |= 0xC0;   // hardware: CC bits 7 / 6 always read 1 (M68PRM: TPA, stacked CC); MAME keeps
                                        // what TAP / RTI wrote there
            // interrupt lines changed during the previous instruction: the reference sees them from this boundary on
            if (pend_irq >= 0) { r.set_input_line(M6800_IRQ_LINE, pend_irq); pend_irq = -1; }
            if (pend_nmi >= 0) { r.set_input_line(INPUT_LINE_NMI, pend_nmi); pend_nmi = -1; }
            // interrupt entries: the RTL reports each (dbg_int); the reference's are its IRQ / NMI vector reads (MAME may
            // enter inside RTI's / CLI's / TAP's own step).  Step once more for an entry the reference has not made yet.
            int refent = 0;
            for (size_t k = 1; k < r.bus_log.size(); k++)          // a vector read right after the CC push
                if (!r.bus_log[k].write && r.bus_log[k - 1].write && (r.bus_log[k].addr == 0xFFF8 || r.bus_log[k].addr == 0xFFFC))
                    refent++;
            if (rtl_int - ref_int_seen > refent) { r.step(); r.m_cc |= 0xC0; ints++; }
        }
        if (prev_op == 0x3E && wai_nmi_at >= 0 && wai_halted) wai_nmi_at = -2;   // HALT delayed the exit: no timing check
        if (prev_op == 0x3E && wai_nmi_at != -1) {
            // WAI (possibly run inside a MAME TAP / CLI step) exited by the bench's NMI.  Datasheet Figure 11: NMI seen
            // in cycle n -> first fetch of the routine in cycle n + 5
            if (wai_nmi_at >= 0 && ncyc - (wai_nmi_at + 1) != 5) { printf("WAI exit: %ld cycles from the NMI cycle to the fetch (datasheet: 5)\n",
                                                       ncyc - (wai_nmi_at + 1)); errors++; }
            r.set_input_line(INPUT_LINE_NMI, 0); r.set_input_line(INPUT_LINE_NMI, 1); pend_nmi = 0;
            r.step(); r.m_cc |= 0xC0; ints++;
            wai_resync = true; ref_ahead = false;
        } else if (prev_op == 0x3E) wai_resync = true;
        ref_int_seen = rtl_int;
        // a TAP / CLI step that also ran the next instruction can land on the same PC (e.g. TAP; BMI *): its cycle
        // count (> 2) shows it covered more than the TAP / CLI
        bool combined_here = prev_combined && !ref_ahead_was && r.last_cycles > 2 && r.pc() == fpc;
        if (r.pc() != fpc || combined_here) {
            // MAME's TAP / CLI step also runs the next instruction (and chains through TAP / CLI): RTL catches up
            if (prev_combined) { skips++; ref_ahead = true; prev_combined = (mem[fpc] == 0x06 || mem[fpc] == 0x0E);
                                 if (mem[fpc] == 0x07 && prev_op == 0x06) r.m_d.b.h |= 0xC0;  // TAP;TPA in one MAME
                                 prev_op = mem[fpc];                                          // step: TPA bits 7/6 = 1
                                 continue; }
            // known datasheet-vs-MAME difference: JSR extended re-reads its low address byte in cycle 9 (datasheet
            // Table 9), after the pushes; when the stack overwrote that operand byte the RTL jumps where the datasheet
            // says, MAME uses the cycle-3 byte.  Stop the run, not an error.
            if (((fpc ^ r.pc()) & 0x3FFF) == 0 && r.sp() >= 0xFFE0) {
                printf("stop: a CC push landed on a vector (stack at $FFxx); hardware stacks CC bits 7/6 = 1, MAME 0\n");
                undoc = 1; break;
            }
            if (prev_op == 0xBD && (r.sp() + 1 == prev_pc + 2 || r.sp() + 2 == prev_pc + 2)) {
                printf("stop: JSR extended re-read its own overwritten operand (datasheet behaviour, MAME differs)\n");
                undoc = 1; break;
            }
            printf("PC diverged: RTL fetch %04X  ref PC %04X  (fetch %ld)\n", fpc, r.pc(), fetches);
            for (auto &h : hist) printf("%s\n", h.c_str());
            printf("  bytes at %04X:", prev_pc); for (int k = 0; k < 6; k++) printf(" %02X", mem[(prev_pc + k) & 0xFFFF]); printf("\n");
            errors++; break;
        }
        ref_ahead = false;
        bool ok = r.a() == t->dbg_a && r.b() == t->dbg_b && r.x() == t->dbg_x && r.sp() == t->dbg_sp &&
                  (r.cc() | 0xC0) == t->dbg_cc;
        n0 += halt_cyc - halt_seen; halt_seen = halt_cyc;      // HALT idle cycles: MAME does not count them
        if (wai_resync) { n0 = ncyc - (long)(r.cycles_total() - r0); wai_resync = false; wai_nmi_at = -1; wai_wait = -1; wai_halted = false; waits++; }
        long rc = (long)(r.cycles_total() - r0), tc = ncyc - n0;
        if (rc != tc) { printf("cycle count: ref %ld rtl %ld\n", rc, tc); ok = false; }
        if (getenv("TBDUMP") && fetches == atol(getenv("TBDUMP"))) {
            printf("ref writes:"); for (auto &ev : r.bus_log) if (ev.write) printf(" %04X=%02X", ev.addr, ev.data);
            printf("\nrtl writes:"); for (auto &w : rtl_wr) printf(" %04X=%02X", w.first, w.second); printf("\n");
        }
        if (watch >= 0) for (auto &ev : r.bus_log) if (ev.write && ev.addr == watch)
            printf("    ref write %04X=%02X (at fetch %ld, PC %04X)\n", ev.addr, ev.data, fetches, fpc);
        for (auto &ev : r.bus_log) if (ev.write) {
            bool cc67 = !rtl_wr.empty() && rtl_wr.front().first == ev.addr && rtl_wr.front().second != ev.data &&
                        ((rtl_wr.front().second ^ ev.data) & 0x3F) == 0 && (rtl_wr.front().second & 0xC0) == 0xC0;
            if (rtl_wr.empty() || rtl_wr.front().first != ev.addr || (rtl_wr.front().second != ev.data && !cc67)) {
                printf("write mismatch: ref %04X=%02X rtl %s %04X=%02X\n", ev.addr, ev.data, rtl_wr.empty() ? "none" : "",
                       rtl_wr.empty() ? 0 : rtl_wr.front().first, rtl_wr.empty() ? 0 : rtl_wr.front().second);
                ok = false; break;
            }
            if (cc67) {                                          // keep both memories equal (hardware CC bits 7 / 6 = 1),
                bool later = false;                              // unless a later write of this step hit the same byte
                for (auto *e2 = &ev + 1; e2 < r.bus_log.data() + r.bus_log.size(); e2++) later |= e2->write && e2->addr == ev.addr;
                if (!later) r.mem[ev.addr] = rtl_wr.front().second;
            }
            rtl_wr.pop_front();
        }
        r.bus_log.clear(); rtl_wr.clear();
        if (!ok) {
            printf("MISMATCH fetch %ld PC %04X op %02X (prev op %02X): ref A=%02X B=%02X X=%04X S=%04X CC=%02X | rtl A=%02X B=%02X X=%04X S=%04X CC=%02X\n",
                   fetches, fpc, mem[fpc], prev_op, r.a(), r.b(), r.x(), r.sp(), r.cc() | 0xC0,
                   t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_sp, t->dbg_cc);
            if (!errors) { for (auto &h : hist) printf("%s\n", h.c_str());
                           printf("  bytes at %04X:", prev_pc); for (int k = 0; k < 6; k++) printf(" %02X", mem[(prev_pc + k) & 0xFFFF]);
                           printf("\n"); }
            errors++;
            n0 = ncyc; r0 = r.cycles_total();
        }
        // random interrupt activity, changed only at fetches (= during the instruction now starting)
        // no line changes while TAP / CLI execute: MAME runs TAP / CLI and the next instruction as one step, so it
        // cannot take an NMI between them (hardware can: the ITMP delay only holds IRQ off)
        if (irq_mode && mem[fpc] != 0x06 && mem[fpc] != 0x0E && mem[fpc] != 0x3B && mem[fpc] != 0x3E) {   // (RTI checks inside its step too; WAI:
                                                                          // the bench drives the exit itself)
            if (!irq_hold) { int v = (rng() % 40 == 0) ? 0 : 1; if (v != (int)t->irq_n) { t->irq_n = v; pend_irq = !v; }
                             irq_hold = rng() % 30; } else irq_hold--;
            if (t->nmi_n == 0) { t->nmi_n = 1; pend_nmi = 0; }
            else if (rng() % 500 == 0) { t->nmi_n = 0; pend_nmi = 1; }
        }
        {   char hb[200];
            snprintf(hb, sizeof hb, "  fetch %ld PC %04X op %02X  A=%02X B=%02X X=%04X S=%04X CC=%02X  irq_n=%d nmi_n=%d  rtl_int=%ld ref_ints=%ld",
                     fetches, fpc, mem[fpc], t->dbg_a, t->dbg_b, t->dbg_x, t->dbg_sp, t->dbg_cc, t->irq_n, t->nmi_n,
                     rtl_int, ints);
            hist.push_back(hb); if (hist.size() > 10) hist.pop_front(); }
        if (halt_mode && t->halt_n && mem[fpc] != 0x06 && mem[fpc] != 0x0E && mem[fpc] != 0x3B && mem[fpc] != 0x3E &&
            rng() % 200 == 0) { t->halt_n = 0; halt_from = halt_cyc; halt_len = 1 + rng() % 30; halts++; }
        uint8_t op = mem[fpc]; prev_op = op; prev_pc = fpc;
        prev_combined = (op == 0x0E || op == 0x06);
    }
    (void)r0;
    printf("seed %u: %ld fetches compared%s, %ld skipped (TAP / CLI combined steps), %ld errors\n", seed, fetches,
           undoc ? " (stopped at WAI / an excluded op code)" : "", skips, errors);
    if (irq_mode) printf("  interrupt entries: %ld (WAI exits: %ld)\n", ints, waits);
    printf("  datasheet bus check: %ld cycles, %ld mismatches\n", bus_checked, bus_err);
    if (halt_mode) printf("  HALTs: %ld, idle cycles %ld, bad idle cycles %ld\n", halts, halt_cyc, halt_bad);
    if (halt_bad) errors++;
    if (bus_err) errors++;
    delete t;
    return errors ? 1 : 0;
}
