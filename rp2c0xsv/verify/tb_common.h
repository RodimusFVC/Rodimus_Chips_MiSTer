// rp2c0xsv bench - shared pieces: Verilated top wrapper with an external PPU-bus memory, the table loader,
// and a scheduled CPU-op driver.  Own code (Copyright (C) 2026 Rodimus, MIT).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include "Vrp2c0xsv.h"
#include "verilated.h"

// CPU access executes on edge start+EXEC_K (RTL parameter EXEC_HIGH = 1; legacy EXEC_HIGH = 0 was 6)
#ifndef EXEC_K
#define EXEC_K 1
#endif
#ifndef MODEL_N
#define MODEL_N 1
#endif
#ifndef PHASE_N
#define PHASE_N 0
#endif

// ---------------------------------------------------------------- table rows (timing_table.csv)
struct Row {
    int lc = 0;          // 0 VIS 1 POST 2 VBL 3 PRE
    int line_only = -1;
    int rend = 0, dot = 0;
    std::string bus, kind, cap, vupd, oam, flag, spr_load;
    int bg_shift = 0, bg_reload = 0, oamaddr_zero = 0;
    int pix_x = -1, hit_dot = -1, out_dot = -1;
};

struct Table {
    Row rows[4][2][341];
    std::vector<uint8_t> sync;   // per line*341+dot: bit0 hblank, 1 vblank, 2 hsync, 3 vsync, 4 csync
    static int lc_of(const std::string& s) { return s == "VIS" ? 0 : s == "POST" ? 1 : s == "VBL" ? 2 : 3; }
    static std::vector<std::string> split(const std::string& l) {
        std::vector<std::string> o; std::string cur; bool q = false;
        for (char c : l) { if (c == '"') q = !q; else if (c == ',' && !q) { o.push_back(cur); cur.clear(); } else cur += c; }
        o.push_back(cur); return o;
    }
    bool load(const std::string& dir) {
        std::ifstream f(dir + "/timing_table.csv");
        if (!f) return false;
        std::string l; int n = 0;
        while (std::getline(f, l)) {
            if (l.empty() || l[0] == '#' || l.rfind("line_class", 0) == 0) continue;
            auto c = split(l);
            if (c.size() < 17) { fprintf(stderr, "bad table row: %s\n", l.c_str()); return false; }
            Row r; r.lc = lc_of(c[0]); r.line_only = c[1].empty() ? -1 : atoi(c[1].c_str());
            r.rend = atoi(c[2].c_str()); r.dot = atoi(c[3].c_str());
            r.bus = c[4]; r.kind = c[5]; r.cap = c[6]; r.vupd = c[7];
            r.bg_shift = atoi(c[8].c_str()); r.bg_reload = atoi(c[9].c_str()); r.oam = c[10];
            r.oamaddr_zero = atoi(c[11].c_str()); r.flag = c[12]; r.spr_load = c[13];
            r.pix_x = c[14].empty() ? -1 : atoi(c[14].c_str());
            r.hit_dot = c[15].empty() ? -1 : atoi(c[15].c_str());
            r.out_dot = c[16].empty() ? -1 : atoi(c[16].c_str());
            rows[r.lc][r.rend][r.dot] = r; n++;
        }
        if (n != 2728) { fprintf(stderr, "table rows %d != 2728\n", n); return false; }
        std::ifstream g(dir + "/timing_sync.csv");
        if (!g) return false;
        sync.assign(262 * 341, 0);
        int cnt = 0;
        while (std::getline(g, l)) {
            if (l.empty() || l[0] == '#') continue;
            int a, b, c1, c2, c3, c4, c5;
            if (sscanf(l.c_str(), "%d,%d,%d,%d,%d,%d,%d", &a, &b, &c1, &c2, &c3, &c4, &c5) != 7) return false;
            sync[a * 341 + b] = c1 | (c2 << 1) | (c3 << 2) | (c4 << 3) | (c5 << 4); cnt++;
        }
        return cnt == 262 * 341;
    }
    const Row& row(int line, int dot, int rend) const {
        int lc = line < 240 ? 0 : line == 240 ? 1 : line < 261 ? 2 : 3;
        return rows[lc][rend ? 1 : 0][dot];
    }
};

// ---------------------------------------------------------------- CPU op
struct Op {
    int64_t start = 0;       // edge on which m2 first goes high
    int reg = 0;             // register number as seen on a[2:0]
    bool read = false;
    uint8_t data = 0;
    bool done = false;
    bool sampled = false;
    uint8_t dout = 0;
    uint8_t exp = 0;         // value the reference read at its exec edge
    int tag = 0;
};

// ---------------------------------------------------------------- Sim wrapper
struct Sim {
    Vrp2c0xsv* d;
    int64_t edge_n = 0;
    int tph = PHASE_N;            // mirror of the RTL master divider
    bool in_reset = true;
    uint8_t mem[16384];
    bool prev_wr = true;
    int wr_count = 0;
    std::vector<Op*> ops;         // active op list (usually 0 or 1)
    bool last_was_tick = false;
    Sim() {
        d = new Vrp2c0xsv;
        memset(mem, 0, sizeof mem);
        d->clk = 0; d->ce_m = 1; d->rst_n = 0; d->por = 1; d->model_rt = MODEL_N; d->cs = 0; d->a = 0; d->rw = 1; d->m2 = 0; d->din = 0; d->vd_i = 0;
        d->eval();
    }
    ~Sim() { d->final(); delete d; }
    void release_reset() { d->rst_n = 1; d->por = 0; in_reset = false; tph = PHASE_N; }
    void assert_reset(bool por) { d->rst_n = 0; d->por = por ? 1 : 0; in_reset = true; }
    // one master-clock edge; returns true if this edge was a dot-tick edge
    bool edge() {
        bool tick = false;
        if (!in_reset) { tick = (tph == 3); tph = (tph + 1) & 3; }
        // drive CPU pins from the op list
        d->cs = 0; d->m2 = 0;
        for (Op* o : ops) {
            if (o->done) continue;
            int64_t k = edge_n - o->start;
            if (k >= 0 && k <= 5) {
                d->cs = 1; d->m2 = 1; d->a = o->reg; d->rw = o->read ? 1 : 0; d->din = o->data;
            }
        }
        // external memory read
        d->vd_i = mem[d->vaddr & 0x3FFF];
        d->clk = 0; d->eval();
        d->clk = 1; d->eval();
        // sample dout of reads on the last high edge (after eval, inputs still driven)
        for (Op* o : ops) {
            if (o->done) continue;
            int64_t k = edge_n - o->start;
            if (k == 5 && o->read) { o->dout = d->dout; o->sampled = true; }
            if (k == 6) o->done = true;
        }
        // external memory write on the start of /WR
        bool wr = d->wr_n;
        if (!wr && prev_wr) { mem[d->vaddr & 0x3FFF] = d->vd_o; wr_count++; }
        prev_wr = wr;
        edge_n++;
        last_was_tick = tick;
        return tick;
    }
    // is the exec edge of an op started at `start` a tick edge?  (edges are numbered from the next edge = edge_n)
    bool exec_is_tick(int64_t start) const {
        int64_t e = start + EXEC_K - edge_n;       // number of edges from now
        int ph = (tph + (int)(e % 4)) & 3;
        return ph == 3;
    }
    int64_t exec_edge(const Op& o) const { return o.start + EXEC_K; }
};
