// tb_mcs51.cpp -- lockstep bench: mcs51sv (Verilator) against MAME's mcs51_cpu_device (verify/mcs51_ref.h).
//
// One "step" = what MAME's execute_run() loop body does: interrupt poll (+ vector entry) + one instruction + its
// machine cycles.  After every step the bench compares the architectural state (PC, A, B, PSW, SP, DPTR, all of IRAM,
// every SFR, port latches), the internal state that decides later behaviour (UART, interrupt bookkeeping, timer input
// counts, line states) and the cycle count, and the event streams (port writes, MOVX reads / writes: address, data,
// cycle).  External stimulus (INT0 / INT1 / T0 / T1 edges and pulses, port pins, MOVX wait states) is applied between
// steps, in the gap the core leaves after a retire (POLL0..POLL3), identically to the reference.
//
//   usage: Vtb_top directed <seed>
//          Vtb_top ops <lo> <hi> <per_op> <seed>      every opcode lo..hi, random state each execution
//          Vtb_top rand <steps> <seed>                random programs + random external events
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "Vtb_top.h"
#include "verilated.h"
#include "mcs51_ref.h"

#define RT(n) (top->tb_top__DOT__dut__DOT__##n)
#define RT_SP(B)  ((B).top->tb_top__DOT__dut__DOT__sp)
#define RT_TL0(B) ((B).top->tb_top__DOT__dut__DOT__tl0)

enum { S_BURN = 0, S_TK0 = 1, S_POLL0 = 5 };
static const int LINE_ORDER[4] = {2, 3, 0, 1};      // T0, T1, INT0, INT1 (MAME line numbers), the order the reference applies them

struct Bench {
    Vtb_top *top;
    mcs51_cpu_device *R;
    uint64_t rng = 88172645463325252ull;
    uint8_t rom[65536];
    uint8_t pin[4] = {0xff, 0xff, 0xff, 0xff};
    uint8_t slot1 = 0xff;      // p3 value for the first clock of the gap
    int slot = 2;
    int P = 1, pcnt = 0;
    uint8_t rom_d_reg = 0;
    uint64_t ticks = 0;
    int xw_mode = 0, xw_left = 0; bool xw_active = false;
    uint64_t xrd_rtl = 0, xrd_ref = 0, xseed = 0;
    std::vector<mcs51_event> ev_rtl;
    uint8_t ref_p3o = 0xff;
    // pending external actions for the next step: 0 none, 1 -> asserted, 2 -> deasserted, 3 pulse (assert + clear)
    int act[4] = {0, 0, 0, 0};
    // statistics
    uint64_t steps = 0, cov[256], irq_entries = 0, n_movx = 0, n_portw = 0, n_pulses = 0, n_edges = 0, n_nest = 0, n_ser_ev = 0,
             n_tf = 0, n_ri_ti = 0;
    uint64_t mismatches = 0;
    bool verbose = false; uint64_t vstep = 0;
    // history for failure reports
    struct Hist { uint16_t pc; uint8_t op, b1, b2; };
    Hist hist[16]; int hh = 0;
    uint8_t pre_tcon = 0, pre_ie = 0, pre_tmod = 0, pre_tl0 = 0, pre_th0 = 0, pre_tl1 = 0, pre_th1 = 0; int pre_t0c = 0; uint32_t pre_ls = 0; uint8_t pre_pin3 = 0, pre_slot1 = 0, pre_acts[4] = {0,0,0,0}; int pre_slot = 0;

    uint64_t rnd() { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
    uint8_t r8() { return (uint8_t)(rnd() >> 24); }
    uint32_t rn(uint32_t n) { return (uint32_t)((rnd() >> 16) % n); }

    uint8_t xval(uint32_t a, uint64_t n) {
        uint64_t h = (a * 0x9E3779B97F4A7C15ull) ^ (n * 0xC2B2AE3D27D4EB4Full) ^ xseed;
        h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32;
        return (uint8_t)h;
    }

    Bench() {
        top = new Vtb_top;
        R = new mcs51_cpu_device;
        memset(cov, 0, sizeof cov);
        memset(rom, 0, sizeof rom);
        memset(hist, 0, sizeof hist);
        R->m_program.rom = rom;
        R->m_xdata.rd = [this](u32 a) { u8 v = xval(a, xrd_ref++); R->events.push_back({EV_X_RD, a, v, R->cyc_now()}); return v; };
        R->m_xdata.wr = [this](u32 a, u8 d) { R->events.push_back({EV_X_WR, a, d, R->cyc_now()}); };
        for (int i = 0; i < 4; i++) {
            R->m_port_in_cb[i].f  = [this, i]() { return pin[i]; };
            R->m_port_out_cb[i].f = [this, i](u8 d) { R->events.push_back({EV_PORT_W, (u32)i, d, R->cyc_now()}); if (i == 3) ref_p3o = d; };
        }
        top->rst = 0; top->osc_ce = 0; top->rom_d = 0; top->x_di = 0; top->x_ack = 0;
        top->p0_i = top->p1_i = top->p2_i = top->p3_i = 0xff;
    }

    // ------------------------------------------------------------------ RTL clocking
    int pick_wait() {
        switch (xw_mode) {
        case 0: return 0;
        case 1: return rn(4);
        default: return rn(10) == 0 ? 20 + rn(400) : rn(3);
        }
    }

    void clk() {
        top->osc_ce = (pcnt == 0);
        pcnt++; if (pcnt >= P) pcnt = 0;
        if (RT(tick_acc)) ticks++;
        top->p0_i = pin[0]; top->p1_i = pin[1]; top->p2_i = pin[2];
        top->p3_i = (slot == 0) ? slot1 : pin[3];
        if (slot < 2) slot++;
        if (top->x_rd || top->x_wr) {
            if (!xw_active) { xw_active = true; xw_left = pick_wait(); }
            if (xw_left > 0) { xw_left--; top->x_ack = 0; top->x_di = r8(); }
            else {
                top->x_ack = 1;
                uint32_t a = top->x_a;
                if (top->x_rd) { uint8_t v = xval(a, xrd_rtl++); top->x_di = v; ev_rtl.push_back({EV_X_RD, a, v, ticks}); }
                else           { top->x_di = r8(); ev_rtl.push_back({EV_X_WR, a, top->x_do, ticks}); }
                xw_active = false;
            }
        } else { top->x_ack = (uint8_t)(rnd() >> 40) & 1; top->x_di = r8(); xw_active = false; }
        top->rom_d = rom_d_reg;
        rom_d_reg = rom[top->rom_a];
        top->eval();                                   // settle the combinational nets on the new inputs before the edge
        if (verbose) printf("  clk st=%d t0cnt=%d tl0=%02x p3i=%02x ls_t0=%d pend=%d tick=%d ev_as=%x run0=%d tcon=%02x tmod=%02x ls_i0=%d ls_i1=%d ls_t1=%d pend5=%02x ints=%02x delayed=%02x act=%d take=%d ie=%02x ip=%02x\n", RT(st), RT(t0_cnt), RT(tl0), top->p3_i, RT(ls_t0), RT(pend), RT(tick_acc), RT(ev_as), RT(run0), RT(tcon), RT(tmod), RT(ls_i0), RT(ls_i1), RT(ls_t1), RT(pend5), RT(ints), RT(delayed), RT(act), RT(take), RT(ie), RT(ip));
        top->clk = 1; top->eval(); top->clk = 0; top->eval();
        if (top->p_wr) {
            const uint8_t v[4] = {top->p0_o, top->p1_o, top->p2_o, top->p3_o};
            for (int n = 0; n < 4; n++) if ((top->p_wr >> n) & 1) ev_rtl.push_back({EV_PORT_W, (u32)n, v[n], ticks});
        }
    }

    // ------------------------------------------------------------------ reset
    void reset_both() {
        R->do_reset(); R->events.clear(); R->m_icount = 0; ref_p3o = 0xff; xrd_ref = 0; xrd_rtl = 0;
        top->rst = 1;
        for (int i = 0; i < 4; i++) clk();
        top->rst = 0;
        ev_rtl.clear(); ticks = 0; slot = 2; pcnt = 0; xw_active = false;
        slot1 = pin[3];
        // lines already asserted at reset time: the RTL sees the assert as an event on its first clocks, tell the reference
        for (int k = 0; k < 4; k++) { int L = LINE_ORDER[k]; if (!((pin[3] >> (2 + L)) & 1)) R->set_line(L, ASSERT_LINE); }
        settle_clk();                      // the RTL sees those asserted pins now (events against its reset line state 0)
        slot = 2; slot1 = pin[3];
    }

    // ------------------------------------------------------------------ state mapping
    uint8_t psw_rtl() {
        uint8_t par = __builtin_parity(RT(acc)) & 1;
        return (RT(cy) << 7) | (RT(ac) << 6) | (RT(f0) << 5) | (RT(rs) << 3) | (RT(ov) << 2) | (RT(f1) << 1) | par;
    }

    // copy the reference's whole state into the RTL (used after randomising the reference)
    void sync_ref_to_rtl() {
        RT(pc) = R->m_pc;
        RT(acc) = R->m_acc; RT(breg) = R->m_b; RT(sp) = R->m_sp; RT(dpl) = R->m_dptr & 0xff; RT(dph) = R->m_dptr >> 8;
        RT(cy) = (R->m_psw >> 7) & 1; RT(ac) = (R->m_psw >> 6) & 1; RT(f0) = (R->m_psw >> 5) & 1;
        RT(rs) = (R->m_psw >> 3) & 3; RT(ov) = (R->m_psw >> 2) & 1; RT(f1) = (R->m_psw >> 1) & 1;
        RT(p0) = R->m_p0; RT(p1) = R->m_p1; RT(p2) = R->m_p2; RT(p3) = R->m_p3; RT(p3_o) = ref_p3o;
        RT(tcon) = R->m_tcon; RT(tmod) = R->m_tmod; RT(tl0) = R->m_tl0; RT(th0) = R->m_th0; RT(tl1) = R->m_tl1; RT(th1) = R->m_th1;
        RT(scon) = R->m_scon; RT(sbuf) = R->m_sbuf; RT(ie) = R->m_ie; RT(ip) = R->m_ip; RT(pcon) = R->m_pcon;
        RT(t0_cnt) = R->m_t0_cnt; RT(t1_cnt) = R->m_t1_cnt;
        RT(ls_i0) = R->m_last_line_state & 1; RT(ls_i1) = (R->m_last_line_state >> 1) & 1;
        RT(ls_t0) = (R->m_last_line_state >> 2) & 1; RT(ls_t1) = (R->m_last_line_state >> 3) & 1;
        RT(u_dout) = R->m_uart.data_out; RT(u_din) = R->m_uart.data_in; RT(u_txbit) = R->m_uart.txbit; RT(u_rxbit) = R->m_uart.rxbit;
        RT(u_txd) = R->m_uart.txd; RT(u_rxb8) = R->m_uart.rxb8; RT(u_smod) = R->m_uart.smod_div; RT(u_txclk) = R->m_uart.tx_clk;
        RT(u_rxclk) = R->m_uart.rx_clk;
        RT(act) = R->m_irq_active & 3; RT(delayed) = R->m_irq_delayed & 0x1f;
        RT(lastjb0) = (R->m_last_op == 0x20 && R->m_last_bit == 0xb2);
        RT(lastjb1) = (R->m_last_op == 0x20 && R->m_last_bit == 0xb3);
        RT(jbfall) = (uint16_t)(R->m_ppc + 3);
        for (int i = 0; i < 128; i++) RT(iram)[i] = R->m_internal_ram[i];
        settle_clk();
    }

    // Verilator only re-evaluates flop-derived combinational nets on a clock edge, so after poking the RTL state one quiet
    // clock (pins = the poked line state, no oscillator enable, no MOVX) refreshes them; the core is in its POLL gap
    // (no state-dependent action); st is then put back to POLL0.
    void settle_clk() {
        top->osc_ce = 0; top->p0_i = pin[0]; top->p1_i = pin[1]; top->p2_i = pin[2]; top->p3_i = pin[3];
        top->x_ack = 0; top->rom_d = rom_d_reg; rom_d_reg = rom[top->rom_a];
        top->eval();
        top->clk = 1; top->eval(); top->clk = 0; top->eval();
        RT(st) = S_POLL0;                              // back to the start of the gap (syncs can be repeated)
    }

    // randomise the reference (every field in the range the hardware can hold) and mirror it into the RTL
    void randomise_state(bool allow_irq, bool force_irq = false) {
        R->m_pc = (uint16_t)rnd();
        R->m_ppc = (uint16_t)rnd();
        R->m_acc = r8(); R->m_b = r8(); R->m_sp = r8(); R->m_dptr = (uint16_t)rnd();
        R->m_psw = (r8() & 0xfe) | (__builtin_parity(R->m_acc) & 1);
        R->m_p0 = r8(); R->m_p1 = r8(); R->m_p2 = r8(); R->m_p3 = r8();
        ref_p3o = r8();
        R->m_tcon = r8(); R->m_tmod = r8(); R->m_tl0 = r8(); R->m_th0 = r8(); R->m_tl1 = r8(); R->m_th1 = r8();
        if (rn(3) == 0) { R->m_tl0 = 0xff; } if (rn(3) == 0) { R->m_tl1 = 0xff; }
        if (rn(4) == 0) { R->m_tcon &= 0x0f; }                      // quiet timers sometimes
        R->m_scon = r8(); R->m_sbuf = r8(); R->m_pcon = r8();
        R->m_ie = r8(); if (!allow_irq || rn(16)) R->m_ie &= 0x7f;
        if (force_irq) { R->m_ie |= 0x80; if (rn(2)) R->m_ie |= 0x1f; }
        R->m_ip = r8();
        R->update_irq_prio();
        R->m_t0_cnt = rn(4); R->m_t1_cnt = rn(4);
        R->m_uart.data_out = r8(); R->m_uart.data_in = r8(); R->m_uart.txbit = rn(13); R->m_uart.rxbit = rn(13);
        R->m_uart.txd = rn(2); R->m_uart.rxb8 = rn(2); R->m_uart.smod_div = rn(2); R->m_uart.tx_clk = rn(16); R->m_uart.rx_clk = rn(16);
        R->m_irq_active = (rn(4) == 0) ? (uint8_t)(1 + rn(3)) : 0;
        R->m_cur_irq_prio = (R->m_irq_active & 2) ? 1 : (R->m_irq_active & 1) ? 0 : -1;
        R->m_irq_delayed = rn(4) == 0 ? (uint16_t)(rnd() & 0x1f) : 0;
        if (rn(8) == 0) { R->m_last_op = 0x20; R->m_last_bit = rn(2) ? 0xb2 : 0xb3; } else { R->m_last_op = r8(); R->m_last_bit = r8(); if (R->m_last_op == 0x20) R->m_last_op = 0x21; }
        for (int i = 0; i < 128; i++) R->m_internal_ram[i] = r8();
        pin[0] = r8(); pin[1] = r8(); pin[2] = r8(); pin[3] = r8();
        if (rn(2)) pin[3] |= 0x3c;
        R->m_last_line_state = 0;
        for (int L = 0; L < 4; L++) if (!((pin[3] >> (2 + L)) & 1)) R->m_last_line_state |= 1u << L;
        sync_ref_to_rtl();
        slot = 2; slot1 = pin[3];
    }

    // ------------------------------------------------------------------ compare
    std::string why;
    bool chk(const char *name, uint64_t rtl, uint64_t ref) {
        if (rtl == ref) return true;
        char b[160]; snprintf(b, sizeof b, "%s: rtl=%llx ref=%llx", name, (unsigned long long)rtl, (unsigned long long)ref);
        why = b; return false;
    }
#define CMP(n, a, b) if (!chk(n, (a), (b))) return false
    bool compare_state() {
        CMP("pc", RT(pc), R->m_pc);
        CMP("A", RT(acc), R->m_acc); CMP("B", RT(breg), R->m_b); CMP("PSW", psw_rtl(), R->m_psw); CMP("SP", RT(sp), R->m_sp);
        CMP("DPTR", (RT(dph) << 8) | RT(dpl), R->m_dptr);
        for (int i = 0; i < 128; i++) { char n[16]; snprintf(n, sizeof n, "iram[%02x]", i); CMP(n, RT(iram)[i], R->m_internal_ram[i]); }
        CMP("P0", RT(p0), R->m_p0); CMP("P1", RT(p1), R->m_p1); CMP("P2", RT(p2), R->m_p2); CMP("P3", RT(p3), R->m_p3);
        CMP("P3out", RT(p3_o), ref_p3o);
        CMP("TCON", RT(tcon), R->m_tcon); CMP("TMOD", RT(tmod), R->m_tmod);
        CMP("TL0", RT(tl0), R->m_tl0); CMP("TH0", RT(th0), R->m_th0); CMP("TL1", RT(tl1), R->m_tl1); CMP("TH1", RT(th1), R->m_th1);
        CMP("SCON", RT(scon), R->m_scon); CMP("SBUF", RT(sbuf), R->m_sbuf); CMP("IE", RT(ie), R->m_ie); CMP("IP", RT(ip), R->m_ip);
        CMP("PCON", RT(pcon), R->m_pcon);
        CMP("u_dout", RT(u_dout), R->m_uart.data_out); CMP("u_din", RT(u_din), R->m_uart.data_in);
        CMP("u_txbit", RT(u_txbit), R->m_uart.txbit); CMP("u_rxbit", RT(u_rxbit), R->m_uart.rxbit);
        CMP("u_txd", RT(u_txd), R->m_uart.txd); CMP("u_rxb8", RT(u_rxb8), R->m_uart.rxb8); CMP("u_smod", RT(u_smod), R->m_uart.smod_div);
        CMP("u_txclk", RT(u_txclk), R->m_uart.tx_clk); CMP("u_rxclk", RT(u_rxclk), R->m_uart.rx_clk);
        CMP("irq_active", RT(act), R->m_irq_active); CMP("irq_delayed", RT(delayed), R->m_irq_delayed & 0x1f);
        CMP("t0_cnt", RT(t0_cnt), (uint64_t)R->m_t0_cnt); CMP("t1_cnt", RT(t1_cnt), (uint64_t)R->m_t1_cnt);
        CMP("lines", (RT(ls_t1) << 3) | (RT(ls_t0) << 2) | (RT(ls_i1) << 1) | RT(ls_i0), R->m_last_line_state & 0xf);
        bool jb0 = (R->m_last_op == 0x20 && R->m_last_bit == 0xb2), jb1 = (R->m_last_op == 0x20 && R->m_last_bit == 0xb3);
        CMP("lastjb0", RT(lastjb0), jb0); CMP("lastjb1", RT(lastjb1), jb1);
        if (jb0 || jb1) CMP("jbfall", RT(jbfall), (uint16_t)(R->m_ppc + 3));
        CMP("cycles", ticks, (uint64_t)R->cyc_now());
        return true;
    }
    bool compare_events() {
        if (ev_rtl.size() != R->events.size()) {
            char b[160]; snprintf(b, sizeof b, "event count: rtl=%zu ref=%zu", ev_rtl.size(), R->events.size()); why = b; return false;
        }
        for (size_t i = 0; i < ev_rtl.size(); i++) {
            const mcs51_event &a = ev_rtl[i], &b = R->events[i];
            if (a.type != b.type || a.a != b.a || a.d != b.d || a.cyc != b.cyc) {
                char s[200]; snprintf(s, sizeof s, "event %zu: rtl type=%d a=%x d=%02x cyc=%llu  ref type=%d a=%x d=%02x cyc=%llu", i,
                                      a.type, a.a, a.d, (unsigned long long)a.cyc, b.type, b.a, b.d, (unsigned long long)b.cyc);
                why = s; return false;
            }
        }
        return true;
    }

    void fail(const char *ctx) {
        mismatches++;
        printf("MISMATCH (%s) after step %llu: %s\n", ctx, (unsigned long long)steps, why.c_str());
        printf("  last instructions (oldest first):\n");
        for (int i = 0; i < 16; i++) { const Hist &h = hist[(hh + i) & 15]; printf("    pc=%04x  %02x %02x %02x\n", h.pc, h.op, h.b1, h.b2); }
        printf("  pre-step: tcon=%02x ie=%02x ls=%x pin3(before)=%02x slot1=%02x acts=%d%d%d%d -> pin3=%02x\n", pre_tcon, pre_ie, pre_ls, pre_pin3, pre_slot1, pre_acts[0], pre_acts[1], pre_acts[2], pre_acts[3], pin[3]);
        printf("  pre-step timers: tmod=%02x tl0=%02x th0=%02x tl1=%02x th1=%02x t0cnt=%d\n", pre_tmod, pre_tl0, pre_th0, pre_tl1, pre_th1, pre_t0c);
        printf("  post: rtl t0_cnt=%d t1_cnt=%d tcon=%02x ls=%d%d%d%d | ref t0_cnt=%d t1_cnt=%d tcon=%02x\n", RT(t0_cnt), RT(t1_cnt), RT(tcon), RT(ls_t1), RT(ls_t0), RT(ls_i1), RT(ls_i0), R->m_t0_cnt, R->m_t1_cnt, R->m_tcon);
        printf("  events rtl=%zu ref=%zu\n", ev_rtl.size(), R->events.size());
        for (auto &e : ev_rtl) printf("   rtl ev t=%d a=%x d=%02x c=%llu\n", e.type, e.a, e.d, (unsigned long long)e.cyc);
        for (auto &e : R->events) printf("   ref ev t=%d a=%x d=%02x c=%llu\n", e.type, e.a, e.d, (unsigned long long)e.cyc);
        exit(1);
    }

    // ------------------------------------------------------------------ external actions
    void set_line(int L, bool asserted) {      // L = MAME line number 0..3 (INT0 INT1 T0 T1)
        bool cur = !((pin[3] >> (2 + L)) & 1);
        if (cur == asserted) return;
        act[L] = asserted ? 1 : 2;
    }
    void pulse_line(int L) { bool cur = !((pin[3] >> (2 + L)) & 1); if (!cur) act[L] = 3; }

    void apply_actions() {
        uint8_t nw = pin[3]; slot1 = pin[3];
        for (int k = 0; k < 4; k++) {
            int L = LINE_ORDER[k]; uint8_t m = 1u << (2 + L);
            switch (act[L]) {
            case 1: nw &= ~m; slot1 &= ~m; R->set_line(L, ASSERT_LINE); n_edges++; break;
            case 2: nw |= m;  slot1 |= m;  R->set_line(L, CLEAR_LINE); n_edges++; break;
            case 3: slot1 &= ~m; R->set_line(L, ASSERT_LINE); R->set_line(L, CLEAR_LINE); n_pulses++; break;
            default: break;
            }
            act[L] = 0;
        }
        pin[3] = nw;
        slot = 0;
    }

    void random_actions(int tog_pct, int pulse_pct) {
        for (int L = 0; L < 4; L++) {
            int r = rn(100);
            bool cur = !((pin[3] >> (2 + L)) & 1);
            if (r < tog_pct) act[L] = cur ? 2 : 1;
            else if (r < tog_pct + pulse_pct && !cur) act[L] = 3;
        }
        if (rn(8) == 0) pin[3] ^= (rn(2) ? 0x01 : 0x02);
        if (rn(6) == 0) pin[3] ^= (rn(2) ? 0x40 : 0x80);
        if (rn(5) == 0) pin[0] = r8();
        if (rn(5) == 0) pin[1] = r8();
        if (rn(5) == 0) pin[2] = r8();
        if (rn(3) == 0) { pin[3] = (pin[3] & 0x3c) | (r8() & 0xc3); }       // RXD, P3.1, P3.6, P3.7 change freely (lines not touched)
    }

    // ------------------------------------------------------------------ one step
    void step_once(bool check = true) {
        verbose = (vstep && steps + 1 == vstep);
        pre_tcon = R->m_tcon; pre_ie = R->m_ie; pre_tmod = R->m_tmod; pre_tl0 = R->m_tl0; pre_th0 = R->m_th0; pre_tl1 = R->m_tl1; pre_th1 = R->m_th1; pre_t0c = R->m_t0_cnt; pre_ls = R->m_last_line_state; pre_pin3 = pin[3]; for (int i = 0; i < 4; i++) pre_acts[i] = act[i];
        apply_actions();
        pre_slot1 = slot1;
        R->events.clear(); ev_rtl.clear();
        uint16_t pc0 = R->m_pc;
        long long c0 = R->m_icount;
        R->step();
        long long cyc_step = c0 - R->m_icount;
        uint8_t op = R->m_last_op;
        hist[hh] = {pc0, op, rom[(pc0 + 1) & 0xffff], rom[(pc0 + 2) & 0xffff]}; hh = (hh + 1) & 15;
        // run the RTL to its next retire
        int guard = 0;
        do { clk(); if (++guard > 200000) { why = "RTL did not retire (hang)"; fail("hang"); } } while (RT(st) != S_POLL0);
        steps++;
        cov[op]++;
        if (cyc_step - (long long)(CYC(op)) == 2) irq_entries++;
        if (R->m_irq_active == 3) n_nest++;
        for (auto &e : R->events) { if (e.type == EV_PORT_W) n_portw++; else n_movx++; }
        if (check) {
            if (!compare_state()) fail("state");
            if (!compare_events()) fail("events");
        }
    }
    static int CYC(uint8_t op) { return mcs51_cpu_device::mcs51_cycles[op]; }

    // ------------------------------------------------------------------ program helpers
    void fill_rom_random(int sfr_bias) {
        static const uint8_t sfrs[] = {0x80,0x81,0x82,0x83,0x87,0x88,0x89,0x8a,0x8b,0x8c,0x8d,0x90,0x98,0x99,0xa0,0xa8,0xb0,0xb8,0xd0,0xe0,0xf0,
                                       0x8e,0x84,0xc0,0xc8,0xd8,0xe8,0xf8,0x99,0x88,0xa8,0xaf,0xb2,0xb3,0x8c,0x8e,0xa9,0xb9,0xaa,0xac};
        for (int i = 0; i < 65536; i++) {
            if ((int)rn(100) < sfr_bias) rom[i] = sfrs[rn(sizeof sfrs)];
            else rom[i] = r8();
        }
    }
    void load(uint16_t at, const std::vector<uint8_t> &v) { for (size_t i = 0; i < v.size(); i++) rom[(at + i) & 0xffff] = v[i]; }

    void print_cov() { printf("COV"); for (int i = 0; i < 256; i++) printf(" %llu", (unsigned long long)cov[i]); printf("\n"); }
    void print_stats(const char *what) {
        printf("%s: steps=%llu mismatches=%llu irq_entries=%llu nested_steps=%llu movx_events=%llu port_events=%llu line_edges=%llu pulses=%llu\n",
               what, (unsigned long long)steps, (unsigned long long)mismatches, (unsigned long long)irq_entries, (unsigned long long)n_nest,
               (unsigned long long)n_movx, (unsigned long long)n_portw, (unsigned long long)n_edges, (unsigned long long)n_pulses);
    }
};

// =====================================================================================================================
// directed tests
// =====================================================================================================================
static void expect(bool c, const char *msg) { if (!c) { printf("DIRECTED CHECK FAILED: %s\n", msg); exit(1); } }

static void directed(Bench &B) {
    // ---- 1. @Ri write above 0x7F (a known bug in other 8051 cores): a start-up RAM clear must not touch SP / ports / IE ----
    {
        B.fill_rom_random(0); memset(B.rom, 0, 0x100);
        B.load(0, {0x75,0x81,0x40,                    // mov sp,#40h
                   0x78,0x00,                         // mov r0,#0
                   0x76,0x00,                         // L: mov @r0,#0
                   0xd8,0xfc,                         // djnz r0,L        (r0 = 0 -> ff .. 01: writes 80-ff, then 7f-01)
                   0x75,0x90,0xa5,                    // mov p1,#a5h
                   0x79,0x90,                         // mov r1,#90h
                   0x77,0x55,                         // mov @r1,#55h     (dropped)
                   0xe7,                              // mov a,@r1        (reads 0)
                   0x74,0x77, 0xc6,                   // mov a,#77h / xch a,@r0 (r0 = 0)
                   0x75,0xa8,0x00,                    // mov ie,#0
                   0x80,0xfe});                       // sjmp $
        B.reset_both(); B.sync_ref_to_rtl();
        for (int i = 0; i < 700; i++) B.step_once();
        expect(RT_SP(B) == 0x40, "SP clobbered by @Ri write above 0x7F");
        expect(B.R->m_sp == 0x40, "ref SP");
        expect(B.R->m_p1 == 0xa5, "P1");
        printf("directed 1 (@Ri 80-FF writes): ok, SP=%02x P1=%02x\n", B.R->m_sp, B.R->m_p1);
    }
    // ---- 2. T0 as a counter clocked by external pulses (System 1: Z80 INTACK) ----
    {
        memset(B.rom, 0, 0x100);
        B.load(0, {0x75,0x89,0x05,                    // tmod = 05h : T0 counter, 16 bit
                   0x75,0x8a,0x00, 0x75,0x8c,0x00,    // tl0 = th0 = 0
                   0xd2,0x8c,                         // setb tr0
                   0x80,0xfe});                       // sjmp $
        B.reset_both(); B.sync_ref_to_rtl();
        int pulses = 0;
        for (int i = 0; i < 700; i++) {
            if (i > 20 && i % 5 == 0 && pulses < 100) { B.pulse_line(2); pulses++; }
            B.step_once();
        }
        expect(B.R->m_tl0 == 100 && RT_TL0(B) == 100, "T0 counter did not count the 100 pulses");
        printf("directed 2 (T0 counter, INTACK pulses): ok, TL0=%d after %d pulses\n", B.R->m_tl0, pulses);
        // same with mode 2 auto-reload (TH0 = 0xf0): counts 16 pulses per overflow
        memset(B.rom, 0, 0x100);
        B.load(0, {0x75,0x89,0x06, 0x75,0x8a,0x00, 0x75,0x8c,0xf0, 0xd2,0x8c, 0x80,0xfe});
        B.reset_both(); B.sync_ref_to_rtl();
        pulses = 0;
        for (int i = 0; i < 700; i++) { if (i > 20 && i % 4 == 0 && pulses < 70) { B.pulse_line(2); pulses++; } B.step_once(); }
        printf("directed 2b (T0 counter mode 2): ok, TL0=%02x TF0=%d\n", B.R->m_tl0, (B.R->m_tcon >> 5) & 1);
    }
    // ---- 3. interrupt priority and nesting with RETI ----
    {
        B.fill_rom_random(0); memset(B.rom, 0, 0x100);
        B.load(0x0000, {0x02,0x00,0x40});                         // ljmp main
        B.load(0x0003, {0x05,0x30, 0x7e,0x30, 0xde,0xfe, 0x32});  // int0 (low): inc 30h ; mov r6,#30h ; djnz r6,$ ; reti
        B.load(0x0013, {0x05,0x31, 0x7d,0x08, 0xdd,0xfe, 0x32});  // int1 (high): inc 31h ; mov r5,#8 ; djnz r5,$ ; reti
        B.load(0x0040, {0x75,0x81,0x60,                           // sp
                        0x75,0x88,0x05,                           // tcon: it0 = it1 = 1 (edge)
                        0x75,0xb8,0x04,                           // ip: int1 high priority
                        0x75,0xa8,0x85,                           // ie: ea, ex1, ex0
                        0x04, 0x80,0xfd});                        // loop: inc a ; sjmp loop
        B.reset_both(); B.sync_ref_to_rtl();
        for (int i = 0; i < 4000; i++) {
            if (i % 97 == 40) B.pulse_line(0);                    // int0
            if (i % 97 == 45) B.pulse_line(1);                    // int1 while int0 is still running -> must nest
            if (i % 211 == 100) { B.pulse_line(1); B.pulse_line(0); }
            B.step_once();
        }
        printf("directed 3 (priority / nesting): int0 entries=%d int1 entries=%d nested_steps=%llu\n", B.R->m_internal_ram[0x30],
               B.R->m_internal_ram[0x31], (unsigned long long)B.n_nest);
        expect(B.R->m_internal_ram[0x30] > 10 && B.R->m_internal_ram[0x31] > 10, "no interrupts taken");
        expect(B.n_nest > 0, "no nesting happened");
        // low priority must not preempt a high priority ISR: ip = 0x01 (int0 high), int1 low, int1 pulsed inside int0's ISR
        B.load(0x0040, {0x75,0x81,0x60, 0x75,0x88,0x05, 0x75,0xb8,0x01, 0x75,0xa8,0x85, 0x04, 0x80,0xfd});
        B.reset_both(); B.sync_ref_to_rtl();
        uint64_t nest0 = B.n_nest;
        for (int i = 0; i < 3000; i++) { if (i % 97 == 40) B.pulse_line(0); if (i % 97 == 42) B.pulse_line(1); B.step_once(); }
        expect(B.n_nest == nest0, "a low priority interrupt preempted a high priority ISR");
        printf("directed 3b (no preemption by same / lower level): ok, int0=%d int1=%d\n", B.R->m_internal_ram[0x30], B.R->m_internal_ram[0x31]);
    }
    // ---- 4. MOVX with long wait states (and the P2:Ri form), event addresses / data / cycles compared ----
    {
        B.fill_rom_random(0); memset(B.rom, 0, 0x100);
        B.load(0, {0x90,0x12,0x34,                    // mov dptr,#1234h
                   0x74,0x5a,                         // mov a,#5ah
                   0xf0,                              // movx @dptr,a
                   0xe0,                              // movx a,@dptr
                   0xa3,                              // inc dptr
                   0x75,0xa0,0x56,                    // mov p2,#56h
                   0x78,0x78,                         // mov r0,#78h
                   0xf2,                              // movx @r0,a
                   0xe2,                              // movx a,@r0
                   0x04, 0xd8,0xf9,                   // inc a ; djnz r0,.. (loops over the movx pair)
                   0x80,0xe8});                       // sjmp start
        for (int xm = 0; xm < 3; xm++) {
            B.xw_mode = xm; B.reset_both(); B.sync_ref_to_rtl();
            uint64_t m0 = B.n_movx;
            for (int i = 0; i < 1500; i++) B.step_once();
            printf("directed 4 (MOVX, wait mode %d): ok, %llu MOVX events\n", xm, (unsigned long long)(B.n_movx - m0));
        }
        B.xw_mode = 0;
    }
    // ---- 6. MAME's "JB INTx polling latency" hack: an INT0 / INT1 taken right after a JB on that pin returns to the JB's
    //         fall-through address (ppc + 3), not to the JB target ----
    for (int which = 0; which < 2; which++) {
        B.fill_rom_random(0); memset(B.rom, 0, 0x100);
        uint8_t bit = which ? 0xb3 : 0xb2;
        B.load(0x0000, {0x02,0x00,0x40});
        B.load(0x0003, {0x05,0x30, 0x32});
        B.load(0x0013, {0x05,0x31, 0x32});
        B.load(0x0040, {0x75,0x88,0x05, 0x75,0xa8,(uint8_t)(which ? 0x84 : 0x81),
                        0x20,bit,0xfd,                          // L: jb p3.2 / p3.3, L
                        0x05,0x40,                              // inc 40h  (only reached through the hack)
                        0x80,0xfe});
        B.reset_both(); memset(B.R->m_internal_ram, 0, 128); B.sync_ref_to_rtl();
        for (int i = 0; i < 60; i++) { if (i == 30) B.pulse_line(which); B.step_once(); }
        printf("  jb hack %d: 0x40=%d int-entries(30h,31h)=%d,%d pc=%04x\n", which, B.R->m_internal_ram[0x40], B.R->m_internal_ram[0x30], B.R->m_internal_ram[0x31], B.R->m_pc);
        expect(B.R->m_internal_ram[0x40] == 1, "JB INTx hack: ISR did not return to the JB fall-through");
        printf("directed 6 (JB INT%d latency hack): ok, fall-through taken (0x40=%d)\n", which, B.R->m_internal_ram[0x40]);
    }
    // ---- 5. serial mode 1 transmit (SBUF write, timer 1 baud rate) and receive ----
    {
        memset(B.rom, 0, 0x100);
        B.load(0, {0x75,0x89,0x20,                    // tmod: timer 1 mode 2
                   0x75,0x8d,0xf6, 0x75,0x8b,0xf6,    // th1 = tl1 = f6h
                   0x75,0x98,0x50,                    // scon = 50h: mode 1, ren
                   0xd2,0x8e,                         // setb tr1
                   0x75,0x99,0xa5,                    // mov sbuf,#a5h
                   0x80,0xfe});
        B.reset_both(); B.sync_ref_to_rtl();
        B.pin[3] = 0xff; B.slot1 = 0xff;
        for (int i = 0; i < 6000; i++) { if (i % 40 == 7) B.pin[3] ^= 0x01; B.step_once(); }
        printf("directed 5 (serial mode 1): ok, SCON=%02x SBUF=%02x\n", B.R->m_scon, B.R->m_sbuf);
    }
}

// =====================================================================================================================
int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    if (argc < 2) { fprintf(stderr, "usage: directed <seed> | ops <lo> <hi> <per_op> <seed> | rand <steps> <seed>   [P=n] [XW=n]\n"); return 2; }
    Bench B;
    std::string mode = argv[1];
    for (int i = 2; i < argc; i++) {
        if (!strncmp(argv[i], "P=", 2)) B.P = atoi(argv[i] + 2);
        if (!strncmp(argv[i], "XW=", 3)) B.xw_mode = atoi(argv[i] + 3);
        if (!strncmp(argv[i], "V=", 2)) B.vstep = atoll(argv[i] + 2);
    }
    if (mode == "directed") {
        B.rng ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull; B.xseed = B.rnd();
        for (int p : {1, 2, 5}) { B.P = p; directed(B); }
        B.print_stats("directed");
        B.print_cov();
        printf("PASS directed\n");
        return 0;
    }
    if (mode == "ops") {
        int lo = atoi(argv[2]), hi = atoi(argv[3]); long per = atol(argv[4]);
        B.rng ^= (uint64_t)atoll(argv[5]) * 0x9E3779B97F4A7C15ull; B.xseed = B.rnd();
        static const uint8_t sfrs[] = {0x80,0x81,0x82,0x83,0x87,0x88,0x89,0x8a,0x8b,0x8c,0x8d,0x90,0x98,0x99,0xa0,0xa8,0xb0,0xb8,0xd0,0xe0,0xf0,
                                       0x8e,0x84,0xc0,0xc8,0xd8,0xe8,0xf8,0xaf,0xb2,0xb3,0xa9,0xb9};
        B.fill_rom_random(10);
        B.reset_both();
        for (int op = lo; op <= hi; op++) {
            for (long n = 0; n < per; n++) {
                if ((n & 255) == 0) { B.P = 1 + B.rn(4); B.xw_mode = B.rn(3); }
                B.randomise_state(true);
                uint16_t pc = B.R->m_pc;
                uint8_t b1 = (B.rn(100) < 55) ? sfrs[B.rn(sizeof sfrs)] : B.r8();
                uint8_t b2 = (B.rn(100) < 25) ? sfrs[B.rn(sizeof sfrs)] : B.r8();
                B.rom[pc] = op; B.rom[(pc + 1) & 0xffff] = b1; B.rom[(pc + 2) & 0xffff] = b2;
                if (B.rn(5) == 0) B.random_actions(25, 25);
                B.step_once();
            }
        }
        uint64_t mn = ~0ull; int mnop = -1;
        for (int op = lo; op <= hi; op++) if (B.cov[op] < mn) { mn = B.cov[op]; mnop = op; }
        B.print_stats("ops");
        printf("coverage: executed-opcode count min=%llu (opcode %02x) over opcodes %02x..%02x\n", (unsigned long long)mn, mnop, lo, hi);
        B.print_cov();
        printf("PASS ops %d..%d\n", lo, hi);
        return 0;
    }
    if (mode == "rand") {
        long steps = atol(argv[2]);
        B.rng ^= (uint64_t)atoll(argv[3]) * 0x9E3779B97F4A7C15ull; B.xseed = B.rnd();
        long done = 0;
        while (done < steps) {
            B.P = 1 + B.rn(3); if (B.rn(4) == 0) B.P = 1 + B.rn(12);
            B.xw_mode = B.rn(3);
            B.fill_rom_random(8 + B.rn(30));
            for (int i = 0; i < 4; i++) B.pin[i] = B.r8();
            B.pin[3] |= 0x3c;
            B.reset_both();
            if (B.rn(3)) { B.randomise_state(true, B.rn(10) < 7); B.R->m_pc = B.rn(2) ? 0 : B.R->m_pc; B.sync_ref_to_rtl(); }
            long epoch = 3000 + B.rn(20000);
            int tp = B.rn(40), pp = B.rn(40);
            for (long k = 0; k < epoch && done < steps; k++, done++) {
                if (B.rn(3) == 0) B.random_actions(tp, pp);
                B.step_once();
            }
        }
        B.print_stats("rand");
        uint64_t seen = 0; for (int i = 0; i < 256; i++) if (B.cov[i]) seen++;
        printf("opcodes seen: %llu / 256\n", (unsigned long long)seen);
        B.print_cov();
        printf("PASS rand %ld\n", steps);
        return 0;
    }
    fprintf(stderr, "unknown mode\n");
    return 2;
}
