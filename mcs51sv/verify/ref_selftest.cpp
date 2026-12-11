// ref_selftest.cpp -- sanity check of mcs51_ref.h (MAME's own code, extracted) against values worked out by hand from the
// MAME source (i8051.cpp / mcs51ops.cpp), including MAME's quirks.  g++ only.
#include "mcs51_ref.h"
#include <cstdio>
#include <cstdlib>

static int checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("SELFTEST FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

struct M {
    mcs51_cpu_device R;
    uint8_t xmem[65536];
    M() {
        memset(xmem, 0, sizeof xmem);
        R.m_xdata.rd = [this](u32 a) { return xmem[a & 0xffff]; };
        R.m_xdata.wr = [this](u32 a, u8 d) { xmem[a & 0xffff] = d; };
        R.m_port_in_cb[1].f = [] { return (u8)0xff; };
        R.do_reset(); R.events.clear(); R.m_icount = 0;
    }
    void load(std::vector<uint8_t> p, int at = 0) { for (size_t i = 0; i < p.size(); i++) R.m_rom_bytes[at + i] = p[i]; }
    void run(int steps) { for (int i = 0; i < steps; i++) R.step(); }
};

int main()
{
    // 1. ADD: 0x7f + 0x01 = 0x80: CY 0, AC 1, OV 1, P 1 (0x80 has odd parity) -> PSW 0x45 ; 2 machine cycles (mov a,# = 1, add = 1)
    { M m; m.load({0x74,0x7f, 0x24,0x01}); m.run(2);
      CHECK(m.R.m_acc == 0x80, "A=%02x", m.R.m_acc); CHECK(m.R.m_psw == 0x45, "PSW=%02x", m.R.m_psw); CHECK(m.R.cyc_now() == 2, "cyc"); }
    // 2. SUBB quirk of MAME: 0x80 - 0x7f - 1 with C = 1: data + c = 0x80 -> (s8) = -128, a - that = 0 -> OV 0 (silicon: 1);
    //    result 0, CY 0, AC 1 (0 - (0xf + 1) = -16, bit 4 set) -> PSW 0x40, P 0
    { M m; m.load({0x74,0x80, 0xd3, 0x94,0x7f}); m.run(3);
      CHECK(m.R.m_acc == 0x00, "A=%02x", m.R.m_acc); CHECK(m.R.m_psw == 0x40, "PSW=%02x", m.R.m_psw); }
    // 3. MUL AB 0x20 * 0x20 = 0x400: A 0x00, B 0x04; MAME sets OV from bit 8 only (0), CY 0 ; 4 cycles
    { M m; m.load({0x74,0x20, 0x75,0xf0,0x20, 0xa4}); m.run(3);
      CHECK(m.R.m_acc == 0x00 && m.R.m_b == 0x04, "A=%02x B=%02x", m.R.m_acc, m.R.m_b); CHECK((m.R.m_psw & 0x84) == 0, "PSW=%02x", m.R.m_psw);
      CHECK(m.R.cyc_now() == 1 + 2 + 4, "cyc=%llu", (unsigned long long)m.R.cyc_now()); }
    // 4. MUL AB 0x10 * 0x10 = 0x100: B 1, A 0, OV 1
    { M m; m.load({0x74,0x10, 0x75,0xf0,0x10, 0xa4}); m.run(3); CHECK(m.R.m_b == 1 && m.R.m_acc == 0 && (m.R.m_psw & 4), "mul ov"); }
    // 5. DIV AB 0xff / 0x10 = 0x0f rem 0x0f; DIV by zero leaves A / B, sets OV, clears CY
    { M m; m.load({0x74,0xff, 0x75,0xf0,0x10, 0x84}); m.run(3);
      CHECK(m.R.m_acc == 0x0f && m.R.m_b == 0x0f && !(m.R.m_psw & 0x84), "div");
      M z; z.load({0x74,0x55, 0x75,0xf0,0x00, 0xd3, 0x84}); z.run(4);
      CHECK(z.R.m_acc == 0x55 && z.R.m_b == 0 && (z.R.m_psw & 4) && !(z.R.m_psw & 0x80), "div0 PSW=%02x", z.R.m_psw); }
    // 6. DA A: 0x9a -> +6 = 0xa0 -> high nibble > 9: +0x60 -> 0x100 : A 0, CY 1
    { M m; m.load({0x74,0x9a, 0xd4}); m.run(2); CHECK(m.R.m_acc == 0 && (m.R.m_psw & 0x80), "da"); }
    // 7. @Ri on a 128 byte part: write to 0x81 (the SP SFR on a real part's direct space) is dropped, read returns 0
    { M m; m.load({0x78,0x81, 0x76,0x00, 0x74,0x55, 0xe6}); m.run(4);
      CHECK(m.R.m_sp == 0x07, "SP=%02x (an @Ri write above 0x7f must not reach the SFRs)", m.R.m_sp); CHECK(m.R.m_acc == 0x00, "A=%02x", m.R.m_acc); }
    // 8. LCALL pushes the low byte first at SP+1, then the high byte; ret pops high first
    { M m; m.load({0x12,0x01,0x00}); m.load({0x22}, 0x100); m.run(1);
      CHECK(m.R.m_sp == 9 && m.R.m_internal_ram[8] == 0x03 && m.R.m_internal_ram[9] == 0x00 && m.R.m_pc == 0x100, "lcall");
      m.run(1); CHECK(m.R.m_pc == 3 && m.R.m_sp == 7, "ret"); }
    // 9. PUSH SP: SP increments before the source is read (pushes 8)
    { M m; m.load({0xc0,0x81}); m.run(1); CHECK(m.R.m_sp == 8 && m.R.m_internal_ram[8] == 8, "push sp"); }
    // 10. timer 0, mode 1: TR0 set by SETB (1 cycle: mcs51_cycles[0xd2] = 1) then counts 1 per cycle: after SETB's own burn TL0 = 1
    { M m; m.load({0x75,0x89,0x01, 0xd2,0x8c, 0x00,0x00,0x00}); m.run(2); CHECK(m.R.m_tl0 == 1, "tl0=%d", m.R.m_tl0); m.run(3); CHECK(m.R.m_tl0 == 4, "tl0=%d", m.R.m_tl0); }
    // 11. T0 as a counter: falling edge of the pin = line 0 -> 1; counted only while TR0 = 1; delta = edges, not cycles
    { M m; m.load({0x75,0x89,0x05, 0xd2,0x8c, 0x00,0x00,0x00,0x00});
      m.run(1); m.R.set_line(MCS51_T0_LINE, ASSERT_LINE); m.R.set_line(MCS51_T0_LINE, CLEAR_LINE); CHECK(m.R.m_t0_cnt == 0, "not counted while TR0 = 0");
      m.run(1); m.R.set_line(MCS51_T0_LINE, ASSERT_LINE); m.R.set_line(MCS51_T0_LINE, CLEAR_LINE); CHECK(m.R.m_t0_cnt == 1, "counted");
      m.run(1); CHECK(m.R.m_tl0 == 1, "tl0=%d", m.R.m_tl0); }
    // 12. INT0 (level mode): assert sets IE0; an IE write inhibits the next poll (MAME m_irq_delayed), so the NOP after
    //     MOV IE runs first; the poll after it takes vector 0x0003 (RETI there pops back to 4)
    { M m; m.load({0x02,0x00,0x20}); m.load({0x32}, 3); m.load({0x75,0xa8,0x81, 0x00,0x00,0x00,0x00}, 0x20);
      m.run(2); m.R.set_line(MCS51_INT0_LINE, ASSERT_LINE); CHECK(m.R.m_tcon & 2, "ie0");     // ljmp, mov ie
      m.run(1); CHECK(m.R.m_pc == 0x24 && m.R.m_sp == 7, "IE write inhibits one poll: pc=%04x sp=%02x", m.R.m_pc, m.R.m_sp);
      m.run(1); CHECK(m.R.m_pc == 0x24 && m.R.m_sp == 7 && m.R.m_irq_active == 0 && m.R.cyc_now() == 2 + 1 + 1 + 1 + 2 + 2 - 0,
                      "irq taken, RETI back: pc=%04x sp=%02x act=%d cyc=%llu", m.R.m_pc, m.R.m_sp, m.R.m_irq_active, (unsigned long long)m.R.cyc_now()); }
    // 13. cycle table spot checks (mcs51_cycles): NOP 1, LJMP 2, MOVX 2, DIV 4, MUL 4, CJNE 2, RET 2
    { const uint8_t *t = mcs51_cpu_device::mcs51_cycles;
      CHECK(t[0x00] == 1 && t[0x02] == 2 && t[0xe0] == 2 && t[0x84] == 4 && t[0xa4] == 4 && t[0xb4] == 2 && t[0x22] == 2 && t[0xa5] == 1, "cycle table"); }
    // 14. reserved opcode 0xA5: one byte, one cycle, no effect
    { M m; m.load({0xa5, 0x00}); m.run(1); CHECK(m.R.m_pc == 1 && m.R.cyc_now() == 1, "a5"); }
    // 15. RMW on a port reads the latch, not the pins: P1 pins read 0xff, latch 0x0f -> ANL P1,#0xf0 gives 0x00 (not 0xf0)
    { M m; m.load({0x75,0x90,0x0f, 0x53,0x90,0xf0}); m.run(2); CHECK(m.R.m_p1 == 0x00, "p1=%02x", m.R.m_p1);
      M n; n.R.m_port_in_cb[1].f = [] { return (u8)0xf0; }; n.load({0x75,0x90,0xff, 0xe5,0x90}); n.run(2); CHECK(n.R.m_acc == 0xf0, "pin read A=%02x", n.R.m_acc); }
    // 16. reset values
    { M m; CHECK(m.R.m_sp == 7 && m.R.m_p0 == 0xff && m.R.m_p3 == 0xff && m.R.m_tcon == 0 && m.R.m_psw == 0, "reset"); }
    printf("ref_selftest: %d checks ok\n", checks);
    return 0;
}
