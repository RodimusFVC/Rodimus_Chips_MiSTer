// ref_selftest.cpp -- sanity checks of m68705_ref.h (MAME's own code, extracted) against values worked out by hand from
// the MAME source (m6805.cpp cycle table / execute_run, 6805ops.hxx, m68705.cpp timer / interrupt / ports).  g++ only.
#include "m68705_ref.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

static int checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("SELFTEST FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

typedef m68705_ref<m68705p5_device> R5;

struct M {
    R5 r;
    M(std::initializer_list<int> prog, int at = 0x100, uint8_t mor = 0x00) {
        u8 *rom = r.user_rom();
        rom[0x7fe] = at >> 8; rom[0x7ff] = at & 0xff;
        rom[0x7fa] = 0x02; rom[0x7fb] = 0x00;          // /IRQ -> $200
        rom[0x7f8] = 0x03; rom[0x7f9] = 0x00;          // timer -> $300
        rom[0x7fc] = 0x04; rom[0x7fd] = 0x00;          // SWI -> $400
        rom[0x784] = mor;
        int a = at; for (int b : prog) rom[a++] = (u8)b;
        r.power_up(); r.device_reset();
        r.m_icount = 0; r.cyc_base = 0; r.wlog.clear();
    }
    void put(int a, std::initializer_list<int> p) { for (int b : p) r.user_rom()[a++] = (u8)b; }
    long long run(int n) { long long c0 = r.cyc_now(); for (int i = 0; i < n; i++) r.step(); return r.cyc_now() - c0; }
    u16 pc() { return r.m_pc.w.l; }
};

int main()
{
    // 1. reset state (m6805_base_device::device_reset + hmos + m68705 + timer.reset())
    { M m({0x9d});
      CHECK(m.pc() == 0x100 && m.r.m_a == 0 && m.r.m_x == 0 && m.r.m_cc == 0x08 && m.r.m_s.w.l == 0x7f, "reset regs");
      CHECK(m.r.m_timer.m_tdr == 0xff && m.r.m_timer.m_tcr == 0x7f && m.r.m_timer.m_prescale == 0x7f, "reset timer");
      CHECK(m.r.m_port_latch[0] == 0xff && m.r.m_port_latch[1] == 0xff && m.r.m_port_ddr[0] == 0, "latches $FF, DDR 0");
      CHECK(m.r.m_pcr == 0xff && m.r.m_timer.m_divisor == 7 && m.r.m_timer.m_source == m6805_timer::CLOCK, "pcr / divisor"); }
    // 2. HMOS cycle counts: LDA# 2, STA dir 5, LDA ix2 6, STA ix1 6, DECX 4, BNE 4, NOP 2
    { M m({0xa6,0x12, 0xb7,0x40, 0xd6,0x01,0x00, 0xe7,0x50, 0x5a, 0x26,0x00, 0x9d});
      CHECK(m.run(1) == 2, "LDA #"); CHECK(m.run(1) == 5, "STA dir"); CHECK(m.run(1) == 6, "LDA ix2");
      CHECK(m.run(1) == 6, "STA ix1"); CHECK(m.run(1) == 4, "DECX"); CHECK(m.run(1) == 4, "BNE"); CHECK(m.run(1) == 2, "NOP"); }
    // 3. boot copy loop LDA ix2 / STA ix1 / DECX / BNE = 20 cycles per pass
    { M m({0xae,0x04, 0xd6,0x02,0x00, 0xe7,0x40, 0x5a, 0x26,0xf8, 0x9d});
      m.run(1); CHECK(m.run(4) == 20, "copy loop pass"); }
    // 4. BRSET 10, BSET 7, JSR ext 8 (pushes PCL at $7F then PCH), RTS 6, SWI 11, RTI 9
    { M m({0x10,0x20, 0x00,0x20,0x02, 0x9d, 0x9d, 0xcd,0x01,0x20}); m.put(0x120, {0x81});
      CHECK(m.run(1) == 7, "BSET"); CHECK(m.run(1) == 10 && m.pc() == 0x107 && (m.r.m_cc & 1), "BRSET taken, C=1 pc=%04x", m.pc());
      CHECK(m.run(1) == 8 && m.pc() == 0x120 && m.r.ram()[0x7f - 0x10] == 0x0a && m.r.ram()[0x7e - 0x10] == 0x01, "JSR ext");
      CHECK(m.run(1) == 6 && m.pc() == 0x10a && m.r.m_s.w.l == 0x7f, "RTS"); }
    { M m({0x83}); m.put(0x400, {0x80});
      CHECK(m.run(1) == 11 && m.pc() == 0x400 && (m.r.m_cc & 0x08) && m.r.m_s.w.l == 0x7a, "SWI");
      CHECK(m.r.ram()[0x7b - 0x10] == 0x08 && m.r.ram()[0x7f - 0x10] == 0x01 && m.r.ram()[0x7e - 0x10] == 0x01, "SWI frame");
      CHECK(m.run(1) == 9 && m.pc() == 0x101 && m.r.m_cc == 0x08, "RTI"); }
    // 5. illegal opcodes: 4 cycles, PC + 1, nothing else; WAIT / STOP / MUL are illegal on HMOS
    for (int op : {0x31, 0x42, 0x8e, 0x8f, 0x82, 0x9e, 0xa7, 0xac, 0xaf}) {
      M m({op, 0x9d}); CHECK(m.run(1) == 4 && m.pc() == 0x101 && m.r.m_a == 0, "illegal %02x", op); }
    // 6. /IRQ edge latch: asserted and released while I = 1 -> still pending; CLI then taken (11 cycles + first op)
    { M m({0x9d, 0x9a, 0x9d}); m.put(0x200, {0x9d});
      m.r.execute_set_input(M6805_IRQ_LINE, ASSERT_LINE); m.r.execute_set_input(M6805_IRQ_LINE, CLEAR_LINE);
      CHECK(m.r.m_pending_interrupts == 1, "edge latched");
      CHECK(m.run(1) == 2 && m.pc() == 0x101, "I=1: not taken"); CHECK(m.run(1) == 2, "CLI");
      CHECK(m.run(1) == 13 && m.pc() == 0x201 && m.r.m_pending_interrupts == 0, "taken after the line was released");
      CHECK(m.r.ram()[0x7b - 0x10] == 0x00 && m.r.ram()[0x7d - 0x10] == 0x00 && m.r.ram()[0x7f - 0x10] == 0x02, "frame (CC with I=0, PCL=02)"); }
    // 7. line held asserted: one service only (no new edge)
    { M m({0x9a, 0x9d, 0x9d}); m.put(0x200, {0x80});
      m.r.execute_set_input(M6805_IRQ_LINE, ASSERT_LINE); m.run(1);
      CHECK(m.run(1) == 11 + 9 && m.pc() == 0x101, "entry + RTI");
      CHECK(m.run(1) == 2 && m.pc() == 0x102, "no re-entry while the line stays asserted"); }
    // 8. timer: divisor 7 and prescaler $7F after reset: the first NOP (2) carries -> TDR $FE, prescaler 1
    { M m({0x9d, 0x9d}); m.run(1);
      CHECK(m.r.m_timer.m_tdr == 0xfe && m.r.m_timer.m_prescale == 1, "first carry tdr=%02x ps=%d", m.r.m_timer.m_tdr, m.r.m_timer.m_prescale); }
    // 9. TCR write $07 (PGM): divisor 7, source clock, TCR = $07; TCR reads with bit 3 clear; PSC clears the prescaler
    { M m({0xa6,0x0f, 0xb7,0x09, 0xb6,0x09, 0x9d});
      m.run(2); CHECK(m.r.m_timer.m_tcr == 0x07 && m.r.m_timer.m_prescale == 5, "tcr=%02x ps=%d", m.r.m_timer.m_tcr, m.r.m_timer.m_prescale);
      m.run(1); CHECK(m.r.m_a == 0x07, "TCR read %02x", m.r.m_a); }
    // 10. MOR timer option: TCR writes force TIE, never change divisor / source, TCR3 reads 1
    { M m({0xa6,0x00, 0xb7,0x09, 0xb6,0x09}, 0x100, 0x43);
      CHECK(m.r.m_timer.m_divisor == 3 && m.r.m_timer.m_options == m6805_timer::TIMER_MOR, "MOR options");
      m.run(3); CHECK(m.r.m_timer.m_tcr == 0x10 && m.r.m_a == 0x18 && m.r.m_timer.m_divisor == 3, "MOR tcr=%02x A=%02x", m.r.m_timer.m_tcr, m.r.m_a); }
    // 11. timer interrupt: TDR 1, divisor 0 (TCR $00): the TCR write's own 5 cycles take TDR 1 -> $FC with TIR set;
    //     the request is level: taken, not cleared by the entry; cleared by a TCR write with bit 7 = 0
    { M m({0xa6,0x01, 0xb7,0x08, 0xa6,0x00, 0xb7,0x09, 0x9a, 0x9d}); m.put(0x300, {0xa6,0x00, 0xb7,0x09, 0x80});
      m.run(4); CHECK(m.r.m_timer.m_tdr == 0xfc && (m.r.m_timer.m_tcr & 0x80) && m.r.m_pending_interrupts == 2, "tir tdr=%02x", m.r.m_timer.m_tdr);
      m.run(1); CHECK(m.run(1) == 11 + 2 && m.pc() == 0x302 && m.r.m_pending_interrupts == 2, "timer entry, still pending");
      m.run(1); CHECK(m.r.m_pending_interrupts == 0 && !(m.r.m_timer.m_tcr & 0x80), "cleared by TCR write"); }
    // 12. TDR = 0 counts as 256: no interrupt when it wraps to $FF
    { M m({0xa6,0x00, 0xb7,0x09, 0xa6,0x00, 0xb7,0x08, 0x9d});
      m.run(4); CHECK(m.r.m_timer.m_tdr == 0xfb && !(m.r.m_timer.m_tcr & 0x80), "tdr 0 wrap tdr=%02x", m.r.m_timer.m_tdr); }
    // 13. DDRs read $FF, unmapped I/O $FF, PCR write lock-out of /PGE
    { M m({0xb6,0x04, 0xb6,0x07, 0xa6,0x01, 0xb7,0x0b, 0xb6,0x0b, 0xa6,0x00, 0xb7,0x0b, 0xb6,0x0b});
      m.run(1); CHECK(m.r.m_a == 0xff, "DDR read"); m.run(1); CHECK(m.r.m_a == 0xff, "unmapped");
      m.run(3); CHECK(m.r.m_a == 0xff, "PCR 01 -> ff"); m.run(3); CHECK(m.r.m_a == 0xfc, "PCR 00 -> %02x", m.r.m_a); }
    // 14. PC is 16 bits: JMP $0F00 fetches $700, JSR from there pushes PCH $0F
    { M m({0xcc,0x0f,0x00}); m.put(0x700, {0xbd,0x40});
      m.run(1); CHECK(m.pc() == 0x0f00, "JMP ext 16 bit"); m.run(1);
      CHECK(m.pc() == 0x0040 && m.r.ram()[0x7e - 0x10] == 0x0f && m.r.ram()[0x7f - 0x10] == 0x02, "JSR pushes PCH %02x", m.r.ram()[0x7e - 0x10]); }
    // 15. RTI loads all 8 CC bits; BRCLR sets C = the bit; SBC borrow; ADD half carry
    { M m({0x80}); m.r.ram()[0x7b - 0x10] = 0xe5; m.r.m_s.w.l = 0x7a; m.r.ram()[0x7e - 0x10] = 0x01; m.r.ram()[0x7f - 0x10] = 0x00;
      m.run(1); CHECK(m.r.m_cc == 0xe5 && m.pc() == 0x100, "RTI CC %02x", m.r.m_cc); }
    { M m({0xa6,0x01, 0xb7,0x20, 0x01,0x20,0x10}); m.run(3); CHECK((m.r.m_cc & 1) && m.pc() == 0x107, "BRCLR bit set: C=1, not taken"); }
    { M m({0x99, 0xa6,0x00, 0xa2,0x00}); m.run(3); CHECK(m.r.m_a == 0xff && (m.r.m_cc & 0x05) == 0x05, "SBC 0-0-1"); }
    { M m({0xa6,0x0f, 0xab,0x01}); m.run(2); CHECK(m.r.m_a == 0x10 && (m.r.m_cc & 0x10), "ADD H"); }
    // 16. BIL / BIH follow the line state, not the latch
    { M m({0x2e,0x02, 0x9d, 0x9d, 0x2f,0x10}); m.r.execute_set_input(M6805_IRQ_LINE, ASSERT_LINE);
      m.run(1); CHECK(m.pc() == 0x104, "BIL taken"); m.r.execute_set_input(M6805_IRQ_LINE, CLEAR_LINE);
      m.run(1); CHECK(m.pc() == 0x116, "BIH taken %04x", m.pc()); }
    // 17. /IRQ beats the timer; after reset the timer line state survives (pending cleared)
    { M m({0x9a, 0x9d}); m.put(0x200, {0x9d}); m.r.execute_set_input(M6805_IRQ_LINE, ASSERT_LINE);
      m.r.execute_set_input(M6805_INT_TIMER, ASSERT_LINE); m.run(1); m.run(1);
      CHECK(m.pc() == 0x201 && m.r.m_pending_interrupts == 2, "IRQ first, timer still pending");
      m.r.device_reset(); CHECK(m.r.m_pending_interrupts == 0 && m.r.m_irq_state[1] == ASSERT_LINE, "reset keeps line state"); }
    // 18. port A open drain, port C 4 bits reading $Fx
    { M m({0xa6,0x0f, 0xb7,0x06, 0xa6,0x05, 0xb7,0x02, 0xb6,0x02});
      m.r.m_port_cb_r[2].f = [](offs_t, u8) { return (u8)0x0a; };
      m.run(5); CHECK(m.r.m_a == 0xf5, "PC read %02x", m.r.m_a); }
    printf("SELFTEST PASS %d checks\n", checks);
    return 0;
}
