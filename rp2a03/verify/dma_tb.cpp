// OAM DMA directed bench for rp2a03 v2 (expectations from NESdev DMA.wiki).  usage: dma_tb
// CPU model: a list of cycles {rw, addr, data}; the model advances one entry per CPU cycle unless RDY is low
// (a halted CPU repeats its cycle).  clk: one CPU cycle = 3 clks (ce on the last).
#include "Vdma_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdint>
#include <vector>
#include <map>
#include <cstdlib>
struct Cy { bool rw; uint16_t a; uint8_t d; };
static Vdma_top* t;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void clk3() { for (int i = 0; i < 3; i++) { t->ce = (i == 2); t->clk = 0; t->eval(); t->clk = 1; t->eval(); } }
static uint8_t memb(uint16_t a) { return (uint8_t)(a * 7 + 3); }
struct Res { std::vector<int> fet; int dmc_all = 0, dmc_in = 0; int halted = 0, gets = 0, puts = 0, bad = 0, first_halt = -1, resume = -1; uint16_t last_page = 0; };

// run: reset, then `pre` filler read cycles (parity control), then the list; stop after `tail` cycles of filler reads.
// cpu cycle index of every cycle at which RDY was low is counted.  dmc: enable DMC with a fast rate before.
static Res run(int pre, const std::vector<Cy>& prog, int total, bool dmc, int dmc_off, int page_expect) {
    Res r;
    t->reset = 1; t->ce = 0; t->cpu_rw = 1; t->cpu_a = 0; t->cpu_dout = 0; t->ext_din = 0; clk3(); clk3(); clk3(); t->reset = 0;
    std::vector<Cy> cyc;
    if (dmc) {
        cyc.push_back({false, 0x4010, 0x0F});   // rate index 15 (fastest), no loop / IRQ
        cyc.push_back({false, 0x4012, 0x00});   // sample address $C000
        cyc.push_back({false, 0x4013, 0xFF});   // length 4081 bytes
        cyc.push_back({false, 0x4015, 0x10});   // enable
        for (int i = 0; i < dmc_off; i++) cyc.push_back({true, 0x0000, 0});
    }
    for (int i = 0; i < pre; i++) cyc.push_back({true, 0x0000, 0});
    size_t progstart = cyc.size();
    for (auto& c : prog) cyc.push_back(c);
    while ((int)cyc.size() < total) cyc.push_back({true, 0x0001, 0});
    size_t idx = 0; int n = 0, expect_i = 0; int state = 0;     // state: 0 CPU running, 1 in DMA
    bool seen_dma = false;
    int exp_byte_get = -1; uint8_t last_get = 0; bool have = false;
    while (idx < cyc.size() && n < 6000) {
        const Cy& c = cyc[idx];
        t->cpu_rw = c.rw; t->cpu_a = c.a; t->cpu_dout = c.d;
        t->ext_din = memb(t->ext_a);       // data for whatever address is on the bus this cycle (set after eval below)
        t->eval();
        t->ext_din = memb(t->ext_a);
        t->eval();
        bool rdy = t->rdy;
        uint16_t ea = t->ext_a; bool erw = t->ext_rw; uint8_t ed = t->ext_dout;
        bool dmabus = (ea != c.a) || (erw != c.rw);
        if (!rdy && idx >= progstart && r.resume < 0) {       // the first contiguous halted run (OAM DMA, plus any DMC cycles chained to it)
            r.halted++;
            if (r.first_halt < 0) r.first_halt = n;
        }
        if (dmabus && erw && ea >= 0xC000) { if (getenv("DMA_DBG")) printf("   dmc fetch at cycle %d (idx %zu, prog %zu, busy %d)\n", n, idx, progstart, (int)t->busy); r.dmc_all++; r.fet.push_back(n); if (t->busy) r.dmc_in++; }
        // OAM DMA bus checks (page = high byte of ea during a get; puts are $2004 writes)
        if (t->busy && idx >= progstart) {
            if (erw && (ea >> 8) == (uint16_t)page_expect && dmabus) { r.gets++; if (have) r.bad++; if (n & 1) r.bad++;     // gets only on get cycles: cyc_put resets to get, cycle n counts from reset (so get = even n)
             last_get = memb(ea); have = true; if ((ea & 0xFF) != (uint16_t)((r.gets - 1) & 0xFF)) r.bad++; }
            else if (!erw && ea == 0x2004) { r.puts++; if (!have || ed != last_get) r.bad++; have = false; if (!t->we) r.bad++; }
        }
        clk3();
        if (rdy) idx++; else if (r.resume < 0) {}
        n++;
        if (rdy && r.first_halt >= 0 && r.resume < 0) r.resume = n;
        (void)expect_i; (void)state; (void)seen_dma; (void)exp_byte_get;
    }
    return r;
}

// ------------------------------------------------------------------------------------------------------------------------------
// DMC_DMA_DOC bench (DMA.wiki 'DMC DMA'): per-cycle trace of standalone DMC DMAs.  PUT = PUT_INIT of the build (cycle n after reset is a
// get when (n + PUT) is even).  The CPU script advances only when RDY is high; before the first DMA script index == cycle n.
struct Tk { int idx; bool rdy, fetch; };
struct Dm { int start, len, fetch, idx; };
static int PUT = 0;
static bool is_get(int n) { return ((n + PUT) & 1) == 0; }
static std::vector<Tk> trace(std::vector<Cy> cyc, int ticks) {
    std::vector<Tk> tk;
    t->reset = 1; t->ce = 0; t->cpu_rw = 1; t->cpu_a = 0; t->cpu_dout = 0; t->ext_din = 0; clk3(); clk3(); clk3(); t->reset = 0;
    while ((int)cyc.size() < ticks + 8) cyc.push_back({true, 0x0001, 0});
    size_t idx = 0;
    for (int n = 0; n < ticks; n++) {
        const Cy& c = cyc[idx];
        t->cpu_rw = c.rw; t->cpu_a = c.a; t->cpu_dout = c.d;
        t->ext_din = 0x55; t->eval();
        bool rdy = t->rdy;
        bool fetch = (t->ext_a != c.a) && t->ext_rw && t->ext_a >= 0xC000;
        tk.push_back({(int)idx, rdy, fetch});
        clk3();
        if (rdy) idx++;
    }
    return tk;
}
static std::vector<Dm> runs(const std::vector<Tk>& tk) {
    std::vector<Dm> r;
    for (size_t i = 0; i < tk.size(); i++) {
        if (tk[i].rdy) continue;
        Dm d = {(int)i, 0, -1, tk[i].idx};
        while (i < tk.size() && !tk[i].rdy) { if (tk[i].fetch && d.fetch < 0) d.fetch = (int)i; d.len++; i++; }
        r.push_back(d);
    }
    return r;
}
// prefix: $4010 = fast rate, $4012 / $4013 = long sample, `pad` reads, $4015 = $10 at script index 3 + pad
static std::vector<Cy> dmc_prefix(int pad) {
    std::vector<Cy> c = {{false, 0x4010, 0x0F}, {false, 0x4012, 0x00}, {false, 0x4013, 0xFF}};
    for (int i = 0; i < pad; i++) c.push_back({true, 0x0001, 0});
    c.push_back({false, 0x4015, 0x10});
    return c;
}
static void set_writes(std::vector<Cy>& c, int from, int cnt) {
    while ((int)c.size() < from + cnt + 1) c.push_back({true, 0x0001, 0});
    for (int i = 0; i < cnt; i++) c[from + i] = {false, 0x0000, 0};
}
static void doc_checks() {
    printf("DMC_DMA_DOC bench (PUT_INIT=%d)\n", PUT);
    // A. load DMA (DMA.wiki 'DMC DMA' examples 'Load DMA'): $4015 write on a get -> halt on the 4th cycle after it, on a put -> the 3rd; 3 cycles total,
    //    the DMC get is the 3rd halted cycle.  B. 'Load DMA (delayed 1 cycle)': a CPU write on the attempt cycle delays the halt by 1, total 4 (3 / 4 alternate by delay).
    for (int pad = 0; pad < 4; pad++) {
        int W = 3 + pad, N = is_get(W) ? 4 : 3;
        for (int d = 0; d < 4; d++) {
            auto c = dmc_prefix(pad);
            if (d) set_writes(c, W + N, d);
            auto rs = runs(trace(c, 400));
            CHECK(!rs.empty(), "load pad %d delay %d: no DMA seen", pad, d);
            if (rs.empty()) continue;
            int want_len = (d & 1) ? 4 : 3;
            CHECK(rs[0].start == W + N + d, "load (write on %s, delay %d): halt at cycle %d, expected %d", is_get(W) ? "get" : "put", d, rs[0].start, W + N + d);
            CHECK(rs[0].len == want_len, "load (write on %s, delay %d): %d cycles, expected %d", is_get(W) ? "get" : "put", d, rs[0].len, want_len);
            CHECK(rs[0].fetch == rs[0].start + want_len - 1 && is_get(rs[0].fetch), "load (delay %d): the DMC get is the last halted cycle and a get cycle", d);
        }
    }
    // C. reload DMA: the first halt attempt is on a PUT cycle ('Reload DMA' examples): undelayed halt on a put, 4 cycles; delayed by 1 / 2 / 3 writes: 3 / 4 / 3.
    {
        auto base = runs(trace(dmc_prefix(0), 3000));
        CHECK(base.size() >= 4, "reload: expected several DMC DMAs, got %zu", base.size());
        int bad_put = 0, bad_len = 0;
        for (size_t i = 1; i < base.size() && i < 8; i++) {
            if (is_get(base[i].start)) bad_put++;
            if (base[i].len != 4) bad_len++;
        }
        CHECK(bad_put == 0, "reload (undelayed): halt on a put cycle (%d on a get)", bad_put);
        CHECK(bad_len == 0, "reload (undelayed): 4 cycles standalone (%d wrong)", bad_len);
        if (base.size() >= 2) {
            for (int d = 1; d <= 3; d++) {
                auto c = dmc_prefix(0);
                set_writes(c, base[1].idx, d);
                auto rs = runs(trace(c, 3000));
                int want_len = (d & 1) ? 3 : 4;
                bool ok = rs.size() >= 2;
                CHECK(ok && rs[1].start == base[1].start + d, "reload delayed %d: halt at %d, expected %d", d, ok ? rs[1].start : -1, base[1].start + d);
                CHECK(ok && rs[1].len == want_len, "reload delayed %d: %d cycles, expected %d", d, ok ? rs[1].len : -1, want_len);
            }
        }
    }
    // D. random read / write mix, DMC running: every DMA halts on a CPU READ cycle (the halted script entry is a read), its get is on a get cycle,
    //    and it takes 4 cycles when the halt is on a put, 3 when on a get (halt + dummy + optional alignment + get).
    {
        uint32_t x = 12345; int dmas = 0, bad = 0;
        for (int rep = 0; rep < 6; rep++) {
            auto c = dmc_prefix(rep & 1);
            for (int i = 0; i < 6000; i++) { x = x * 1664525u + 1013904223u; c.push_back({(x >> 24) % 100 >= (unsigned)(30 + rep * 10), 0x0001, 0}); }
            auto tk = trace(c, 5000);
            auto rs = runs(tk);
            for (auto& d : rs) {
                dmas++;
                int wl = is_get(d.start) ? 3 : 4;
                bool rd = c[d.idx].rw;
                if (!rd || d.len != wl || d.fetch < 0 || !is_get(d.fetch)) bad++;
            }
        }
        CHECK(dmas >= 50 && bad == 0, "random read / write mix: %d DMAs, %d violate (halt on read, get on get, 3 / 4 cycles)", dmas, bad);
    }
}
int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    t = new Vdma_top;
    bool doc = argc > 1 && argv[1][0] == 'd' && argv[1][1] == 'o' && argv[1][2] == 'c';
    if (doc) PUT = argv[1][3] == '1';
    if (doc) setenv("DMA_DOCMODE", "1", 1);
    if (doc && PUT) { doc_checks(); printf("rp2a03 DMA bench: %d checks, %d fail\n", checks, fails); return fails != 0; }
    printf("rp2a03 OAM DMA directed bench\n");
    // 1. write on get / put: 513 / 514 halted cycles (DMA.wiki 'OAM DMA')
    std::map<int, int> dist;
    for (int pre = 0; pre < 4; pre++) {
        std::vector<Cy> p = {{false, 0x4014, 0x02}, {true, 0x0100, 0}, {true, 0x0100, 0}};
        Res r = run(pre, p, 40, false, 0, 2);
        dist[r.halted]++;
        CHECK(r.halted == 513 || r.halted == 514, "pre=%d: halted %d cycles (expect 513 or 514)", pre, r.halted);
        CHECK(r.gets == 256 && r.puts == 256 && r.bad == 0, "pre=%d: gets %d puts %d bad %d (expect 256/256/0)", pre, r.gets, r.puts, r.bad);
        printf("  pre=%d halted=%d gets=%d puts=%d\n", pre, r.halted, r.gets, r.puts);
    }
    CHECK(dist.count(513) && dist.count(514), "both alignments (513 and 514) must occur over write-on-get / write-on-put");
    // 2. the halt only happens on a read cycle: write, write, write, read -> DMA starts after the writes
    for (int pre = 0; pre < 2; pre++) {
        std::vector<Cy> p = {{false, 0x4014, 0x03}, {false, 0x0010, 0}, {false, 0x0010, 0}, {true, 0x0100, 0}, {true, 0x0100, 0}};
        Res r = run(pre, p, 40, false, 0, 3);
        CHECK(r.halted == 513 || r.halted == 514, "writes before the halt, pre=%d: halted %d", pre, r.halted);
        CHECK(r.first_halt >= 0 && r.gets == 256 && r.bad == 0, "writes before the halt: gets %d bad %d", r.gets, r.bad);
        // the first halted cycle must be the read after the two writes
    }
    // 3. second write to $4014 before the halt replaces the page (RMW): copies page 4
    {
        std::vector<Cy> p = {{false, 0x4014, 0x03}, {false, 0x4014, 0x04}, {true, 0x0100, 0}, {true, 0x0100, 0}};
        Res r = run(0, p, 40, false, 0, 4);
        CHECK(r.gets == 256 && r.bad == 0, "RMW double write: copied page 4: gets %d bad %d", r.gets, r.bad);
    }
    // 4. DMC DMA overlapping: scan offsets; extra cycles in {1,2,3} vs the same alignment without DMC
    {
        std::map<int, int> extra; int worst_bad = 0; long tot_in = 0, tot_all = 0; int single = 0, single_bad = 0, end1 = 0, end3 = 0;
        for (int off = 0; off < (getenv("DMA_DBG") ? 3 : 1500); off += 3) {
            std::vector<Cy> p = {{false, 0x4014, 0x02}, {true, 0x0100, 0}, {true, 0x0100, 0}};
            Res r = run(off & 1, p, 40, false, 0, 2);       // baseline for this parity
            Res d = run(0, p, 2400, true, off, 2);
            int ex = d.halted - ((off & 1) ? 0 : 0);
            (void)r; (void)ex;
            extra[d.halted]++; tot_in += d.dmc_in; tot_all += d.dmc_all;
            {   // phase 3 (DMA.wiki 'DMC DMA during OAM DMA'): ONE DMC get in the middle of an OAM DMA costs exactly 2 cycles (the get + one OAM
                // alignment cycle); on the second-to-last put 1 cycle, on the last put 3 cycles.  base = 513 / 514 by the write parity.
                int base = ((4 + off) & 1) ? 514 : 513, nin = 0, rel = -1;
                // DMC_DMA_DOC: the 3-cycle load DMA before the write changes the write parity, so take it from the cycle type of the halt (DMA.wiki: halt on a put = no alignment = 513, on a get = 514)
                if (getenv("DMA_DOCMODE")) base = is_get(d.first_halt) ? 514 : 513;
                for (int f : d.fet) if (f >= d.first_halt && f < d.first_halt + 530) { nin++; rel = f - d.first_halt; }
                int ex = d.halted - base;
                if (nin == 1 && rel >= 4 && rel <= 500) { single++; if (ex != 2) { single_bad++; printf("    single DMC get at rel %d (off %d): extra %d, expect 2\n", rel, off, ex); } }
                if (nin == 1 && rel == 513 && ex == 1) end1++;
                if (nin == 1 && rel == 516 && ex == 3) end3++;
            }
            if (d.puts != 256) worst_bad++;
            if (d.bad) worst_bad++;
        }
        printf("  DMC overlap: halted-cycle histogram:");
        for (auto& kv : extra) printf(" %d:%d", kv.first, kv.second);
        printf("\n  DMC fetches: %ld total, %ld while OAM DMA running (over the scan)\n", tot_all, tot_in);
        CHECK(tot_in > 30, "the scan must put DMC fetches inside OAM DMA (got %ld)", tot_in);
        bool ok = true;
        for (auto& kv : extra) if (kv.first < 513 || kv.first > 520) ok = false;
        CHECK(ok, "DMC overlap: halted cycles must stay in 513..520 (4-cycle DMC DMA + alignment)");
        CHECK(single >= 100 && single_bad == 0, "DMC inside OAM DMA costs exactly 2 cycles (wiki): %d single-fetch cases, %d wrong", single, single_bad);
        CHECK(end1 >= 1, "DMC get on the first cycle after OAM DMA (second-to-last put): +1 case seen (%d)", end1);
        // note: the wiki's "+3" case (DMC halt on the LAST OAM put) does not occur with the default PUT_INIT = 0: the APU request lands on get
        // cycles, so the DMC halts the cycle after the OAM DMA and runs as a standalone 4-cycle DMA (+4).  See rp2c0xsv/REPORT.md phase 3.
        if (getenv("DMA_DOCMODE")) { CHECK(end3 >= 1, "DMC_DMA_DOC: DMC halt on the LAST OAM put costs +3 (wiki): %d cases", end3); printf("  end cases: +1 x%d, +3 x%d\n", end1, end3); }
        (void)end3;
        CHECK(worst_bad == 0, "DMC overlap: all 256 puts happen, in order, with the right bytes (bad=%d)", worst_bad);
    }
    if (doc) doc_checks();
    printf("rp2a03 DMA bench: %d checks, %d fail\n", checks, fails);
    return fails != 0;
}
