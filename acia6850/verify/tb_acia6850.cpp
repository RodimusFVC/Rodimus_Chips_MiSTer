// tb_acia6850.cpp — lockstep Verilator bench: acia6850.sv vs the C++ transcription of MAME's acia6850_device (acia_ref.h).
//
// Per clk the RTL and the reference get the same inputs; compared every clk:
//   dout vs the reference peek (read() without side effects) of address rs, txd_q / rts_q / irq_q vs the reference
//   outputs, and the whole internal state (control byte, tdr / rdr, status flags, pending flags, tx / rx state machines).
// Event order per clk (documented in rtl/acia6850.sv): pin levels, bus write, bus read, RxC edge, TxC edge; then the
// scheduler (the deferred IRQ callback) runs. Inputs are settled with clk low before the rising edge.
//
// usage: tb [all|directed|loopback|random] [--seed S] [--cycles N] [--seeds K]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <deque>
#include <algorithm>
#include "Vacia6850.h"
#include "verilated.h"
#include "acia_ref.h"

#define RS(n) (top->acia6850__DOT__##n)

static uint64_t g_rs = 0x9E3779B97F4A7C15ull;
static uint64_t rnd() { g_rs ^= g_rs << 13; g_rs ^= g_rs >> 7; g_rs ^= g_rs << 17; return g_rs; }
static unsigned rn(unsigned n) { return (unsigned)(rnd() % n); }

struct Cov
{
    uint64_t clks = 0, resets = 0, mresets = 0, ctlw = 0, datw = 0, datw_in_reset = 0, stsr = 0, datr = 0, nocs = 0;
    uint64_t tx_frames = 0, tx_start_cts_blocked = 0, tx_par = 0, tx_break = 0;
    uint64_t rx_chars[8][3] = {}, rx_pe = 0, rx_fe = 0, rx_ovrn_pend = 0, rx_ovrn_flag = 0, rx_false_start = 0, rx_dcd_reset = 0;
    uint64_t dcd_irq = 0, irq_edges = 0, irq_tx = 0, irq_rx = 0, rts_edges = 0, cts_edges = 0, dcd_edges = 0, midchg = 0, rdrf_dcd_masked = 0;
    uint64_t lb_ok = 0, lb_bad = 0, lb_sent = 0;
    uint64_t fmt_tx[8][3] = {};
    void add(const Cov &o)
    {
        clks += o.clks; resets += o.resets; mresets += o.mresets; ctlw += o.ctlw; datw += o.datw; datw_in_reset += o.datw_in_reset;
        stsr += o.stsr; datr += o.datr; nocs += o.nocs; tx_frames += o.tx_frames; tx_start_cts_blocked += o.tx_start_cts_blocked;
        tx_par += o.tx_par; tx_break += o.tx_break; rx_pe += o.rx_pe; rx_fe += o.rx_fe; rx_ovrn_pend += o.rx_ovrn_pend;
        rx_ovrn_flag += o.rx_ovrn_flag; rx_false_start += o.rx_false_start; rx_dcd_reset += o.rx_dcd_reset; dcd_irq += o.dcd_irq;
        irq_edges += o.irq_edges; irq_tx += o.irq_tx; irq_rx += o.irq_rx; rts_edges += o.rts_edges; cts_edges += o.cts_edges;
        dcd_edges += o.dcd_edges; midchg += o.midchg; rdrf_dcd_masked += o.rdrf_dcd_masked; lb_ok += o.lb_ok; lb_bad += o.lb_bad; lb_sent += o.lb_sent;
        for (int i = 0; i < 8; i++) for (int j = 0; j < 3; j++) { rx_chars[i][j] += o.rx_chars[i][j]; fmt_tx[i][j] += o.fmt_tx[i][j]; }
    }
};

struct In { bool rst = 0, cs = 0, wr = 0, rd = 0, rs = 0; uint8_t din = 0; int tx_ev = 0, rx_ev = 0; bool cts_n = 0, dcd_n = 0, rxd = 1; };

static uint64_t g_errs = 0;

struct Inst
{
    Vacia6850 *top;
    acia_ref ref;
    Cov *cov;
    uint64_t cyc = 0;
    std::string tag;
    bool pcts = 0, pdcd = 0;
    int id = 0;

    Inst() : top(new Vacia6850) { ref.reset(); }

    void fail(const char *what, unsigned got, unsigned exp)
    {
        printf("DIVERGENCE cyc=%llu [%s #%d] %s rtl=0x%x mame=0x%x\n", (unsigned long long)cyc, tag.c_str(), id, what, got, exp);
        if (++g_errs >= 12) { printf("too many divergences, stopping\n"); exit(1); }
    }
    void chk(const char *what, unsigned got, unsigned exp) { if (got != exp) fail(what, got, exp); }

    void compare_state()
    {
        const acia_ref &m = ref;
        chk("txd", top->txd, m.m_txd_out);
        chk("rts_n", top->rts_n, m.m_rts_out);
        chk("irq_n", top->irq_n, !m.m_irq_out);
        chk("state.cr", RS(cr), m.m_cr);
        chk("state.tdr", RS(tdr), m.m_tdr);
        chk("state.rdr", RS(rdr), m.m_rdr);
        chk("state.rdrf", RS(rdrf), (m.m_status & acia_ref::SR_RDRF) != 0);
        chk("state.tdre", RS(tdre), (m.m_status & acia_ref::SR_TDRE) != 0);
        chk("state.dcdb", RS(dcdb), (m.m_status & acia_ref::SR_DCD) != 0);
        chk("state.fe",   RS(fe),   (m.m_status & acia_ref::SR_FE) != 0);
        chk("state.ovrn", RS(ovrn), (m.m_status & acia_ref::SR_OVRN) != 0);
        chk("state.pe",   RS(pe),   (m.m_status & acia_ref::SR_PE) != 0);
        chk("state.sr_irq", !RS(irq_q), (m.m_status & acia_ref::SR_IRQ) != 0);
        chk("state.irq", RS(irq_q), m.m_irq);
        chk("state.rts", RS(rts_q), m.m_rts);
        chk("state.txd", RS(txd_q), m.m_txd);
        chk("state.first_mr", RS(first_mr), m.m_first_master_reset);
        chk("state.ovrn_pend", RS(ovrn_pend), m.m_overrun_pending);
        chk("state.dcd_pend", RS(dcd_pend), m.m_dcd_irq_pending);
        chk("state.tx_state", RS(tx_state), m.m_tx_state);
        chk("state.tx_bits", RS(tx_bits), std::min(m.m_tx_bits, 15));
        chk("state.tx_shift", RS(tx_shift), m.m_tx_shift & 0xff);
        chk("state.tx_par", RS(tx_par), m.m_tx_parity & 1);
        chk("state.tx_cnt", RS(tx_cnt), std::min(m.m_tx_counter, 127));
        chk("state.rx_state", RS(rx_state), m.m_rx_state);
        chk("state.rx_bits", RS(rx_bits), std::min(m.m_rx_bits, 15));
        chk("state.rx_shift", RS(rx_shift), m.m_rx_shift & 0xff);
        chk("state.rx_par", RS(rx_par), m.m_rx_parity & 1);
        chk("state.rx_cnt", RS(rx_cnt), std::min(m.m_rx_counter, 127));
    }

    void step(const In &in)
    {
        top->rst = in.rst; top->cs = in.cs; top->wr = in.wr; top->rd = in.rd; top->rs = in.rs; top->din = in.din;
        top->txc_ce = in.tx_ev == 1; top->txc_re = in.tx_ev == 2; top->rxc_ce = in.rx_ev == 2;
        top->cts_n = in.cts_n; top->dcd_n = in.dcd_n; top->rxd = in.rxd;
        top->clk = 0; top->eval();

        if (!in.rst) { ref.write_cts(in.cts_n); ref.write_dcd(in.dcd_n); ref.write_rxd(in.rxd); }   // pin levels come first
        unsigned exp = ref.read(in.rs, false);
        if (!in.rst && top->dout != exp) fail("dout", top->dout, exp);
        cov->clks++;

        if (in.rst) { ref.reset(); cov->resets++; pcts = pdcd = 0; }
        else
        {
            const acia_ref before = ref;
            if (in.cts_n != pcts) cov->cts_edges++;
            if (in.dcd_n != pdcd) cov->dcd_edges++;
            pcts = in.cts_n; pdcd = in.dcd_n;
            if (in.cs && in.wr)
            {
                if (in.rs) { cov->datw++; if (ref.m_divide == 0) cov->datw_in_reset++; }
                else { cov->ctlw++; if ((in.din & 3) == 3) cov->mresets++;
                       if (ref.m_divide && (in.din & 3) != 3 && (in.din != ref.m_cr)) cov->midchg++; }
                ref.write(in.rs, in.din);
            }
            if (in.cs && in.rd)
            {
                if (in.rs) cov->datr++; else cov->stsr++;
                if (!in.rs && (ref.m_status & acia_ref::SR_RDRF) && ref.m_dcd) cov->rdrf_dcd_masked++;
                ref.read(in.rs, true);
            }
            if (!in.cs && (in.wr || in.rd)) cov->nocs++;
            if (in.rx_ev) ref.write_rxc(in.rx_ev == 2);
            if (in.tx_ev) ref.write_txc(in.tx_ev == 2);
            ref.sync();
            coverage(before);
        }

        top->clk = 1; top->eval(); top->clk = 0; top->eval();
        cyc++;
        if (getenv("ACIA_TRACE") && cyc > (uint64_t)atoll(getenv("ACIA_TRACE")) && cyc < (uint64_t)atoll(getenv("ACIA_TRACE")) + 12)
            printf("  #%d t%llu cr=%02x rx_ev=%d rxd=%d dcd=%d | ref st=%d bits=%d par=%d cnt=%d | rtl st=%d bits=%d par=%d cnt=%d\n", id, (unsigned long long)cyc, ref.m_cr, in.rx_ev, in.rxd, in.dcd_n,
                   ref.m_rx_state, ref.m_rx_bits, ref.m_rx_parity, ref.m_rx_counter, RS(rx_state), RS(rx_bits), RS(rx_par), RS(rx_cnt));
        compare_state();
    }

    void coverage(const acia_ref &b)
    {
        const acia_ref &a = ref;
        int fmt = (a.m_cr >> 2) & 7, dv = (a.m_cr & 3);
        if (b.m_tx_state != acia_ref::STATE_START && a.m_tx_state == acia_ref::STATE_START) { cov->tx_frames++; if (dv < 3) cov->fmt_tx[fmt][dv]++; }
        if (b.m_tx_state == acia_ref::STATE_DATA && a.m_tx_bits == a.m_bits + 1 && b.m_tx_bits == a.m_bits && a.m_parity != acia_ref::PARITY_NONE) cov->tx_par++;
        if (b.m_tx_state == acia_ref::STATE_START && a.m_tx_state == acia_ref::STATE_START && !(b.m_txd == a.m_txd) && !a.m_txd) cov->tx_break++;
        if (b.m_tx_state == acia_ref::STATE_START && a.m_tx_state == acia_ref::STATE_START && !(b.m_status & acia_ref::SR_TDRE) && (b.m_status & acia_ref::SR_CTS) && b.m_divide) cov->tx_start_cts_blocked++;
        if (!(b.m_status & acia_ref::SR_RDRF) && (a.m_status & acia_ref::SR_RDRF) && dv < 3) cov->rx_chars[fmt][dv]++;
        if (!(b.m_status & acia_ref::SR_PE) && (a.m_status & acia_ref::SR_PE)) cov->rx_pe++;
        if (!(b.m_status & acia_ref::SR_FE) && (a.m_status & acia_ref::SR_FE)) cov->rx_fe++;
        if (!b.m_overrun_pending && a.m_overrun_pending) cov->rx_ovrn_pend++;
        if (!(b.m_status & acia_ref::SR_OVRN) && (a.m_status & acia_ref::SR_OVRN)) cov->rx_ovrn_flag++;
        if (b.m_rx_state == acia_ref::STATE_START && a.m_rx_state == acia_ref::STATE_START && b.m_rx_counter > 0 && a.m_rx_counter == 0 && !a.m_rxd) {}
        if (b.m_rx_state == acia_ref::STATE_START && a.m_rx_state == acia_ref::STATE_START && b.m_rx_counter > 0 && a.m_rx_counter == 0 && b.m_rxd) cov->rx_false_start++;
        if (b.m_dcd_irq_pending == 0 && a.m_dcd_irq_pending != 0) cov->dcd_irq++;
        if (b.m_dcd && b.m_rx_state != acia_ref::STATE_START && a.m_rx_state == acia_ref::STATE_START) cov->rx_dcd_reset++;
        if (b.m_irq != a.m_irq)
        {
            cov->irq_edges++;
            if (!a.m_irq) { if (a.m_tx_irq_enable && (a.m_status & acia_ref::SR_TDRE)) cov->irq_tx++; else cov->irq_rx++; }
        }
        if (b.m_rts != a.m_rts) cov->rts_edges++;
    }
};

// ---- stimulus helpers ------------------------------------------------------------------------------------------------
struct Gen          // one clock pin: toggles every `half` clks (+ jitter), returns 0 none / 1 falling / 2 rising
{
    int half = 2, jit = 0, cnt = 0, lvl = 0, on = 1;
    void reset() { cnt = 0; lvl = 0; }
    int tick()
    {
        if (!on) return 0;
        if (++cnt >= half + (jit ? (int)rn(jit + 1) : 0)) { cnt = 0; lvl ^= 1; return lvl ? 2 : 1; }
        return 0;
    }
};

struct Src          // serial source for rxd: advances one bit-time every N rxc rising edges
{
    std::deque<int> q;
    int N = 16, cnt = 0, lvl = 1, mode = 0, fmt = 5, pbad = 0, sbad = 0, gap = 8, noise = 0;
    void reset() { q.clear(); cnt = 0; lvl = 1; }
    void frame()
    {
        int bits = (fmt & 4) ? 8 : 7;
        int par = (fmt & 4) ? ((fmt & 2) ? ((fmt & 1) ? 2 : 1) : 0) : 1;   // 0 none, 1 even/odd yes
        bool odd = fmt & 1;
        bool has_par = (fmt < 4) || (fmt & 2);
        (void)par;
        int stops = (fmt == 0 || fmt == 1 || fmt == 4) ? 2 : 1;
        unsigned d = rnd() & 0xff; if (!(fmt & 4)) d &= 0x7f;
        for (int i = rn(gap + 1); i > 0; i--) q.push_back(1);
        q.push_back(0);
        int p = 0;
        for (int i = 0; i < bits; i++) { q.push_back((d >> i) & 1); p ^= (d >> i) & 1; }
        if (has_par) { int pb = odd ? !p : p; if ((int)rn(100) < pbad) pb ^= 1; q.push_back(pb); }
        for (int i = 0; i < stops; i++) q.push_back(((int)rn(100) < sbad) ? 0 : 1);
    }
    void on_rise()          // one rxc rising edge
    {
        if (mode == 0) { lvl = 1; return; }
        if (++cnt >= N)
        {
            cnt = 0;
            if (q.empty()) { if (mode == 2) frame(); else q.push_back(rn(2)); }
            if (q.empty()) q.push_back(1);
            lvl = q.front(); q.pop_front();
            if (noise && (int)rn(1000) < noise) lvl ^= 1;
        }
    }
};

struct Bus
{
    int pbus = 16;           // 1 / pbus per clk
    int w_ctl = 6, w_rstat = 40, w_rdat = 30, w_wdat = 30, w_junk = 2;     // weights
    int p_reset = 8, p_rand = 12;                                           // % of control writes: master reset / random byte
    uint8_t cfg = 0x03;
    int after = 0;           // clks until the configuration is written again after a master reset
    void reset() { after = 1 + rn(60); }      // the device is in reset: write the configuration again soon
    // choose an op for this clk (peek = reference status)
    void pick(In &in, unsigned st)
    {
        in.cs = in.wr = in.rd = 0; in.rs = rn(2); in.din = rnd();
        if (after && --after == 0) { in.cs = 1; in.wr = 1; in.rs = 0; in.din = cfg; return; }
        if (rn(pbus)) { in.rs = 0; return; }
        int wc = w_ctl, ws = w_rstat, wd = w_rdat, ww = w_wdat;
        if (st & 1) wd *= 4; else wd = std::max(1, wd / 8);
        if (st & 2) ww *= 4; else ww = std::max(1, ww / 8);
        int tot = wc + ws + wd + ww + w_junk, r = rn(tot);
        in.cs = 1;
        if ((r -= wc) < 0)
        {
            in.wr = 1; in.rs = 0;
            int k = rn(100);
            if (k < p_reset) { in.din = 0x03 | (rnd() & 0xe0) | (rnd() & 0x1c); after = 1 + rn(60); }
            else if (k < p_reset + p_rand) { in.din = rnd(); if ((in.din & 3) != 3) cfg = in.din; else after = 1 + rn(60); }
            else in.din = cfg;
        }
        else if ((r -= ws) < 0) { in.rd = 1; in.rs = 0; }
        else if ((r -= wd) < 0) { in.rd = 1; in.rs = 1; }
        else if ((r -= ww) < 0) { in.wr = 1; in.rs = 1; }
        else { in.cs = rn(2); if (rn(2)) in.wr = 1; else in.rd = 1; }     // junk: strobes without cs / with odd mixes
    }
};

// ---- single-instance run ---------------------------------------------------------------------------------------------
struct SingleCfg
{
    Bus bus; Gen tx, rx; bool tied = true; Src src;
    int p_cts = 0, p_dcd = 0;      // per-clk toggle probability (1/n, 0 = never)
    int p_rst = 0;                 // per-clk reset probability (1/n)
    bool rate_follow = true;       // source bit time follows the programmed divide
};

// bring both clock pins low (real falling edges), so a new stimulus block starts from the pins' real level
static void park(Inst &d)
{
    In in; in.cts_n = d.pcts; in.dcd_n = d.pdcd; in.rxd = d.ref.m_rxd;
    if (d.ref.m_txc) in.tx_ev = 1;
    if (d.ref.m_rxc) in.rx_ev = 1;
    if (in.tx_ev || in.rx_ev) d.step(in);
}

static void run_single(Inst &d, SingleCfg &c, uint64_t clks)
{
    park(d); c.tx.reset(); c.rx.reset();
    In in; bool cts = 0, dcd = 0;
    for (uint64_t i = 0; i < clks; i++)
    {
        in = In();
        in.rst = (c.p_rst && rn(c.p_rst) == 0);
        if (in.rst) { c.tx.reset(); c.rx.reset(); c.src.reset(); c.bus.reset(); }
        unsigned st = d.ref.m_status & 3;
        if (!in.rst) c.bus.pick(in, st);
        in.tx_ev = c.tx.tick();
        in.rx_ev = c.tied ? c.tx.lvl * 0 + in.tx_ev : c.rx.tick();
        if (c.tied && in.tx_ev == 1) in.rx_ev = 1;
        if (c.p_cts && rn(c.p_cts) == 0) cts = !cts;
        if (c.p_dcd && rn(c.p_dcd) == 0) dcd = !dcd;
        in.cts_n = cts; in.dcd_n = dcd;
        if (c.src.mode == 1 && rn(c.src.N + 1) == 0) c.src.lvl = rn(2);          // slow noise
        in.rxd = c.src.lvl;
        d.step(in);
        if (in.rx_ev == 2) c.src.on_rise();
        if (c.rate_follow && (i & 0xff) == 0) { int s = d.ref.m_cr & 3; if (s != 3) c.src.N = acia_ref::counter_divide_select[s]; }
    }
}

// ---- loopback: two instances, txd -> rxd both ways ----------------------------------------------------------------------
struct LbCfg
{
    Bus bus[2]; Gen clk[2]; int link_noise = 0; int p_rst = 0; int p_cts = 0, p_dcd = 0; bool track = false;
    std::deque<int> sent[2];
};

static void run_loop(Inst d[2], LbCfg &c, uint64_t clks)
{
    for (int k = 0; k < 2; k++) { park(d[k]); c.clk[k].lvl = 0; }
    bool cts[2] = {0, 0}, dcd[2] = {0, 0};
    unsigned txd[2] = {1, 1};
    for (uint64_t i = 0; i < clks; i++)
    {
        In in[2];
        for (int k = 0; k < 2; k++)
        {
            bool r = (c.p_rst && rn(c.p_rst) == 0);
            in[k].rst = r;
            if (r) { c.clk[k].reset(); c.bus[k].reset(); c.sent[k].clear(); }
            else c.bus[k].pick(in[k], d[k].ref.m_status & 3);
            int ev = c.clk[k].tick();
            if (getenv("ACIA_GEN") && k == 1 && d[1].cyc > (uint64_t)atoll(getenv("ACIA_GEN")) && d[1].cyc < (uint64_t)atoll(getenv("ACIA_GEN")) + 30)
                printf("   gen1 cyc %llu ev=%d lvl=%d cnt=%d half=%d jit=%d rst=%d\n", (unsigned long long)d[1].cyc, ev, c.clk[1].lvl, c.clk[1].cnt, c.clk[1].half, c.clk[1].jit, (int)in[k].rst);
            in[k].tx_ev = ev; in[k].rx_ev = (ev == 2 || ev == 1) ? ev : 0;       // one clock pin feeds TxC and RxC
            if (c.p_cts && rn(c.p_cts) == 0) cts[k] = !cts[k];
            if (c.p_dcd && rn(c.p_dcd) == 0) dcd[k] = !dcd[k];
            in[k].cts_n = cts[k]; in[k].dcd_n = dcd[k];
            unsigned l = txd[1 - k];
            if (c.link_noise && rn(c.link_noise) == 0) l ^= 1;
            in[k].rxd = l;
        }
        // functional bookkeeping (sanity that the model is a UART): data written / read
        for (int k = 0; k < 2; k++)
        {
            if (getenv("ACIA_EV") && d[k].cov->lb_sent > (uint64_t)atoll(getenv("ACIA_EV")) && d[k].cov->lb_sent < (uint64_t)atoll(getenv("ACIA_EV")) + 8 && in[k].cs && (in[k].wr || in[k].rd) && in[k].rs)
                printf("  t%llu side%d %s %02x (status %02x)\n", (unsigned long long)d[k].cyc, k, in[k].wr ? "WR" : "RD", in[k].wr ? in[k].din : d[k].ref.m_rdr, d[k].ref.m_status);
            if (c.track && in[k].cs && in[k].wr && in[k].rs && !in[k].rst && d[k].ref.m_divide) { c.sent[k].push_back(in[k].din); d[k].cov->lb_sent++; }
            if (c.track && in[k].cs && in[k].rd && in[k].rs && !in[k].rst && (d[k].ref.m_status & acia_ref::SR_RDRF) && !d[k].ref.m_overrun_pending && !d[k].ref.m_dcd)
            {
                std::deque<int> &o = c.sent[1 - k];
                unsigned got = d[k].ref.m_rdr;
                unsigned mask = d[k].ref.m_bits == 7 ? 0x7f : 0xff; size_t j = 0;
                while (j < o.size() && (unsigned)(o[j] & mask) != got) j++;      // earlier bytes may have been lost (overrun, receiver not ready yet)
                if (j < o.size()) { o.erase(o.begin(), o.begin() + j + 1); d[k].cov->lb_ok++; } else { d[k].cov->lb_bad++; if (getenv("ACIA_LBDBG") && d[k].cov->lb_bad > (uint64_t)atoll(getenv("ACIA_LBDBG")) && d[k].cov->lb_bad < (uint64_t)atoll(getenv("ACIA_LBDBG")) + 10) { printf("   bad: side%d got %02x qsize %zu cr=%02x peer cr=%02x q:", k, got, o.size(), d[k].ref.m_cr, d[1-k].ref.m_cr); for (size_t q = 0; q < o.size() && q < 6; q++) printf(" %02x", o[q]); printf("\n"); } }
            }
        }
        d[0].step(in[0]); d[1].step(in[1]);
        txd[0] = d[0].top->txd; txd[1] = d[1].top->txd;
    }
}

// ---- suites ---------------------------------------------------------------------------------------------------------------
static Cov g_cov;

static void directed(uint64_t scale)
{
    // sweep every (divide, word format, tx control, rx irq enable): protocol-biased bus, source locked to the format,
    // occasional CTS / DCD toggles, mid-run control rewrites.
    Inst d; d.cov = &g_cov; d.tag = "directed";
    uint64_t runs = 0;
    for (int sel = 0; sel < 3; sel++)
        for (int ws = 0; ws < 8; ws++)
            for (int tc = 0; tc < 4; tc++)
                for (int ie = 0; ie < 2; ie++)
                {
                    SingleCfg c;
                    c.bus.cfg = sel | (ws << 2) | (tc << 5) | (ie << 7);
                    c.bus.p_reset = 4; c.bus.p_rand = 3; c.bus.pbus = 6 + rn(40);
                    c.tx.half = 1 + rn(3); c.tx.jit = rn(2) * rn(3); c.tied = rn(3) != 0;
                    c.rx.half = c.tx.half; c.rx.jit = rn(2);
                    c.src.mode = 2; c.src.fmt = ws; c.src.pbad = 10; c.src.sbad = 8; c.src.gap = rn(3) * 6; c.src.noise = rn(2) * 6;
                    c.src.N = acia_ref::counter_divide_select[sel];
                    c.p_cts = (rn(2)) ? 0 : 2500; c.p_dcd = (rn(3) == 0) ? 3000 : 0;
                    c.rate_follow = true; d.tag = "directed sel" + std::to_string(sel) + " ws" + std::to_string(ws);
                    runs++;
                    // force the config in right after the reset, then run
                    SingleCfg &cc = c;
                    In in; in.rst = 1; d.step(in); cc.tx.reset(); cc.rx.reset(); cc.src.reset();
                    in = In(); in.cs = 1; in.wr = 1; in.rs = 0; in.din = 0x03; d.step(in);   // first master reset
                    in.din = c.bus.cfg; d.step(in);
                    cc.bus.w_ctl = 1;
                    run_single(d, c, (uint64_t)(sel == 2 ? 24000 : 9000) * scale);
                }
    printf("  directed: %llu configurations\n", (unsigned long long)runs);
}

static void loopback(uint64_t scale)
{
    Inst d[2]; for (int k = 0; k < 2; k++) { d[k].id = k; d[k].cov = &g_cov; d[k].tag = "loop" + std::to_string(k); }
    int n = 0;
    for (int sel = 0; sel < 3; sel++)
        for (int ws = 0; ws < 8; ws++)
            for (int variant = 0; variant < 3; variant++)
            {
                LbCfg c;
                for (int k = 0; k < 2; k++)
                {
                    c.bus[k].pbus = 3 + rn(6); c.bus[k].w_ctl = 1; c.bus[k].w_junk = 0; c.bus[k].w_rstat = 10; c.bus[k].w_rdat = 40; c.bus[k].p_reset = 0; c.bus[k].p_rand = 0;
                    c.clk[k].half = 2; c.clk[k].jit = 0;
                }
                c.track = (variant == 0);
                c.clk[1].half = (variant == 2) ? 3 : 2;                     // variant 2: the two ends run slightly different rates
                for (int k = 0; k < 2; k++) { c.bus[k].cfg = sel | (((variant == 1 && k == 1) ? (ws ^ 4) : ws) << 2) | ((rn(2) ? 1 : 0) << 5) | (rn(2) << 7); }
                int sync = rn(4);                                           // random relative clock phase
                d[0].tag = d[1].tag = "loop sel" + std::to_string(sel) + " ws" + std::to_string(ws) + " v" + std::to_string(variant);
                In in[2];
                for (int k = 0; k < 2; k++) { in[k].rst = 1; d[k].step(in[k]); c.clk[k].reset(); }
                c.clk[1].cnt = sync % c.clk[1].half;                         // phase offset without skipping an edge
                for (int k = 0; k < 2; k++)
                {
                    In w; w.cs = 1; w.wr = 1; w.din = 0x03; d[k].step(w);
                    w.din = c.bus[k].cfg; d[k].step(w);
                }
                run_loop(d, c, (uint64_t)(sel == 2 ? 40000 : 14000) * scale);
                n++;
                if (getenv("ACIA_LB")) printf("   v%d sel%d ws%d ok %llu bad %llu pe %llu fe %llu\n", variant, sel, ws, (unsigned long long)g_cov.lb_ok, (unsigned long long)g_cov.lb_bad, (unsigned long long)g_cov.rx_pe, (unsigned long long)g_cov.rx_fe);
            }
    // churn: resets, random control writes, CTS / DCD and line noise, mismatched clocks
    for (int v = 0; v < (getenv("ACIA_NOCHURN") ? 0 : 6); v++)
    {
        LbCfg c;
        for (int k = 0; k < 2; k++)
        {
            c.bus[k].pbus = 4 + rn(12); c.bus[k].w_ctl = 6; c.bus[k].p_reset = 5; c.bus[k].p_rand = 10; c.clk[k].half = 1 + rn(3); c.clk[k].jit = rn(2);
            c.bus[k].cfg = rn(3) | (rn(8) << 2) | (rn(4) << 5) | (rn(2) << 7);
        }
        c.link_noise = (v & 1) ? 400 : 0; c.p_rst = (v & 2) ? 50000 : 0; c.p_cts = 3000; c.p_dcd = (v & 4) ? 4000 : 9000;
        d[0].tag = d[1].tag = "loop churn" + std::to_string(v);
        run_loop(d, c, 400000 * scale);
        n++;
    }
    printf("  loopback: %d runs\n", n);
}

static void random_suite(uint64_t seed, uint64_t cycles)
{
    Inst d; d.cov = &g_cov; d.tag = "random seed " + std::to_string(seed);
    g_rs = 0x9E3779B97F4A7C15ull ^ (seed * 0xD1B54A32D192ED03ull); for (int i = 0; i < 8; i++) rnd();
    { In in; in.rst = 1; d.step(in); }
    uint64_t done = 0;
    while (done < cycles)
    {
        SingleCfg c;
        c.bus.pbus = 1 + rn(64); c.bus.w_ctl = 1 + rn(12); c.bus.w_rstat = 1 + rn(40); c.bus.w_rdat = 1 + rn(40); c.bus.w_wdat = 1 + rn(40);
        c.bus.w_junk = rn(4); c.bus.p_reset = rn(20); c.bus.p_rand = rn(40); c.bus.cfg = rnd() | 0; if ((c.bus.cfg & 3) == 3) c.bus.cfg &= ~1;
        c.tx.half = 1 + rn(8); c.tx.jit = rn(3) ? 0 : rn(6); c.rx.half = 1 + rn(8); c.rx.jit = rn(3) ? 0 : rn(6); c.tied = rn(2);
        c.src.mode = rn(4); c.src.fmt = rn(8); c.src.N = (int[]){1, 16, 64, 1 + (int)rn(70)}[rn(4)]; c.src.pbad = rn(30); c.src.sbad = rn(30);
        c.src.gap = rn(40); c.src.noise = rn(2) ? rn(30) : 0;
        c.p_cts = rn(2) ? 0 : 200 + rn(5000); c.p_dcd = rn(3) ? 0 : 200 + rn(8000); c.p_rst = rn(4) ? 0 : 20000 + rn(200000);
        c.rate_follow = rn(3) != 0; if (!done) c.bus.after = 3;
        uint64_t n = 3000 + rn(12000);
        // a run keeps the device state; only the stimulus parameters change (no reset at i==0 unless the first)
        c.p_rst = c.p_rst;
        // run_single resets at i == 0: keep that only for the very first block
        if (done) { In in; (void)in; }
        run_single(d, c, n);
        done += n;
    }
}

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    std::string suite = "all"; uint64_t cycles = 25000000, seed = 1, seeds = 8;
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--cycles") && i + 1 < argc) cycles = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--seeds") && i + 1 < argc) seeds = strtoull(argv[++i], 0, 0);
        else suite = argv[i];
    }
    g_rs = 0x9E3779B97F4A7C15ull ^ (seed * 0xD1B54A32D192ED03ull);
    uint64_t scale = std::max<uint64_t>(1, cycles / 25000000);
    if (suite == "all" || suite == "directed") directed(scale);
    if (suite == "all" || suite == "loopback") loopback(scale);
    if (suite == "all" || suite == "random") for (uint64_t s = 0; s < seeds; s++) random_suite(seed + s, cycles);

    const Cov &c = g_cov;
    printf("clocks %llu, divergences %llu\n", (unsigned long long)c.clks, (unsigned long long)g_errs);
    printf("coverage: resets %llu master-resets %llu ctlw %llu (mid-run changes %llu) datw %llu (in reset %llu) stsr %llu datr %llu nocs %llu\n",
           (unsigned long long)c.resets, (unsigned long long)c.mresets, (unsigned long long)c.ctlw, (unsigned long long)c.midchg, (unsigned long long)c.datw,
           (unsigned long long)c.datw_in_reset, (unsigned long long)c.stsr, (unsigned long long)c.datr, (unsigned long long)c.nocs);
    printf("  tx frames %llu parity bits %llu break-idle %llu cts-blocked starts %llu rts edges %llu\n", (unsigned long long)c.tx_frames, (unsigned long long)c.tx_par,
           (unsigned long long)c.tx_break, (unsigned long long)c.tx_start_cts_blocked, (unsigned long long)c.rts_edges);
    printf("  rx PE %llu FE %llu overrun-pending %llu overrun-flag %llu false-start %llu dcd-resets %llu dcd-irq %llu rdrf-masked-by-dcd reads %llu\n",
           (unsigned long long)c.rx_pe, (unsigned long long)c.rx_fe, (unsigned long long)c.rx_ovrn_pend, (unsigned long long)c.rx_ovrn_flag,
           (unsigned long long)c.rx_false_start, (unsigned long long)c.rx_dcd_reset, (unsigned long long)c.dcd_irq, (unsigned long long)c.rdrf_dcd_masked);
    printf("  irq edges %llu (tx-side %llu, rx-side %llu) cts edges %llu dcd edges %llu; loopback sent %llu ok %llu bad %llu\n",
           (unsigned long long)c.irq_edges, (unsigned long long)c.irq_tx, (unsigned long long)c.irq_rx, (unsigned long long)c.cts_edges, (unsigned long long)c.dcd_edges,
           (unsigned long long)c.lb_sent, (unsigned long long)c.lb_ok, (unsigned long long)c.lb_bad);
    uint64_t rmin = ~0ull, tmin = ~0ull;
    for (int f = 0; f < 8; f++) for (int s = 0; s < 3; s++) { rmin = std::min(rmin, c.rx_chars[f][s]); tmin = std::min(tmin, c.fmt_tx[f][s]); }
    printf("  min received chars per (format x divide) %llu, min transmitted frames per (format x divide) %llu\n", (unsigned long long)rmin, (unsigned long long)tmin);
    return g_errs ? 1 : 0;
}
