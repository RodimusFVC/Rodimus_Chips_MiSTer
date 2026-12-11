// tb_m68705.cpp -- lockstep bench: mc68705p3 (Verilator) against MAME's m68705p5_device / m68705p3_device; built with
// -DTB_R3 (and tb_top -GR3=1'b1) against MAME's m68705r3_device (4K map, 8-bit port C, port D, MISC, ACR / ARR)
// (verify/m68705_ref.h, generated from MAME's source).
//
// One "step" = one iteration of MAME's execute_run(): interrupt entry if one is taken, then one instruction, then the
// timer update(s) and the input-line events the device raised on itself.  In the RTL a step runs from one ST_DEC clk to
// the next.  At every ST_DEC the bench compares the whole state (A X CC PC SP, the 112 RAM bytes, port latches / DDRs
// and pins, TDR TCR prescaler divisor source timer-option, PCR, /IRQ latch + line, timer request + line); for every
// step it compares the cycle count (machine-cycle ticks between the two ST_DECs) and the list of bus writes (address,
// data, machine cycle within the step).  /IRQ edges are applied to the RTL at any clk of the step (incl. pulses of one
// clk) and to the reference between its steps, in order: what the RTL sees before an ST_DEC belongs to that step.
//
//   usage: Vtb_top directed <seed> [p3]
//          Vtb_top ops <lo> <hi> <per_op> <seed> [p3]   every opcode lo..hi, random state each execution
//          Vtb_top rand <steps> <seed> [p3]             random programs + random events, resets, reseeds
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include "Vtb_top.h"
#include "Vtb_top__Syms.h"
#include "verilated.h"
#include "m68705_ref.h"

#define RT(n) (top->tb_top__DOT__dut__DOT__##n)

// the part's map: EPROM image size, address mask, MOR, MAME's bootstrap ROM area, vectors, port C mask, I/O operands
#ifdef TB_R3
enum : int { ROMSZ = 0x1000, AMASK = 0xfff, MORA = 0xf38, BS0 = 0xf80, BS1 = 0xff7, VEC = 0xff8, PCM = 0xff, IOOPS = 16 };
#else
enum : int { ROMSZ = 0x800, AMASK = 0x7ff, MORA = 0x784, BS0 = 0x785, BS1 = 0x7f7, VEC = 0x7f8, PCM = 0x0f, IOOPS = 12 };
#endif
enum { ST_RST = 0, ST_WAIT = 1, ST_DEC = 2 };

struct Tog { int at; };

template <class REF>
struct Bench {
    Vtb_top *top;
    std::unique_ptr<REF> R;
    uint64_t rng;
    uint8_t img[ROMSZ];
    uint8_t pa = 0xff, pb = 0xff, pcp = PCM;
    uint8_t pd = 0xff; uint32_t an = 0xffffffffu;   // R3: port D pins, A/D inputs
    bool line = false;                       // /IRQ asserted (bench side)
    // clocking
    int pmin = 3, pmax = 3, ce_cnt = 1; bool ce_pause = false;
    uint64_t nclk = 0;
    // per step (RTL)
    int step_ticks = 0;
    struct W { uint16_t a; uint8_t d; long long c; };
    std::vector<W> wr_rtl;
    int stb_cnt = 0;
    // stimulus profile
    int p_tog = 12, p_pin = 10, p_reset = 0, p_reseed = 0;   // per mille / percent, see plan()
    // statistics
    uint64_t steps = 0, mism = 0, cov[256];
    uint64_t n_irq_ent = 0, n_tim_ent = 0, n_irq_clear_taken = 0, n_both_pending = 0, n_tir_set = 0, n_swi_masked = 0,
             n_toggles = 0, n_pulse1 = 0, n_pulse_step = 0, n_resets = 0, n_reseeds = 0, n_tdesync = 0, n_bil = 0, n_bih = 0,
             n_irq_preempt_swi = 0, n_tog_last = 0, n_tog_first = 0, n_writes = 0, n_stb = 0, n_cleared_masked = 0;
    uint64_t tog_ph[8];                      // toggle at osc phase 0..3, x2: on a ce clk or not
    uint64_t tcount[2][8][4];                // steps where the timer counted: [MOR mode][divisor][source]
    uint64_t thit[2][8];                     // timer zero crossings: [MOR mode][divisor]
    bool verbose = false; uint64_t vstep = getenv("VSTEP") ? strtoull(getenv("VSTEP"), 0, 0) : 0;
    struct Hist { uint16_t pc; uint8_t op; int cyc; };
    Hist hist[12]; int hh = 0;
    const char *mode = "";

    uint64_t rnd() { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
    uint8_t r8() { return (uint8_t)(rnd() >> 24); }
    uint32_t rn(uint32_t n) { return (uint32_t)((rnd() >> 16) % n); }

    explicit Bench(uint64_t seed) : rng(seed * 0x9E3779B97F4A7C15ull + 88172645463325252ull) {
        top = new Vtb_top;
        memset(cov, 0, sizeof cov); memset(tog_ph, 0, sizeof tog_ph); memset(tcount, 0, sizeof tcount); memset(thit, 0, sizeof thit);
        memset(hist, 0, sizeof hist);
        top->clk = 0; top->ce_4m = 0; top->reset = 1; top->irq_n = 1; top->pa_in = 0xff; top->pb_in = 0xff; top->pc_in = PCM; top->pd_in = 0xff; top->an_in = 0xffffffffu;
        top->rom_wr = 0; top->rom_addr = 0; top->rom_data = 0;
        top->eval();
    }

    // ------------------------------------------------------------------ clocking
    int next_period() { return pmin + (pmax > pmin ? (int)rn(pmax - pmin + 1) : 0); }
    void clk() {
        bool ce = false;
        if (!ce_pause) { if (--ce_cnt <= 0) { ce = true; ce_cnt = next_period(); } }
        top->ce_4m = ce;
        top->pa_in = pa; top->pb_in = pb; top->pc_in = pcp; top->pd_in = pd; top->an_in = an; top->irq_n = !line;
        top->eval();
        bool tick = ce && RT(osc_ph) == 3 && !top->reset;
        if (!top->reset && RT(we)) wr_rtl.push_back({(uint16_t)RT(wa), (uint8_t)RT(wd), step_ticks});
        if (verbose) printf("  clk st=%d ce=%d ph=%d tick=%d mc_cnt=%d cyc=%d we=%d wa=%03x wd=%02x PC=%04x op=%02x ent=%d irq_s=%d pend=%d\n",
                            RT(state), ce, RT(osc_ph), tick, RT(mc_cnt), RT(cyc), RT(we), RT(wa), RT(wd), RT(PC), RT(op), RT(ent), RT(irq_s), RT(irq_pend));
        if (tick) step_ticks++;
        top->clk = 1; top->eval();
        if (top->pa_wr_stb) stb_cnt++;
        top->clk = 0; top->eval();
        nclk++;
    }

    // ------------------------------------------------------------------ reference setup
    void ref_callbacks() {
        R->m_port_cb_r[0].f = [this](offs_t, u8) { return (u8)pa; };
        R->m_port_cb_r[1].f = [this](offs_t, u8) { return (u8)pb; };
        R->m_port_cb_r[2].f = [this](offs_t, u8) { return (u8)((~PCM & 0xff) | pcp); };
#ifdef TB_R3
        R->m_port_cb_r[3].f = [this](offs_t, u8) { return (u8)pd; };
        for (int k = 0; k < 4; k++) R->m_portan_cb_r[k].f = [this, k](offs_t, u8) { return (u8)(an >> (8 * k)); };
#endif
    }
    void img_to_ref() {
        u8 *ur = R->user_rom();
        for (int i = 0; i < ROMSZ; i++) ur[i] = img[i];
        auto &bs = R->m_regions["bootstrap"]; bs.assign(BS1 - BS0 + 1, 0);
        for (int i = 0; i <= BS1 - BS0; i++) bs[i] = img[BS0 + i];
    }
    void img_byte(int a, uint8_t v) {                    // EPROM byte (both models)
        a &= AMASK; img[a] = v; RT(eprom)[a] = v; R->user_rom()[a] = v;
        if (a >= BS0 && a <= BS1) R->m_regions["bootstrap"][a - BS0] = v;
    }

    // power-on of both models with the current image, then reset
    void power_on() {
        R.reset(new REF());
        img_to_ref();
        ref_callbacks();
        R->power_up();
        R->device_reset();
        R->m_icount = 0; R->cyc_base = 0;
        line = false;
        for (int i = 0; i < 128; i++) RT(iram)[i] = 0;
        // EPROM image (incl. MOR) through the load port while in reset, as a core loads it: MOR is captured from it
        top->reset = 1;
        for (int i = 0; i < ROMSZ; i++) { top->rom_wr = 1; top->rom_addr = i; top->rom_data = img[i]; clk(); }
        top->rom_wr = 0;
        RT(pa_latch) = 0xff; RT(pb_latch) = 0xff; RT(pc_latch) = PCM;
#ifdef TB_R3
        RT(misc_r) = 0; RT(acr_mux) = 0;
#endif
        RT(tdiv_r) = 7; RT(tsrc_r) = 0; RT(tim_line) = 0;
        RT(irq_s) = 0; RT(irq_s_d) = 0;
        top->reset = 1;
        settle();
        for (int i = 0; i < 4; i++) clk();
        top->reset = 0;
        run_to_dec_plain();
    }

    void run_to_dec_plain() {
        wr_rtl.clear(); step_ticks = 0; stb_cnt = 0;
        int n = 0;
        do { clk(); if (++n > 100000) { printf("FAILED: hang after reset\n"); exit(1); } } while (RT(state) != ST_DEC);
    }

    // ------------------------------------------------------------------ comparison
    int tdiv_rtl() { return (RT(mor) & 0x20) ? (RT(mor) & 7) : RT(tdiv_r); }
    int tsrc_rtl() { return (RT(mor) & 0x20) ? ((RT(mor) >> 3) & 3) : RT(tsrc_r); }

    bool compare_state(const char *where) {
        char buf[4096]; int n = 0;
        auto chk = [&](const char *nm, unsigned a, unsigned b) { if (a != b && n < 3800) n += snprintf(buf + n, sizeof buf - n, " %s rtl=%x ref=%x", nm, a, b); };
        auto &t = R->m_timer;
        chk("A", RT(A), R->m_a); chk("X", RT(X), R->m_x); chk("CC", RT(CC), R->m_cc);
        if (!RT(need_vec)) chk("PC", RT(PC), R->m_pc.w.l);
        chk("S", 0x60 + RT(SP), R->m_s.w.l);
        for (int a = 0x10; a < 0x80; a++) { if (RT(iram)[a] != R->ram()[a - 0x10]) { char nm[16]; snprintf(nm, sizeof nm, "ram%02x", a); chk(nm, RT(iram)[a], R->ram()[a - 0x10]); } }
        chk("latchA", RT(pa_latch), R->m_port_latch[0]); chk("latchB", RT(pb_latch), R->m_port_latch[1]);
        chk("latchC", RT(pc_latch), R->m_port_latch[2] & PCM);
        chk("ddrA", RT(pa_ddr_r), R->m_port_ddr[0]); chk("ddrB", RT(pb_ddr_r), R->m_port_ddr[1]); chk("ddrC", RT(pc_ddr_r), R->m_port_ddr[2] & PCM);
#ifdef TB_R3
        chk("MISC", RT(misc_r), R->m_mr); chk("ACRmux", RT(acr_mux), R->m_acr_mux);
#endif
        chk("pa_out", top->pa_out, (uint8_t)(R->m_port_latch[0] | ~R->m_port_ddr[0])); chk("pa_latch_out", top->pa_latch_out, R->m_port_latch[0]);
        chk("pb_out", top->pb_out, R->m_port_latch[1]); chk("pb_ddr", top->pb_ddr, R->m_port_ddr[1]);
        chk("pc_out", top->pc_out, R->m_port_latch[2] & PCM); chk("pc_ddr", top->pc_ddr, R->m_port_ddr[2] & PCM);
        chk("TDR", RT(tdr), t.m_tdr); chk("TCR", RT(tcr), t.m_tcr); chk("PS", RT(prescale), t.m_prescale);
        chk("div", tdiv_rtl(), t.m_divisor); chk("src", tsrc_rtl(), t.m_source);
        chk("tmode", (RT(mor) >> 5) & 1, (t.m_options & m6805_timer::TIMER_MOR) ? 1 : 0);
        chk("PCR", 0xfc | RT(pcr_r), R->m_pcr);
        chk("irqpend", RT(irq_pend) | (RT(irq_s) & !RT(irq_s_d)), R->m_pending_interrupts & 1);
        chk("irqline", RT(irq_s), R->m_irq_state[0] != CLEAR_LINE);
        chk("timpend", RT(tim_pend), (R->m_pending_interrupts >> 1) & 1);
        chk("timline", RT(tim_line), R->m_irq_state[1] != CLEAR_LINE);
        if (n) {
            mism++;
            printf("MISMATCH (%s) mode=%s step=%llu:%s\n", where, mode, (unsigned long long)steps, buf);
            dump_hist();
            return false;
        }
        return true;
    }
    void dump_hist() {
        printf("  last steps (oldest first):");
        for (int i = 0; i < 12; i++) { Hist &h = hist[(hh + i) % 12]; printf(" [%04x:%02x/%d]", h.pc, h.op, h.cyc); }
        printf("\n  P=%d..%d line=%d tdiv=%d tsrc=%d tcr=%02x tdr=%02x\n", pmin, pmax, line, R->m_timer.m_divisor, R->m_timer.m_source, R->m_timer.m_tcr, R->m_timer.m_tdr);
    }

    // ------------------------------------------------------------------ one step
    std::vector<Tog> plan;
    void make_plan(int est) {
        plan.clear();
        if (override_active) { for (int a : plan_override) plan.push_back({a}); return; }
        if ((int)rn(1000) >= p_tog) return;
        int k = rn(100);
        if (k < 45) plan.push_back({(int)rn(est)});
        else if (k < 75) { int a = rn(est); plan.push_back({a}); plan.push_back({a + 1 + (int)(rn(4) == 0 ? rn(40) : 0)}); }
        else if (k < 85) { plan.push_back({0}); }
        else if (k < 92) { plan.push_back({est - 1 - (int)rn(3)}); }
        else { int a = rn(est); int c = 3 + rn(4); for (int i = 0; i < c; i++) { plan.push_back({a}); a += 1 + rn(6); } }
        for (auto &p : plan) if (p.at < 0) p.at = 0;
        // keep order strictly increasing
        for (size_t i = 1; i < plan.size(); i++) if (plan[i].at <= plan[i - 1].at) plan[i].at = plan[i - 1].at + 1;
    }

    bool step_once() {
        if (!compare_state("step start")) return false;
        if ((int)rn(100) < p_pin) {
#ifdef TB_R3
            int w = rn(5);
#else
            int w = rn(3);
#endif
            if (w == 0) pa = r8(); else if (w == 1) pb = r8(); else if (w == 2) pcp = r8() & PCM;
            else if (w == 3) pd = r8(); else an = (uint32_t)rnd();
        }
        // reference step, with a little bookkeeping for the coverage counters
        uint8_t cc0 = R->m_cc; uint16_t pend0 = R->m_pending_interrupts; bool line0 = R->m_irq_state[0] != CLEAR_LINE;
        uint8_t tcr0 = R->m_timer.m_tcr; int src0 = R->m_timer.m_source, div0 = R->m_timer.m_divisor;
        int tmode = (R->m_timer.m_options & m6805_timer::TIMER_MOR) ? 1 : 0;
        uint16_t pc0 = R->m_pc.w.l;
        uint8_t op_at_pc = R->bus_rd(pc0);
        bool taken = (pend0 & 3) && !(cc0 & 0x08);
        long long c0 = R->cyc_now();
        R->wlog.clear();
        R->step();
        long long cyc = R->cyc_now() - c0;
        cov[R->m_last_ireg]++;
        hist[hh] = {pc0, R->m_last_ireg, (int)cyc}; hh = (hh + 1) % 12;
        if (taken) {
            if (pend0 & 1) { n_irq_ent++; if (!line0) n_irq_clear_taken++; if (pend0 & 2) n_both_pending++; if (op_at_pc == 0x83) n_irq_preempt_swi++; }
            else n_tim_ent++;
        } else if (op_at_pc == 0x83 && (pend0 & 3)) n_swi_masked++;
        if ((cc0 & 0x08) && (pend0 & 1) && !line0) n_cleared_masked++;
        if (R->m_last_ireg == 0x2e || R->m_last_ireg == 0x2f) { if (line0) n_bil++; else n_bih++; }
        if (src0 != m6805_timer::DISABLED) tcount[tmode][div0 & 7][src0 & 3]++;
        if (!(tcr0 & 0x80) && (R->m_timer.m_tcr & 0x80)) { n_tir_set++; thit[tmode][R->m_timer.m_divisor & 7]++; }
        verbose = vstep && steps + 1 == vstep;
        // RTL step with /IRQ events
        int est = (int)cyc * 4 * pmax + 4;
        make_plan(est);
        wr_rtl.clear(); step_ticks = 0; stb_cnt = 0;
        std::vector<bool> applied;
        size_t ti = 0; int n = 0; int limit = ((int)cyc + 3) * 4 * pmax + 64;
        bool any_pulse1 = false;
        int assert_at = (latch_mode && (int)rn(1000) < p_host) ? (int)rn(est) : -1;
        int release_at = -1; size_t wseen = 0;
        while (true) {
            if (latch_mode) {
                if (n == release_at && n == assert_at) assert_at++;        // no zero-width pulses: the host write lands a clk later
                if (n == release_at && line) { line = false; applied.push_back(false); n_toggles++; if (verbose) printf("  release at %d\n", n); }
                if (n == assert_at && !line) { line = true; applied.push_back(true); n_toggles++; n_host++; if (verbose) printf("  assert at %d\n", n); }
            }
            if (ti < plan.size() && plan[ti].at == n) {
                line = !line; applied.push_back(line); ti++; n_toggles++;
                tog_ph[(RT(osc_ph) & 3) * 2 + (ce_cnt == 1 ? 1 : 0)]++;
                if (n == 0) n_tog_first++;
                if (ti >= 2 && plan[ti - 1].at == plan[ti - 2].at + 1) any_pulse1 = true;
            }
            clk(); n++;
            if (latch_mode) for (; wseen < wr_rtl.size(); wseen++) if (wr_rtl[wseen].a == 1) {
                bool rise = (wr_rtl[wseen].d & 2) && !(pb_shadow & 2);
                pb_shadow = wr_rtl[wseen].d;
                if (rise) { release_at = n; n_lrd++; }
            }
            if (RT(state) == ST_DEC) break;
            if (n > limit) { mism++; printf("MISMATCH hang mode=%s step=%llu (no ST_DEC after %d clk, ref cycles %lld)\n", mode, (unsigned long long)steps, n, cyc); dump_hist(); return false; }
        }
        if (ti > 0 && plan[ti - 1].at == n - 1) n_tog_last++;
        if (any_pulse1) n_pulse1++;
        if (applied.size() >= 2) n_pulse_step++;
        for (bool l : applied) R->execute_set_input(M6805_IRQ_LINE, l ? ASSERT_LINE : CLEAR_LINE);
        steps++;
        // cycles and bus writes
        bool ok = true;
        if (step_ticks != cyc) { printf("MISMATCH cycles mode=%s step=%llu rtl=%d ref=%lld op=%02x pc=%04x\n", mode, (unsigned long long)steps, step_ticks, cyc, R->m_last_ireg, pc0); ok = false; }
        size_t nw = std::max(wr_rtl.size(), R->wlog.size());
        for (size_t i = 0; i < nw && ok; i++) {
            bool have_r = i < wr_rtl.size(), have_m = i < R->wlog.size();
            if (!have_r || !have_m || wr_rtl[i].a != R->wlog[i].a || wr_rtl[i].d != R->wlog[i].d || wr_rtl[i].c != R->wlog[i].cyc - c0) {
                printf("MISMATCH write #%zu mode=%s step=%llu rtl=%s ref=%s\n", i, mode, (unsigned long long)steps,
                       have_r ? (std::to_string(wr_rtl[i].a) + "=" + std::to_string(wr_rtl[i].d) + "@" + std::to_string(wr_rtl[i].c)).c_str() : "none",
                       have_m ? (std::to_string(R->wlog[i].a) + "=" + std::to_string(R->wlog[i].d) + "@" + std::to_string(R->wlog[i].cyc - c0)).c_str() : "none");
                ok = false;
            }
        }
        int ref_pa_w = 0; for (auto &w : R->wlog) if (w.a == 0) ref_pa_w++;
        if (ok && stb_cnt != ref_pa_w) { printf("MISMATCH pa_wr_stb mode=%s step=%llu rtl=%d ref=%d\n", mode, (unsigned long long)steps, stb_cnt, ref_pa_w); ok = false; }
        n_writes += R->wlog.size(); n_stb += stb_cnt;
        if (!ok) { mism++; dump_hist(); return false; }
        return true;
    }

    // ------------------------------------------------------------------ reset at a step boundary
    bool do_reset() {
        int rlen = 4 + rn(24);
        std::vector<bool> during;
        top->reset = 1;
        for (int k = 0; k < rlen; k++) {
            if (k <= rlen - 4 && rn(6) == 0) { line = !line; during.push_back(line); n_toggles++; }
            clk();
        }
        top->reset = 0;
        for (bool l : during) R->execute_set_input(M6805_IRQ_LINE, l ? ASSERT_LINE : CLEAR_LINE);
        R->device_reset();
        // run to the first ST_DEC, /IRQ events allowed
        std::vector<bool> after;
        int n = 0;
        wr_rtl.clear(); step_ticks = 0; stb_cnt = 0;
        do {
            if (rn(40) == 0) { line = !line; after.push_back(line); n_toggles++; }
            clk();
            if (++n > 100000) { printf("FAILED: hang after reset\n"); exit(1); }
        } while (RT(state) != ST_DEC);
        for (bool l : after) R->execute_set_input(M6805_IRQ_LINE, l ? ASSERT_LINE : CLEAR_LINE);
        if (R->m_irq_state[1] != CLEAR_LINE) n_tdesync++;
        n_resets++;
        return compare_state("after reset");
    }

    // ------------------------------------------------------------------ random state (both models), at an ST_DEC
    void poke_rtl_from_ref() {
        auto &t = R->m_timer;
        RT(A) = R->m_a; RT(X) = R->m_x; RT(CC) = R->m_cc; RT(PC) = R->m_pc.w.l; RT(SP) = R->m_s.w.l - 0x60;
        RT(state) = ST_DEC; RT(need_vec) = 0; RT(ent) = 0;
        for (int a = 0x10; a < 0x80; a++) RT(iram)[a] = R->ram()[a - 0x10];
        RT(pa_latch) = R->m_port_latch[0]; RT(pb_latch) = R->m_port_latch[1]; RT(pc_latch) = R->m_port_latch[2] & PCM;
        RT(pa_ddr_r) = R->m_port_ddr[0]; RT(pb_ddr_r) = R->m_port_ddr[1]; RT(pc_ddr_r) = R->m_port_ddr[2] & PCM;
#ifdef TB_R3
        RT(misc_r) = R->m_mr; RT(acr_mux) = R->m_acr_mux;
#endif
        RT(tdr) = t.m_tdr; RT(tcr) = t.m_tcr; RT(prescale) = t.m_prescale;
        RT(pcr_r) = R->m_pcr & 3;
        line = R->m_irq_state[0] != CLEAR_LINE;
        RT(irq_s) = line; RT(irq_s_d) = line; RT(irq_pend) = R->m_pending_interrupts & 1;
        RT(tim_pend) = (R->m_pending_interrupts >> 1) & 1; RT(tim_line) = R->m_irq_state[1] != CLEAR_LINE;
        settle();
    }
    // Verilator re-evaluates flop-driven combinational nets only after a clock edge: after poking state, run the
    // model's settle pass so every net matches the poked registers (no clock, nothing in the core moves)
    void settle() { top->pa_in = pa; top->pb_in = pb; top->pc_in = pcp; top->pd_in = pd; top->an_in = an; top->irq_n = !line; Vtb_top::_eval_settle(top->__VlSymsp); top->eval(); }

    void randomise(bool allow_irq, int op = -1) {
        auto &t = R->m_timer;
        R->m_a = r8(); R->m_x = r8();
        R->m_cc = r8() & (rn(4) ? 0x1f : 0xff);
        int pcr = rn(100);
        uint16_t pc;
        if (pcr < 50) pc = 0x080 + rn(MORA - 0x080 - 3);
        else if (pcr < 75) pc = 0x010 + rn(0x6c);
        else if (pcr < 85) pc = BS0 + rn(BS1 - BS0 - 2);
        else if (pcr < 95) pc = (uint16_t)((rnd() & ~AMASK & 0xffff) | (0x080 + rn(AMASK - 0x0ff)));
        else pc = (uint16_t)rnd();
        R->m_pc.w.l = pc;
        R->m_s.w.l = 0x60 + rn(32);
        for (int a = 0; a < 0x70; a++) R->ram()[a] = r8();
        for (int i = 0; i < 3; i++) { R->m_port_latch[i] = r8(); R->m_port_ddr[i] = r8(); }
        R->m_port_latch[2] &= PCM; R->m_port_ddr[2] &= PCM;
        pa = r8(); pb = r8(); pcp = r8() & PCM;
#ifdef TB_R3
        R->m_mr = r8(); R->m_acr_mux = rn(8); pd = r8(); an = (uint32_t)rnd();
#endif
        // timer
        int k = rn(10);
        t.m_tdr = k < 3 ? (uint8_t)rn(4) : r8();
        t.m_tcr = r8() & 0xf7;
        t.m_prescale = rn(128);
        bool mor = rn(4) == 0;
        uint8_t morb = (uint8_t)((rn(2) << 7) | (rn(4) << 4) | rn(8) | (mor ? 0x40 : 0));
        if (mor) { t.set_options(m6805_timer::TIMER_MOR); t.set_divisor(morb & 7); t.set_source(m6805_timer::timer_source((morb >> 4) & 3)); }
        else { t.set_options(m6805_timer::TIMER_PGM); t.set_divisor(rn(8)); t.set_source(m6805_timer::timer_source(rn(4) == 0 ? rn(4) : rn(2))); }
        RT(mor) = ((morb >> 4) & 7) << 3 | (morb & 7);
        if (!mor) { RT(tdiv_r) = t.m_divisor; RT(tsrc_r) = t.m_source; }
        img_byte(MORA, morb);
        int pc2 = rn(3); R->m_pcr = 0xfc | (pc2 == 0 ? 0 : pc2 == 1 ? 2 : 3);
        // interrupt state (valid combinations only: the timer request is never set while its line is clear)
        R->m_irq_state[0] = rn(4) == 0 ? ASSERT_LINE : CLEAR_LINE;
        int tl = rn(8);
        R->m_irq_state[1] = tl < 2 ? ASSERT_LINE : CLEAR_LINE;
        int pend = 0;
        if (allow_irq && rn(10) == 0) pend |= 1;
        if (R->m_irq_state[1] == ASSERT_LINE && (allow_irq || (R->m_cc & 8)) && tl == 0) pend |= 2;
        if (!allow_irq && (pend & 3)) R->m_cc |= 0x08;
        R->m_pending_interrupts = pend;
        if (op >= 0) {
            uint16_t a = pc & AMASK;
            uint8_t b[3] = {(uint8_t)op, 0, 0};
            for (int i = 1; i < 3; i++) {
                int q = rn(100);
                b[i] = q < 25 ? (uint8_t)rn(IOOPS) : q < 70 ? (uint8_t)(0x10 + rn(0x70)) : q < 85 ? (uint8_t)rn(8) : r8();
            }
            for (int i = 0; i < 3; i++) {
                uint16_t x = (a + i) & AMASK;
                if (x >= 0x10 && x < 0x80) R->ram()[x - 0x10] = b[i];
                else if (x >= 0x80) img_byte(x, b[i]);
            }
        }
        poke_rtl_from_ref();
        n_reseeds++;
    }

    // ------------------------------------------------------------------ images
    void random_image(bool code) {
        for (int i = 0; i < ROMSZ; i++) img[i] = r8();
        if (code) {
            // weighted instruction stream: plenty of CLI / RTI / TCR, TDR and port accesses, short branches
            int a = 0x80;
            while (a < VEC) {
                int q = rn(100); uint8_t op;
                if (q < 6) op = 0x9a; else if (q < 9) op = 0x80; else if (q < 11) op = 0x9b; else if (q < 13) op = 0x83;
                else op = r8();
                img[a++] = op;
                if (a < VEC) { int z = rn(100); img[a] = z < 30 ? (uint8_t)rn(IOOPS) : z < 75 ? (uint8_t)(0x10 + rn(0x70)) : r8(); }
                if (a + 1 < VEC && rn(3) == 0) img[a + 1] = r8();
                if ((op & 0xf0) == 0x20 || (op & 0xf0) == 0x00) { if (a + 1 < VEC) img[a + ((op & 0xf0) == 0x00 ? 1 : 0)] = (uint8_t)(rn(32) - 16); }
                a += (op >= 0xc0 && op < 0xe0) ? 2 : (op >= 0xa0 || op < 0x40 || (op >= 0x60 && op < 0x70)) ? 1 : 0;
            }
        }
        // vectors into the EPROM, sometimes with high PC bits set
        for (int v = 0; v < 4; v++) {
            uint16_t t = 0x080 + rn(AMASK - 0x0ff);
            if (rn(10) == 0) t |= (uint16_t)(rnd() & ~AMASK & 0xffff);
            img[VEC + 2 * v] = t >> 8; img[VEC + 1 + 2 * v] = t & 0xff;
        }
        uint8_t mor = r8() & 0xf7;
        if (rn(3)) mor &= ~0x40;
        img[MORA] = mor;
    }

    void stats(bool print_cov) {
        printf("steps=%llu mismatches=%llu irq_entries=%llu timer_entries=%llu irq_taken_line_clear=%llu both_pending=%llu tir_sets=%llu "
               "toggles=%llu pulse1clk_steps=%llu multi_toggle_steps=%llu resets=%llu reseeds=%llu writes=%llu pa_strobes=%llu clk=%llu\n",
               (unsigned long long)steps, (unsigned long long)mism, (unsigned long long)n_irq_ent, (unsigned long long)n_tim_ent,
               (unsigned long long)n_irq_clear_taken, (unsigned long long)n_both_pending, (unsigned long long)n_tir_set,
               (unsigned long long)n_toggles, (unsigned long long)n_pulse1, (unsigned long long)n_pulse_step, (unsigned long long)n_resets,
               (unsigned long long)n_reseeds, (unsigned long long)n_writes, (unsigned long long)n_stb, (unsigned long long)nclk);
        printf("EXTRA swi_with_masked_pending=%llu irq_preempts_swi=%llu bil=%llu bih=%llu tog_first_clk=%llu tog_last_clk=%llu timer_line_kept_over_reset=%llu masked_cleared_pending=%llu\n",
               (unsigned long long)n_swi_masked, (unsigned long long)n_irq_preempt_swi, (unsigned long long)n_bil, (unsigned long long)n_bih,
               (unsigned long long)n_tog_first, (unsigned long long)n_tog_last, (unsigned long long)n_tdesync, (unsigned long long)n_cleared_masked);
        printf("TOGPH"); for (int i = 0; i < 8; i++) printf(" %llu", (unsigned long long)tog_ph[i]); printf("\n");
        printf("TCOUNT"); for (int m = 0; m < 2; m++) for (int d = 0; d < 8; d++) for (int s = 0; s < 4; s++) printf(" %llu", (unsigned long long)tcount[m][d][s]); printf("\n");
        printf("THIT"); for (int m = 0; m < 2; m++) for (int d = 0; d < 8; d++) printf(" %llu", (unsigned long long)thit[m][d]); printf("\n");
        if (print_cov) { printf("COV"); for (int i = 0; i < 256; i++) printf(" %llu", (unsigned long long)cov[i]); printf("\n"); }
        uint64_t mn = ~0ull; for (int i = 0; i < 256; i++) mn = std::min(mn, cov[i]);
        printf("coverage: executed-opcode count min=%llu\n", (unsigned long long)mn);
    }

    void pick_clock() {
        int k = rn(10);
        if (k < 4) { pmin = pmax = 3; } else if (k < 6) { pmin = pmax = 3 + rn(14); } else if (k < 8) { pmin = 3; pmax = 3 + rn(6); }
        else { pmin = pmax = 16; }
    }

    // ------------------------------------------------------------------ modes
    int run_rand(uint64_t nsteps) {
        mode = "rand";
        uint64_t done = 0;
        while (done < nsteps) {
            pick_clock();
            random_image(true);
            p_tog = rn(3) == 0 ? 300 : rn(2) ? 60 : 10;
            p_pin = 5;
            power_on();
            uint64_t prog = 20000 + rn(80000);
            for (uint64_t i = 0; i < prog && done < nsteps; i++, done++) {
                int q = rn(100000);
                if (q < 8) { if (!do_reset()) return 1; }
                else if (q < 40) randomise(rn(2) == 0);
                if (!step_once()) return 1;
            }
        }
        return 0;
    }

    int run_ops(int lo, int hi, int per) {
        mode = "ops";
        random_image(false);
        pick_clock();
        power_on();
        p_tog = 40; p_pin = 0;
        for (int op = lo; op <= hi; op++)
            for (int i = 0; i < per; i++) {
                if ((i & 1023) == 0) pick_clock();
                randomise(rn(20) == 0, op);
                if (!step_once()) return 1;
            }
        return 0;
    }

    // assembler helper for the directed programs
    int asm_at = 0x100;
    void emit(std::initializer_list<int> b) { for (int x : b) img[asm_at++ & AMASK] = (uint8_t)x; }
    void vectors(int rst, int irq, int tim, int swi) {
        img[VEC + 6] = rst >> 8; img[VEC + 7] = rst; img[VEC + 2] = irq >> 8; img[VEC + 3] = irq;
        img[VEC + 0] = tim >> 8; img[VEC + 1] = tim; img[VEC + 4] = swi >> 8; img[VEC + 5] = swi;
    }

    int run_directed() {
        mode = "directed";
        // D1: every timer configuration: MOR option x prescaler x source x mask, TDR 1 / 2 / $80 / $FF / 0,
        //     handler clears TIR (TCR write with bit 7 = 0) and returns; main loop polls TDR / TCR and does CLI / SEI
        for (int mor = 0; mor < 2; mor++)
            for (int div = 0; div < 8; div++)
                for (int src = 0; src < 4; src++)
                    for (int tim = 0; tim < 2; tim++) {
                        memset(img, 0x9d, sizeof img);
                        uint8_t tcr = (uint8_t)((tim << 6) | (src << 4) | div | (rn(2) ? 0x08 : 0));
                        uint8_t tdr = (uint8_t)("\x01\x02\x80\xff\x00"[rn(5)]);
                        img[MORA] = mor ? (uint8_t)(0x40 | (src << 4) | div) : 0x00;
                        asm_at = 0x100;
                        emit({0xa6, tdr, 0xb7, 0x08, 0xa6, tcr, 0xb7, 0x09, 0x9a});           // LDA #tdr STA TDR LDA #tcr STA TCR CLI
                        emit({0xb6, 0x08, 0xb6, 0x09, 0x9d, 0x9b, 0x9d, 0x9a, 0x20, 0xf6});    // loop: LDA TDR LDA TCR NOP SEI NOP CLI BRA loop
                        asm_at = 0x300;
                        emit({0xb6, 0x09, 0xa4, 0x7f, 0xb7, 0x09, 0xa6, tdr, 0xb7, 0x08, 0x80}); // LDA TCR AND #$7F STA TCR LDA #tdr STA TDR RTI
                        vectors(0x100, 0x200, 0x300, 0x400);
                        asm_at = 0x200; emit({0x80});
                        pmin = pmax = 3 + rn(3);
                        p_tog = 0; p_pin = 0;
                        power_on();
                        for (int i = 0; i < 6000; i++) if (!step_once()) return 1;
                    }
        // D2: /IRQ at every clk of a step and released at every later clk (cleared-before-taken incl.): main loop with
        //     SEI / CLI windows and BIL / BIH polls, handler with a BIL and RTI
        memset(img, 0x9d, sizeof img);
        asm_at = 0x100;
        // CLI NOP BIL +1 INCX BIH +1 INCA SEI NOP x4 CLI BRA loop: the branch outcomes show in A / X
        emit({0x9a, 0x9d, 0x2e, 0x01, 0x5c, 0x2f, 0x01, 0x4c, 0x9b, 0x9d, 0x9d, 0x9d, 0x9d, 0x9a, 0x20, 0xf0});
        asm_at = 0x200; emit({0x2e, 0x01, 0x4c, 0x5c, 0x80});                 // handler: BIL +1 INCA INCX RTI
        vectors(0x100, 0x200, 0x300, 0x400);
        img[MORA] = 0;
        for (int P = 3; P <= 6; P++) {
            pmin = pmax = P; p_tog = 0; p_pin = 0;
            power_on();
            for (int a = 0; a < 4 * 11 * P; a++)
                for (int b = a + 1; b < a + 4 * 11 * P; b += 1 + (b - a) / 6) {
                    // one step with exactly the two toggles at clk a and b (if they fall inside the step)
                    plan_override = {a, b};
                    if (!step_with_override()) return 1;
                    if (line) { plan_override = {0}; if (!step_with_override()) return 1; }
                    for (int k = rn(3); k > 0; k--) if (!step_once()) return 1;
                }
        }
        // D4: Taito SJ shape: TCR $07 (prescaler 128, timer interrupt on), TDR $80 reloaded by the timer handler, /IRQ in
        //     LATCH mode (host write asserts, 68LRD = PB1 rising releases); the main loop takes the 68LRD path under SEI
        //     (request read before it is taken) as well as the interrupt path
        memset(img, 0x9d, sizeof img);
        asm_at = 0x100;
        emit({0xa6, 0xff, 0xb7, 0x05, 0xb7, 0x01, 0xa6, 0x80, 0xb7, 0x08, 0xa6, 0x07, 0xb7, 0x09, 0x9a});
        emit({0x9d, 0x9d, 0x9b, 0x2e, 0x03, 0x9a, 0x20, 0xf8});                  // loop: NOP NOP SEI BIL lrd CLI BRA loop
        emit({0x13, 0x01, 0x12, 0x01, 0x9a, 0x20, 0xf1});                        // lrd: BCLR 1,PB BSET 1,PB CLI BRA loop
        asm_at = 0x200; emit({0x13, 0x01, 0x12, 0x01, 0x3c, 0x40, 0x80});        // /IRQ: 68LRD, INC $40, RTI
        asm_at = 0x300; emit({0xa6, 0x07, 0xb7, 0x09, 0xa6, 0x80, 0xb7, 0x08, 0x80}); // timer: TCR $07, TDR $80, RTI
        vectors(0x100, 0x200, 0x300, 0x400);
        img[MORA] = 0;
        for (int r = 0; r < 4; r++) {
            pick_clock(); p_tog = 0; p_pin = 0; latch_mode = true; p_host = r < 2 ? 40 : 300; pb_shadow = 0xff;
            power_on();
            for (int i = 0; i < 150000; i++) {
                if (rn(20000) == 0) { if (!do_reset()) return 1; pb_shadow = 0xff; }
                if (!step_once()) return 1;
            }
            latch_mode = false;
        }
        printf("D4 latch-mode: host writes %llu, 68LRD %llu\n", (unsigned long long)n_host, (unsigned long long)n_lrd);
        // D3: priority: /IRQ and timer pending together, SWI under a pending masked request, reset with both pending
        memset(img, 0x9d, sizeof img);
        asm_at = 0x100;
        emit({0xa6, 0x01, 0xb7, 0x08, 0xa6, 0x00, 0xb7, 0x09, 0x9d, 0x83, 0x9a, 0x9d, 0x83, 0x9b, 0x20, 0xee});
        asm_at = 0x200; emit({0x80}); asm_at = 0x300; emit({0xa6, 0x00, 0xb7, 0x09, 0x80}); asm_at = 0x400; emit({0x9d, 0x80});
        vectors(0x100, 0x200, 0x300, 0x400);
        pmin = pmax = 3; p_tog = 150; p_pin = 0;
        power_on();
        for (int i = 0; i < 60000; i++) {
            if (rn(500) == 0) { if (!do_reset()) return 1; }
            if (!step_once()) return 1;
        }
        return 0;
    }
    std::vector<int> plan_override;
    bool step_with_override() {
        int save = p_tog; p_tog = 0;
        // inject the override plan through make_plan's slot
        override_active = true;
        bool r = step_once();
        override_active = false; p_tog = save;
        return r;
    }
    bool override_active = false;
    // LATCH-mode glue (Taito SJ): a host write asserts /IRQ, a PB1 rising write (68LRD) releases it
    bool latch_mode = false; int p_host = 30; uint8_t pb_shadow = 0xff; uint64_t n_lrd = 0, n_host = 0;
};

template <class REF>
static int run_main(int argc, char **argv)
{
    std::string m = argv[1];
    uint64_t seed = strtoull(argv[argc - 1 - (std::string(argv[argc - 1]) == "p3" ? 1 : 0)], 0, 0);
    Bench<REF> b(seed);
    int rc = 1;
    if (m == "rand") rc = b.run_rand(strtoull(argv[2], 0, 0));
    else if (m == "ops") rc = b.run_ops(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    else if (m == "directed") rc = b.run_directed();
    b.stats(true);
    printf("%s\n", rc == 0 && b.mism == 0 ? "PASS" : "FAILED");
    return rc == 0 && b.mism == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    if (argc < 3) { fprintf(stderr, "usage: see header\n"); return 2; }
#ifdef TB_R3
    return run_main<m68705_ref<m68705r3_device>>(argc, argv);
#else
    bool p3 = std::string(argv[argc - 1]) == "p3";
    return p3 ? run_main<m68705_ref<m68705p3_device>>(argc, argv) : run_main<m68705_ref<m68705p5_device>>(argc, argv);
#endif
}
