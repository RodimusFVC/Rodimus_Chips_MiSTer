// ref_selftest.cpp -- sanity checks of m6800_ref.h (MAME's own code, extracted) for every model it provides:
// reset, an opcode sweep (every legal opcode of the model's own insn table: cycles == MAME's cycle table, PC advance
// == the instruction length), hand-assembled programs (6800 core, 6801 additions, 6301 extras), interrupts, the 6801
// timer (OCF / TOF / ICF), SCI transmit, port DDRs, on-chip map / ROM, input lines.  Non-fatal CK()s; prints
// PASS / FAIL counts, exits non-zero on any FAIL.   `ref_selftest --csv <dir>` writes cycles_<isa>.csv instead.
// g++ only.
#include "m6800_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <set>
#include <string>

static int g_pass = 0, g_fail = 0;
static const char *g_model = "";
#define CK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL [%s] line %d: ", g_model, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// local names for MAME's register bit values (the macros of the .cpp files are #undef'd at the end of the header)
enum { TCSR_OLVL = 1, TCSR_IEDG = 2, TCSR_ETOI = 4, TCSR_EOCI = 8, TCSR_EICI = 0x10, TCSR_TOF = 0x20, TCSR_OCF = 0x40, TCSR_ICF = 0x80 };
enum { TRCSR_TDRE = 0x20, TRCSR_TE = 0x02 };

// ---------------------------------------------------------------------------------------------- instruction length
// expected length of the opcode behind a handler name; -1 = control flow (PC checked elsewhere)
static int oplen(const std::string &n)
{
    static const std::set<std::string> flow = {"jmp_ex", "jmp_ix", "jsr_di", "jsr_ex", "jsr_ix", "bsr", "rts", "rti", "swi", "wai", "slp", "trap"};
    static const std::set<std::string> rel = {"bra", "brn", "bhi", "bls", "bcc", "bcs", "bne", "beq", "bvc", "bvs", "bpl", "bmi", "bge", "blt", "bgt", "ble"};
    static const std::set<std::string> imm16 = {"ldx", "lds", "cpx", "cmpx", "ldd", "subd", "addd", "stx", "sts", "std"};
    static const std::set<std::string> imm_mem = {"aim", "oim", "eim", "tim"};
    if (flow.count(n)) return -1;
    if (n.compare(0, 6, "illegl") == 0) return n[6] - '0';
    if (n.compare(0, 5, "undoc") == 0) return 1;
    if (rel.count(n)) return 2;
    if (n == "stx_nsc" || n == "btst_ix") return 3;
    size_t us = n.rfind('_');
    if (us == std::string::npos) return 1;
    std::string base = n.substr(0, us), mode = n.substr(us + 1);
    if (mode == "ex") return 3;
    if (mode == "di" || mode == "ix") return imm_mem.count(base) ? 3 : 2;
    if (mode == "im") return imm16.count(base) ? 3 : 2;
    return 1;
}
// operand bytes that keep every opcode harmless (direct / extended address $0090, X = 0)
static void operands(const std::string &n, int *b)
{
    b[0] = 0x90; b[1] = 0x00; b[2] = 0x00;
    size_t us = n.rfind('_');
    std::string base = us == std::string::npos ? n : n.substr(0, us), mode = us == std::string::npos ? "" : n.substr(us + 1);
    if (mode == "ex") { b[0] = 0x00; b[1] = 0x90; }
    else if (mode == "im") { b[0] = 0x00; b[1] = 0x00; }
    else if (base == "aim" || base == "oim" || base == "eim" || base == "tim" || n == "btst_ix") { b[0] = 0x0f; b[1] = 0x90; }
    else if (us == std::string::npos) { b[0] = 0x00; }        // relative branches: offset 0
}

// ---------------------------------------------------------------------------------------------- bench
template <class DEV>
struct H
{
    typedef m6800_ref<DEV> R;
    R r;
    int fam;                       // 0 = 6800 table, 1 = nsc8105, 2 = 6801 table, 3 = 6301 table
    const char *const *names;
    int nop_op = 0;
    H()
    {
        r.power_up();
        const char *t = cycle_table_name(r.m_cycles);
        fam = !strcmp(t, "6800") ? 0 : !strcmp(t, "nsc8105") ? 1 : !strcmp(t, "6801") ? 2 : 3;
        names = insn_names(r.m_insn);
        for (int o = 255; o >= 0; o--) if (!strcmp(names[o], "nop")) nop_op = o;
        vec(0xfffe, 0x0200); vec(0xfff8, 0x0300); vec(0xfffa, 0x0310); vec(0xfffc, 0x0320); vec(0xfff6, 0x0330);
        vec(0xfff4, 0x0340); vec(0xfff2, 0x0350); vec(0xfff0, 0x0360); vec(0xffee, 0x0370); vec(0xffec, 0x0380);
        vec(0xffea, 0x0390);
        reset();
    }
    void vec(int a, int v) { r.poke((u16)a, (u8)(v >> 8)); r.poke((u16)(a + 1), (u8)(v & 0xff)); }
    void reset() { r.reset(); r.m_s.w.l = 0xf0; clear(); if constexpr (R::isX) r.m_ram_ctrl |= 1; }   // 6301X/Y: IRQ1 needs RCR bit 0
    void clear() { r.bus_log.clear(); r.port_log.clear(); r.pin_log.clear(); }
    void code(std::initializer_list<int> p, int at = 0x200) { r.load((u16)at, p); }
    void prog(std::initializer_list<int> p) { code(p); reset(); }
    int op() { return r.peek(r.pc()); }
    int mem(int a) { return r.peek((u16)a); }
    // one step; the cycle count must equal MAME's table entry for the opcode (not for WAI / SLP / TRAP / interrupt entries)
    // MAME's tap() and cli() (I set) run the NEXT instruction inside their own handler: that is part of the same step
    int expect_cycles(int o)
    {
        std::string n = names[o]; int e = r.m_cycles[o];
        if (n == "tap" || (n == "cli" && (r.cc() & 0x10))) e += r.m_cycles[r.peek((u16)(r.pc() + 1))];
        return e;
    }
    int sc()
    {
        int o = op(); int ex = expect_cycles(o); int c = r.step();
        if (!r.last_irq_entry) {
            std::string n = names[o];
            if (n == "wai" || n == "slp") CK(c == r.m_cycles[o] || c == r.m_cycles[o] + 1, "%s op %02x cycles %d (table %d)", n.c_str(), o, c, r.m_cycles[o]);
            else if (n == "trap") CK(c == r.m_cycles[o] + 12, "trap op %02x cycles %d (table %d + 12)", o, c, r.m_cycles[o]);
            else CK(c == ex, "op %02x (%s) cycles %d != table %d", o, n.c_str(), c, ex);
        }
        return c;
    }
    int run(int n) { int t = 0; while (n--) t += sc(); return t; }
    bool run_until_pc(int pc, int max) { while (max-- > 0) { if (r.pc() == pc) return true; sc(); } return r.pc() == pc; }
};

// ---------------------------------------------------------------------------------------------- opcode sweep
template <class DEV>
static void sweep(const char *name)
{
    H<DEV> h; (void)name;
    int legal = 0;
    for (int o = 0; o < 256; o++) {
        std::string n = h.names[o];
        int b[3]; operands(n, b);
        bool tapcli = n == "tap" || n == "cli";
        if (tapcli) b[0] = h.nop_op;                 // MAME runs the following instruction inside TAP / CLI
        h.r.load(0x200, {o, b[0], b[1], b[2]});
        h.reset();
        int c = h.sc();
        legal++;
        int len = tapcli ? 2 : oplen(n);
        if (len > 0) CK(h.r.pc() == 0x200 + len, "op %02x (%s): pc %04x, expected %04x", o, n.c_str(), h.r.pc(), 0x200 + len);
        CK(c > 0, "op %02x (%s): zero cycles", o, n.c_str());
    }
    CK(legal == 256, "sweep count");
}

// ---------------------------------------------------------------------------------------------- reset / map / buses
template <class DEV>
static void t_reset(const char *name)
{
    H<DEV> h;
    const int LDA = h.fam == 1 ? 0x45 : 0x86, STA_D = h.fam == 1 ? 0x57 : 0x97, LDA_D = h.fam == 1 ? 0x55 : 0x96;   // NSC8105 has its own opcode map
    h.prog({LDA, 0x12, STA_D, 0x90, LDA_D, 0x90, 0x01});
    CK(h.r.pc() == 0x200 && h.r.cc() == 0xd0, "reset pc %04x cc %02x (want 0200 / D0)", h.r.pc(), h.r.cc());
    CK(h.r.m_wai_state == 0 && h.r.m_nmi_pending == 0, "reset wai/nmi state");
    // the reset vector is read from the internal ROM when the model has one, else from the bench array
    { h.r.bus_log.clear(); h.r.reset(); bool vi = false, seen = false;
      for (auto &e : h.r.bus_log) if (e.addr == 0xfffe) { vi = e.internal; seen = true; }
      CK(seen && vi == h.r.in_rom(0xfffe), "reset vector read: seen=%d internal=%d rom=%d", seen, vi, h.r.in_rom(0xfffe));
      h.reset(); }
    CK(h.r.m_cycles != nullptr && h.r.m_insn != nullptr, "tables");
    // bus log of a short program: fetch, operand fetch, ...
    h.clear();
    h.sc();                                                     // LDAA #$12
    CK(h.r.bus_log.size() == 2 && h.r.bus_log[0].addr == 0x200 && !h.r.bus_log[0].write && h.r.bus_log[1].addr == 0x201 && h.r.bus_log[0].cyc == h.r.bus_log[1].cyc,
       "LDAA # bus log: %zu entries", h.r.bus_log.size());
    h.clear(); h.sc();                                          // STAA $90
    bool wr90 = false; bool in90 = false;
    for (auto &e : h.r.bus_log) if (e.write && e.addr == 0x90 && e.data == 0x12) { wr90 = true; in90 = e.internal; }
    CK(wr90, "STAA $90 write seen on the bus");
    bool want_in = H<DEV>::R::is6801;                          // $90 is on-chip RAM on every MCU model, external elsewhere
    CK(in90 == want_in, "STAA $90 internal=%d, expected %d", in90, want_in);
    h.sc();                                                     // LDAA $90
    CK(h.r.a() == 0x12, "A read back %02x", h.r.a());
    CK(h.mem(0x90) == 0x12, "peek $90");
    if (!h.r.m_rom_spans.empty()) {                             // internal ROM: reads come from the loaded image, writes are ignored
        int e = h.r.m_rom_spans[0].end; int before = h.mem(e);
        h.r.bus_wr((u16)e, (u8)(before ^ 0xff));
        CK(h.mem(e) == before, "write to internal ROM must be ignored");
        CK(h.r.rom().size() >= 0x800, "ROM image size %zu", h.r.rom().size());
        CK(h.r.in_rom(0xfffe), "reset vector inside the ROM span");
    }
    if (std::is_same_v<DEV, m6802_cpu_device>) {
        h.r.bus_log.clear(); h.r.bus_wr(0x10, 0x77);
        CK(h.r.bus_log[0].internal && h.r.iram()[0x10] == 0x77, "6802 RAM at $0000-$007F");
    }
    // illegal opcode: MAME's logerror() arguments make one extra bus read of the opcode (see README)
    if (h.fam != 3 && h.fam != 1) {
        h.code({0x00}); h.reset(); h.clear(); h.r.step();
        int reads200 = 0; for (auto &e : h.r.bus_log) if (e.addr == 0x200 && !e.write) reads200++;
        CK(reads200 == 2, "illegal opcode reads $0200 %d times (expect 2: fetch + logerror arg)", reads200);
    }
    (void)name;
}

// ---------------------------------------------------------------------------------------------- 6800 core programs
template <class DEV>
static void t_core(const char *)
{
    // arithmetic, stores, X, stack  (cycles of every step are checked against the model's table by sc())
    { H<DEV> h; h.prog({0x86,0x12, 0xc6,0x34, 0x1b, 0x97,0x90, 0xce,0x12,0x34, 0x08, 0xdf,0x92, 0x8e,0x00,0xf0, 0x36, 0x37, 0x32, 0x33});
      h.run(3);          // LDAA #$12 / LDAB #$34 / ABA
      CK(h.r.a() == 0x46 && h.r.b() == 0x34, "ABA A=%02x B=%02x", h.r.a(), h.r.b());
      h.run(2);          // STAA $90 / LDX #$1234
      CK(h.mem(0x90) == 0x46 && h.r.x() == 0x1234, "STAA / LDX");
      h.run(2);          // INX / STX $92
      CK(h.r.x() == 0x1235 && h.mem(0x92) == 0x12 && h.mem(0x93) == 0x35, "INX / STX x=%04x [92]=%02x%02x", h.r.x(), h.mem(0x92), h.mem(0x93));
      h.run(1);          // LDS #$00F0
      CK(h.r.sp() == 0x00f0, "LDS");
      h.run(2);          // PSHA / PSHB
      CK(h.mem(0xf0) == 0x46 && h.mem(0xef) == 0x34 && h.r.sp() == 0xee, "PSHA/PSHB sp=%04x", h.r.sp());
      h.run(2);          // PULA / PULB
      CK(h.r.a() == 0x34 && h.r.b() == 0x46 && h.r.sp() == 0xf0, "PULA/PULB A=%02x B=%02x", h.r.a(), h.r.b()); }
    // JSR / RTS (stack order: PCL at the higher address)
    { H<DEV> h; h.prog({0x8e,0x00,0xf0, 0xbd,0x02,0x20, 0x01}); h.code({0x39}, 0x220);
      h.run(2);
      CK(h.r.pc() == 0x220 && h.mem(0xf0) == 0x06 && h.mem(0xef) == 0x02 && h.r.sp() == 0xee, "JSR ext pc=%04x [F0]=%02x [EF]=%02x", h.r.pc(), h.mem(0xf0), h.mem(0xef));
      h.run(1);
      CK(h.r.pc() == 0x206 && h.r.sp() == 0xf0, "RTS"); }
    // loop: CLRA / INCA / CMPA #3 / BNE
    { H<DEV> h; h.prog({0x4f, 0x4c, 0x81,0x03, 0x26,0xfb, 0x01});
      CK(h.run_until_pc(0x206, 50) && h.r.a() == 3, "BNE loop A=%02x pc=%04x", h.r.a(), h.r.pc()); }
    // flags: ADDA overflow / carry / zero; half carry; DAA
    { H<DEV> h; h.prog({0x86,0x80, 0x8b,0x80, 0x86,0x7f, 0x8b,0x01, 0x86,0x19, 0x8b,0x28, 0x19});
      h.run(2); CK(h.r.a() == 0x00 && (h.r.cc() & 0x0f) == 0x07, "ADDA #80+80: A=%02x cc=%02x (Z V C)", h.r.a(), h.r.cc());
      h.run(2); CK(h.r.a() == 0x80 && (h.r.cc() & 0x2f) == 0x2a, "ADDA #7F+1: A=%02x cc=%02x (H N V)", h.r.a(), h.r.cc());
      h.run(2); CK(h.r.a() == 0x41 && (h.r.cc() & 0x20), "ADDA #19+28: A=%02x cc=%02x", h.r.a(), h.r.cc());
      h.run(1); CK(h.r.a() == 0x47, "DAA A=%02x", h.r.a()); }
    // SUBA / CMPA / SBCA / logic / shifts
    { H<DEV> h; h.prog({0x86,0x10, 0x80,0x20, 0x82,0x00, 0x86,0xf0, 0x84,0x3c, 0x8a,0x03, 0x88,0xff, 0x43, 0x40, 0x48, 0x44, 0x46, 0x47});
      h.run(2); CK(h.r.a() == 0xf0 && (h.r.cc() & 0x09) == 0x09, "SUBA 10-20: A=%02x cc=%02x (N C)", h.r.a(), h.r.cc());
      h.run(1); CK(h.r.a() == 0xef, "SBCA #0 with C: A=%02x", h.r.a());
      h.run(2); CK(h.r.a() == 0x30, "ANDA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x33, "ORAA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0xcc, "EORA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x33 && (h.r.cc() & 1), "COMA A=%02x cc=%02x", h.r.a(), h.r.cc());
      h.run(1); CK(h.r.a() == 0xcd && (h.r.cc() & 1), "NEGA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x9a && (h.r.cc() & 1), "ASLA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x4d && !(h.r.cc() & 1), "LSRA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x26 && (h.r.cc() & 1), "RORA A=%02x", h.r.a());
      h.run(1); CK(h.r.a() == 0x13 && !(h.r.cc() & 1), "ASRA A=%02x", h.r.a()); }
    // TAB / TBA / TAP / TPA / TSX / TXS / CLC SEC CLV SEV
    { H<DEV> h; h.prog({0x86,0xa5, 0x16, 0x4f, 0x17, 0x86,0x15, 0x06, 0x07, 0x8e,0x01,0x00, 0x30, 0xce,0x02,0x00, 0x35, 0x0d, 0x0c, 0x0b, 0x0a});
      h.run(2); CK(h.r.b() == 0xa5 && (h.r.cc() & 0x08), "TAB B=%02x", h.r.b());
      h.run(2); CK(h.r.a() == 0xa5, "CLRA/TBA A=%02x", h.r.a());
      h.run(2); CK(h.r.a() == 0x15 && h.r.cc() == 0x15, "TAP (+ TPA inside it) A=%02x cc=%02x", h.r.a(), h.r.cc());
      h.run(2); CK(h.r.x() == 0x0101, "TSX X=%04x", h.r.x());
      h.run(2); CK(h.r.sp() == 0x01ff, "TXS S=%04x", h.r.sp());
      h.run(1); CK(h.r.cc() & 1, "SEC"); h.run(1); CK(!(h.r.cc() & 1), "CLC");
      h.run(1); CK(h.r.cc() & 2, "SEV"); h.run(1); CK(!(h.r.cc() & 2), "CLV"); }
    // memory read-modify-write, extended and indexed addressing
    { H<DEV> h; h.prog({0x86,0x5a, 0xb7,0x04,0x00, 0xb6,0x04,0x00, 0x7c,0x04,0x00, 0x7f,0x04,0x01, 0xce,0x04,0x00, 0xa6,0x00, 0xe6,0x01, 0x6c,0x00, 0xa7,0x02});
      h.run(3); CK(h.r.a() == 0x5a && h.mem(0x400) == 0x5a, "STAA/LDAA ext");
      h.run(2); CK(h.mem(0x400) == 0x5b && h.mem(0x401) == 0, "INC / CLR ext");
      h.run(3); CK(h.r.a() == 0x5b && h.r.b() == 0x00, "LDX #, LDAA 0,X, LDAB 1,X");
      h.run(2); CK(h.mem(0x400) == 0x5c && h.mem(0x402) == 0x5b, "INC 0,X / STAA 2,X"); }
}

// ---------------------------------------------------------------------------------------------- interrupts
template <class DEV>
static void t_irq(const char *)
{
    { H<DEV> h; h.prog({0x0e, 0x01, 0x01, 0x01}); h.code({0x3b}, 0x300);   // CLI (+NOP inside) ; IRQ asserted afterwards ; RTI
      h.sc();
      CK(h.r.pc() == 0x202 && !(h.r.cc() & 0x10), "CLI runs the NOP inside: pc=%04x", h.r.pc());
      h.r.set_input_line(M6800_IRQ_LINE, ASSERT_LINE);
      int c = h.r.step();
      CK(h.r.last_irq_entry && c == 12 && h.r.pc() == 0x300 && (h.r.cc() & 0x10) && h.r.sp() == 0xe9, "IRQ entry c=%d pc=%04x sp=%04x", c, h.r.pc(), h.r.sp());
      CK(h.mem(0xf0) == 0x02 && h.mem(0xef) == 0x02 && h.mem(0xea) == 0xc0, "IRQ frame PCL=%02x PCH=%02x CC=%02x", h.mem(0xf0), h.mem(0xef), h.mem(0xea));
      h.r.set_input_line(M6800_IRQ_LINE, CLEAR_LINE);
      h.sc();
      CK(h.r.pc() == 0x202 && h.r.cc() == 0xc0 && h.r.sp() == 0xf0, "RTI pc=%04x cc=%02x", h.r.pc(), h.r.cc()); }
    { H<DEV> h; h.prog({0x0e, 0x01, 0x01}); h.code({0x01}, 0x300);        // IRQ already pending at CLI: taken inside the CLI step
      h.r.set_input_line(M6800_IRQ_LINE, ASSERT_LINE);
      int c = h.r.step(); int want = h.r.m_cycles[0x0e] + h.r.m_cycles[h.nop_op] + 12;
      CK(!h.r.last_irq_entry && c == want && h.r.pc() == 0x300 && h.mem(0xf0) == 0x02, "CLI with IRQ pending: c=%d (want %d) pc=%04x", c, want, h.r.pc()); }
    { H<DEV> h; h.prog({0x01, 0x01});                                    // NMI ignores I
      h.r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE);
      int c = h.r.step();
      CK(h.r.last_irq_entry && c == 12 && h.r.pc() == 0x320 && h.r.sp() == 0xe9, "NMI entry c=%d pc=%04x", c, h.r.pc()); }
    { H<DEV> h; h.prog({0x01, 0x01});                                    // I set: IRQ not taken
      h.r.set_input_line(M6800_IRQ_LINE, ASSERT_LINE);
      h.sc(); h.sc();
      CK(h.r.pc() == 0x202 && !h.r.last_irq_entry, "IRQ masked by I"); }
    { H<DEV> h; h.prog({0x3f}); h.code({0x01}, 0x310);                   // SWI
      h.sc();
      CK(h.r.pc() == 0x310 && (h.r.cc() & 0x10) && h.r.sp() == 0xe9 && h.mem(0xf0) == 0x01 && h.mem(0xef) == 0x02, "SWI pc=%04x sp=%04x", h.r.pc(), h.r.sp()); }
    { H<DEV> h; h.prog({0x0e, 0x01, 0x3e, 0x01}); h.code({0x01}, 0x300);   // CLI+NOP ; WAI ; IRQ wakes: 4-cycle entry, frame already pushed
      h.sc(); h.sc();
      CK((h.r.m_wai_state & 8) && h.r.sp() == 0xe9 && h.mem(0xf0) == 0x03, "WAI state wai=%d sp=%04x", h.r.m_wai_state, h.r.sp());
      for (int i = 0; i < 3; i++) { int c = h.r.step(); CK(c == 1 && h.r.pc() == 0x203, "WAI idle step c=%d pc=%04x", c, h.r.pc()); }
      h.r.set_input_line(M6800_IRQ_LINE, ASSERT_LINE);
      int c = h.r.step();
      CK(h.r.last_irq_entry && c == 4 && h.r.pc() == 0x300 && !(h.r.m_wai_state & 8) && h.r.sp() == 0xe9, "WAI wake c=%d pc=%04x", c, h.r.pc()); }
    // input lines handled the way diexec does: HALT / RESET
    { H<DEV> h; h.prog({0x01, 0x01, 0x01});
      h.r.set_input_line(INPUT_LINE_HALT, ASSERT_LINE);
      int c = h.r.step(); CK(c == 0 && h.r.pc() == 0x200, "HALT: no execution");
      h.r.set_input_line(INPUT_LINE_HALT, CLEAR_LINE);
      c = h.r.step(); CK(c > 0 && h.r.pc() == 0x201, "HALT released"); }
    { H<DEV> h; h.prog({0x01, 0x01, 0x01}); h.run(2);
      h.r.set_input_line(INPUT_LINE_RESET, ASSERT_LINE); CK(h.r.step() == 0, "RESET asserted: no execution");
      h.r.set_input_line(INPUT_LINE_RESET, CLEAR_LINE); h.r.flush_input_queue();
      CK(h.r.pc() == 0x200 && h.r.cc() == 0xd0 && h.r.m_suspend == 0, "RESET released: pc=%04x cc=%02x", h.r.pc(), h.r.cc()); }
}

// ---------------------------------------------------------------------------------------------- 6801 additions
template <class DEV>
static void t_6801(const char *)
{
    { H<DEV> h; h.prog({0xcc,0x12,0x34, 0xc3,0x00,0x01, 0x83,0x00,0x05, 0x04, 0x05, 0xdd,0x90, 0x86,0x0a, 0xc6,0x0b, 0x3d, 0xce,0x01,0x00, 0x3a, 0x3c, 0x38, 0xfc,0x00,0x90});
      h.run(1); CK(h.r.a() == 0x12 && h.r.b() == 0x34 && h.r.d() == 0x1234, "LDD # D=%04x", h.r.d());
      h.run(1); CK(h.r.d() == 0x1235, "ADDD #1 D=%04x", h.r.d());
      h.run(1); CK(h.r.d() == 0x1230, "SUBD #5 D=%04x", h.r.d());
      h.run(1); CK(h.r.d() == 0x0918 && !(h.r.cc() & 1), "LSRD D=%04x", h.r.d());
      h.run(1); CK(h.r.d() == 0x1230, "ASLD D=%04x", h.r.d());
      h.run(1); CK(h.mem(0x90) == 0x12 && h.mem(0x91) == 0x30, "STD $90 %02x%02x", h.mem(0x90), h.mem(0x91));
      h.run(3); CK(h.r.d() == 0x006e, "MUL 10*11 D=%04x", h.r.d());
      h.run(2); CK(h.r.x() == 0x016e, "LDX # / ABX X=%04x", h.r.x());
      h.run(1); CK(h.mem(0xf0) == 0x6e && h.mem(0xef) == 0x01 && h.r.sp() == 0xee, "PSHX");
      h.r.m_x.w.l = 0; h.run(1); CK(h.r.x() == 0x016e && h.r.sp() == 0xf0, "PULX X=%04x", h.r.x());
      h.run(1); CK(h.r.d() == 0x1230, "LDD ext D=%04x", h.r.d()); }
}

// ---------------------------------------------------------------------------------------------- 6301 extras
template <class DEV>
static void t_6301(const char *)
{
    { H<DEV> h; h.prog({0xcc,0x12,0x34, 0xce,0xab,0xcd, 0x18});
      h.run(3); CK(h.r.d() == 0xabcd && h.r.x() == 0x1234, "XGDX D=%04x X=%04x", h.r.d(), h.r.x()); }
    { H<DEV> h; h.prog({0x86,0xff, 0x97,0x90, 0x71,0x0f,0x90, 0x72,0xf0,0x90, 0x75,0xff,0x90, 0x7b,0x80,0x90, 0xce,0x00,0x80, 0x61,0xf0,0x10, 0x62,0x01,0x10, 0x65,0x01,0x10, 0x6b,0x01,0x10});
      h.run(2); h.run(1); CK(h.mem(0x90) == 0x0f, "AIM #0F,$90 -> %02x", h.mem(0x90));
      h.run(1); CK(h.mem(0x90) == 0xff, "OIM #F0,$90 -> %02x", h.mem(0x90));
      h.run(1); CK(h.mem(0x90) == 0x00 && (h.r.cc() & 4), "EIM #FF,$90 -> %02x cc=%02x", h.mem(0x90), h.r.cc());
      h.run(1); CK(h.mem(0x90) == 0x00 && (h.r.cc() & 4), "TIM leaves memory unchanged");
      h.run(2); CK(h.mem(0x90) == 0x00, "AIM #F0,$10,X -> %02x", h.mem(0x90));
      h.run(1); CK(h.mem(0x90) == 0x01, "OIM #01,$10,X -> %02x", h.mem(0x90));
      h.run(1); CK(h.mem(0x90) == 0x00, "EIM #01,$10,X -> %02x", h.mem(0x90));
      h.run(1); CK(h.mem(0x90) == 0x00 && (h.r.cc() & 4), "TIM #01,$10,X"); }
    // TRAP: every illegal opcode of the 6301 table enters the TRAP vector $FFEE with PC = the opcode's address
    { H<DEV> h; h.prog({0x00});
      int c = h.sc();
      CK(h.r.pc() == 0x370 && c == h.r.m_cycles[0] + 12 && h.mem(0xf0) == 0x00 && h.mem(0xef) == 0x02 && (h.r.cc() & 0x10), "TRAP pc=%04x c=%d [F0]=%02x [EF]=%02x", h.r.pc(), c, h.mem(0xf0), h.mem(0xef)); }
    // SLP: sleeps until an interrupt; IRQ with I clear -> full 12-cycle entry
    { H<DEV> h; h.prog({0x0e, 0x01, 0x1a, 0x01}); h.code({0x01}, 0x300);
      h.sc(); h.sc();
      CK(h.r.m_wai_state & 0x10, "SLP state");
      for (int i = 0; i < 3; i++) { int c = h.r.step(); CK(c == 1 && h.r.pc() == 0x203, "SLP idle c=%d", c); }
      h.r.set_input_line(M6800_IRQ_LINE, ASSERT_LINE);
      int c = h.r.step();
      CK(h.r.last_irq_entry && c == 12 && h.r.pc() == 0x300 && !(h.r.m_wai_state & 0x10), "SLP wake c=%d pc=%04x", c, h.r.pc()); }
}

// ---------------------------------------------------------------------------------------------- 6801 peripherals
template <class DEV>
static void t_periph(const char *)
{
    typedef typename H<DEV>::R R;
    // free-running counter = cycles since reset
    { H<DEV> h; h.prog({0x01, 0x01, 0x01, 0x01}); s64 t0 = h.r.cycles_total();
      int c = h.run(4);
      CK(h.r.m_counter.w.l == (u16)(h.r.cycles_total() - t0) && h.r.m_counter.w.l == c, "counter %04x vs cycles %d", h.r.m_counter.w.l, c); }
    // TOF: CH write forces $FFF8 (MAME), CL write sets the low byte; overflow sets TOF; TCSR read + CH read clears it
    { H<DEV> h; h.prog({0x86,0xff, 0x97,0x09, 0x86,0xf0, 0x97,0x0a, 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x96,0x08, 0x96,0x09});
      h.run(4); CK(h.r.m_counter.w.l >= 0xfff0 && !(h.r.m_tcsr & TCSR_TOF), "CT after CL write %04x", h.r.m_counter.w.l);
      int n = 0; while (!(h.r.m_tcsr & TCSR_TOF) && n < 30) { h.sc(); n++; }
      CK((h.r.m_tcsr & TCSR_TOF) && n < 30, "TOF set (counter %04x)", h.r.m_counter.w.l);
      while (h.r.pc() < 0x21e) h.sc();
      h.run(2); CK(!(h.r.m_tcsr & TCSR_TOF), "TOF cleared by TCSR + CH read"); }
    // OCF: OCR = $0100; flag set in the instruction that crosses it; TCSR read + OCR write clears it
    { H<DEV> h; h.prog({0xcc,0x01,0x00, 0xdd,0x0b, 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01});
      h.run(2); CK(h.r.m_output_compare[0].w.l == 0x0100, "OCR %04x", h.r.m_output_compare[0].w.l);
      // run NOPs written on the fly until the counter passes $100
      int guard = 0; while (!(h.r.m_tcsr & TCSR_OCF) && guard++ < 400) { h.r.load((u16)h.r.pc(), {0x01}); h.sc(); }
      CK((h.r.m_tcsr & TCSR_OCF) && h.r.m_counter.w.l >= 0x100 && h.r.m_counter.w.l < 0x110, "OCF set, counter %04x", h.r.m_counter.w.l); }
    // OCI interrupt: EOCI + CLI, vector $FFF4
    { H<DEV> h; h.prog({0x86,0x08, 0x97,0x08, 0x0e, 0xcc,0x00,0x80, 0xdd,0x0b}); h.code({0x01}, 0x340);
      int guard = 0; bool taken = false;
      while (guard++ < 300) { u16 pc0 = h.r.pc(); if (pc0 >= 0x200 + 10) h.r.load(pc0, {0x01}); h.r.step(); if (h.r.pc() == 0x340) { taken = true; break; } }
      CK(taken && (h.r.cc() & 0x10) && (h.r.m_tcsr & TCSR_OCF), "OCI taken: pc=%04x cc=%02x tcsr=%02x", h.r.pc(), h.r.cc(), h.r.m_tcsr); }
    // ICF: IEDG = 0 -> falling edge captures; ICRH read after TCSR read clears the flag
    { H<DEV> h; h.prog({0x01, 0x01, 0x01, 0x96,0x08, 0x96,0x0d});
      h.r.set_input_line(M6801_TIN_LINE, ASSERT_LINE); h.sc();
      CK(!(h.r.m_tcsr & TCSR_ICF), "rising edge with IEDG=0: no capture");
      u16 ctr = h.r.m_counter.w.l; h.r.set_input_line(M6801_TIN_LINE, CLEAR_LINE); h.sc();
      CK((h.r.m_tcsr & TCSR_ICF) && h.r.m_input_capture == ctr, "ICF set, ICR %04x (counter was %04x)", h.r.m_input_capture, ctr);
      h.sc(); h.run(1); h.run(1);
      CK(!(h.r.m_tcsr & TCSR_ICF), "ICF cleared by TCSR + ICRH read"); }
    // SCI transmit: RMCR $04 (E/16), TE, read TRCSR then write TDR $A5; decode the TX pin
    { H<DEV> h; h.prog({0x86,0x04, 0x97,0x10, 0x86,0x02, 0x97,0x11, 0x96,0x11, 0x86,0xa5, 0x97,0x13});
      h.run(7);
      CK(h.r.m_tdr == 0xa5 && !(h.r.m_trcsr & TRCSR_TDRE), "TDR loaded, TDRE clear (trcsr %02x)", h.r.m_trcsr);
      int guard = 0; while (guard++ < 400) { h.r.load((u16)h.r.pc(), {0x01}); h.sc(); if ((h.r.m_trcsr & TRCSR_TDRE) && h.r.cycles_total() > 600) break; }
      std::vector<pin_ev> tx; for (auto &e : h.r.pin_log) if (e.pin == PIN_SERTX) tx.push_back(e);
      CK(!tx.empty() && tx[0].state == CLEAR_LINE, "start bit seen");
      if (!tx.empty()) {
          s64 t0 = tx[0].cyc; int got[10];
          for (int n = 0; n < 10; n++) { int lvl = 1; s64 ts = t0 + 16 * n + 8; for (auto &e : tx) if (e.cyc <= ts) lvl = e.state; got[n] = lvl; }
          int exp[10] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 1};
          bool ok = true; for (int n = 0; n < 10; n++) ok = ok && got[n] == exp[n];
          CK(ok, "TX frame %d%d%d%d%d%d%d%d%d%d (want 0 10100101 1)", got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7], got[8], got[9]);
          CK(h.r.m_trcsr & TRCSR_TDRE, "TDRE set again after the frame"); } }
    // port DDR / data
    if constexpr (!R::isX && !R::isY) {
        H<DEV> h; h.prog({0x86,0xf0, 0x97,0x00, 0x86,0xa5, 0x97,0x02, 0x96,0x02, 0x96,0x00}); h.r.port_in[0] = 0x3c;
        h.run(2);
        CK(!h.r.port_log.empty() && h.r.port_log.back().port == 0 && h.r.port_log.back().data == 0x0f && h.r.port_log.back().mask == 0xf0, "DDR1 write -> out event");
        h.run(2);
        CK(h.r.port_log.back().data == 0xaf && h.r.port_log.back().mask == 0xf0, "P1 data write -> %02x/%02x", h.r.port_log.back().data, h.r.port_log.back().mask);
        h.run(1); CK(h.r.a() == 0xac, "P1 read = (in & ~ddr) | (out & ddr): %02x", h.r.a());
        h.run(1); CK(h.r.a() == 0xff, "DDR1 reads $FF: %02x", h.r.a());
    }
    if constexpr (R::isX) {
        H<DEV> h; h.prog({0x86,0x0f, 0x97,0x16, 0x86,0x05, 0x97,0x17, 0x96,0x17}); h.r.port_in[5] = 0xc0;
        h.run(2); CK(!h.r.port_log.empty() && h.r.port_log.back().port == 5 && h.r.port_log.back().data == 0xf0 && h.r.port_log.back().mask == 0x0f, "DDR6 write -> out event");
        h.run(2); CK(h.r.port_log.back().data == 0xf5 && h.r.port_log.back().mask == 0x0f, "P6 data write -> %02x", h.r.port_log.back().data);
        h.run(1); CK(h.r.a() == 0xc5, "P6 read %02x", h.r.a());
        // timer 2: E-clock input counts cycles
        H<DEV> g; g.prog({0x86,0x10, 0x97,0x1b, 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01});
        g.run(1); s64 t0 = g.r.cycles_total(); g.run(9);      // the STAA that enables it counts too
        CK(g.r.m_t2cnt == (u8)(g.r.cycles_total() - t0), "T2CNT %02x after %lld cycles", g.r.m_t2cnt, (long long)(g.r.cycles_total() - t0));
    }
    // RAM control register is readable
    { H<DEV> h; h.prog({0x96,0x14}); h.run(1); CK(h.r.a() == (u8)(h.r.m_ram_ctrl | (R::isY ? 0x00 : R::isX ? 0x30 : 0x3f)), "RCR read %02x (ram_ctrl %02x)", h.r.a(), h.r.m_ram_ctrl); }
}

// ---------------------------------------------------------------------------------------------- per model
template <class DEV>
static void model(const char *name)
{
    g_model = name;
    int f0 = g_fail, p0 = g_pass;
    const char *tn = "";
    {
        H<DEV> probe; int fam = probe.fam; tn = cycle_table_name(probe.r.m_cycles);
        t_reset<DEV>(name);
        sweep<DEV>(name);
        if (fam == 1) {                                     // NSC8105: own opcode map; NOP is $02
            H<DEV> h; h.prog({0x02, 0x02}); h.run(2); CK(h.r.pc() == 0x202, "NSC8105 NOP");
        } else {
            t_core<DEV>(name);
            t_irq<DEV>(name);
            if (fam >= 2) t_6801<DEV>(name);
            if (fam == 3) t_6301<DEV>(name);
            if constexpr (H<DEV>::R::is6801) t_periph<DEV>(name);
        }
    }
    printf("  %-10s cycle table %-7s: %5d checks, %d FAIL\n", name, tn, g_pass - p0, g_fail - f0);
}

// ---------------------------------------------------------------------------------------------- cycles CSV
static const char *mode_of(const std::string &n)
{
    static const std::set<std::string> rel = {"bra", "brn", "bhi", "bls", "bcc", "bcs", "bne", "beq", "bvc", "bvs", "bpl", "bmi", "bge", "blt", "bgt", "ble", "bsr"};
    if (rel.count(n)) return "rel";
    size_t us = n.rfind('_');
    if (us == std::string::npos) return "inh";
    std::string m = n.substr(us + 1);
    return m == "im" ? "imm" : m == "di" ? "dir" : m == "ix" ? "idx" : m == "ex" ? "ext" : "inh";
}
template <class DEV>
static void csv(const char *dir, const char *isa)
{
    H<DEV> h;
    std::string path = std::string(dir) + "/cycles_" + isa + ".csv";
    FILE *f = fopen(path.c_str(), "w");
    if (!f) { printf("cannot write %s\n", path.c_str()); exit(2); }
    fprintf(f, "opcode,handler,mnemonic,mode,mame_cycles,legal\n");
    for (int o = 0; o < 256; o++) {
        std::string n = h.names[o];
        std::string base = n.substr(0, n.rfind('_') == std::string::npos ? n.size() : n.rfind('_'));
        bool illegal = n.compare(0, 6, "illegl") == 0 || n == "trap";
        for (auto &ch : base) ch = (char)toupper(ch);
        fprintf(f, "%02X,%s,%s,%s,%d,%d\n", o, n.c_str(), illegal ? "-" : base.c_str(), mode_of(n), h.r.m_cycles[o], illegal ? 0 : 1);
    }
    fclose(f);
    printf("wrote %s\n", path.c_str());
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "--csv")) {
        csv<m6800_cpu_device>(argv[2], "6800");
        csv<nsc8105_cpu_device>(argv[2], "nsc8105");
        csv<m6801_cpu_device>(argv[2], "6801");
        csv<hd6301v1_cpu_device>(argv[2], "6301");
        return 0;
    }
    printf("m6800_ref selftest\n");
    model<m6800_cpu_device>("M6800");
    model<m6802_cpu_device>("M6802");
    model<m6808_cpu_device>("M6808");
    model<nsc8105_cpu_device>("NSC8105");
    model<m6801_cpu_device>("M6801");
    model<m6801u4_cpu_device>("M6801U4");
    model<hd6801v0_cpu_device>("HD6801V0");
    model<m6803_cpu_device>("M6803");
    model<m6803e_cpu_device>("M6803E");
    model<mc68120_device>("MC68120");
    model<mc68121_device>("MC68121");
    model<hd6301v1_cpu_device>("HD6301V1");
    model<hd6301x0_cpu_device>("HD6301X0");
    model<hd6301y0_cpu_device>("HD6301Y0");
    model<hd63701v0_cpu_device>("HD63701V0");
    model<hd63701x0_cpu_device>("HD63701X0");
    model<hd63701y0_cpu_device>("HD63701Y0");
    model<hd6303r_cpu_device>("HD6303R");
    model<hd6303x_cpu_device>("HD6303X");
    model<hd6303y_cpu_device>("HD6303Y");
    printf("SELFTEST %s: %d PASS, %d FAIL\n", g_fail ? "FAIL" : "PASS", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
