// rp2c0xsv bench main.  Modes:
//   tb timing [quick]     random-state timing oracle vs the transcribed table / dot model (tb_ref.h)
//   tb directed           directed tests (tb_directed.h)
// Own code (Copyright (C) 2026 Rodimus, MIT).
#include <random>
#include <deque>
#include "tb_ref.h"

static std::string g_dir = ".";

// ---------------------------------------------------------------- compare
struct Cmp {
    std::map<std::string, int64_t> counts;
    std::vector<std::string> first;
    int64_t total = 0, compares = 0;
    int64_t dots = 0;
    std::map<std::string, int64_t> cov;
    void chk(const char* name, int64_t got, int64_t exp, const Ref& r, int64_t tick) {
        compares++;
        if (got == exp) return;
        total++; counts[name]++;
        if (first.size() < 24) {
            char b[256]; snprintf(b, sizeof b, "%s: rtl=%lld ref=%lld at (line %d, dot %d) tick %lld", name, (long long)got, (long long)exp, r.line, r.dot, (long long)tick);
            first.push_back(b);
        }
    }
};

static void compare(Sim& s, Ref& r, Cmp& c) {
    auto* d = s.d;
    int64_t T = r.ticks;
    c.dots++;
    c.chk("dot", d->dot, r.dot, r, T);
    c.chk("line", d->line, r.line, r, T);
    c.chk("ale", d->ale, r.e_ale, r, T);
    c.chk("rd_n", d->rd_n, r.e_rd, r, T);
    c.chk("wr_n", d->wr_n, r.e_wr, r, T);
    c.chk("vaddr", d->vaddr, r.e_vaddr, r, T);
    c.chk("v", d->dbg_v, r.v, r, T);
    c.chk("t", d->dbg_t, r.t, r, T);
    c.chk("x", d->dbg_x, r.fx, r, T);
    c.chk("w", d->dbg_w, r.w, r, T);
    c.chk("vevt", d->dbg_vevt, r.e_vevt, r, T);
    c.chk("reload", d->dbg_reload, r.e_reload, r, T);
    c.chk("shift", d->dbg_shift, r.e_shift, r, T);
    c.chk("vbl", d->dbg_vbl, r.vbl, r, T);
    c.chk("hit", d->dbg_hit, r.hit, r, T);
    c.chk("ovf", d->dbg_ovf, r.ovf, r, T);
    c.chk("found", d->dbg_found, r.found, r, T);
    c.chk("spr0cur", d->dbg_spr0_cur, r.spr0cur, r, T);
    c.chk("oamaddr", d->dbg_oam_addr, r.oamaddr, r, T);
    c.chk("oambus", d->dbg_oam_bus, r.oambus, r, T);
    c.chk("oamrd", d->dbg_oam_rd, r.e_oamrd, r, T);
    c.chk("soam_we", d->dbg_soam_we, r.e_soam_we, r, T);
    if (r.e_soam_we) { c.chk("soam_wa", d->dbg_soam_wa, r.e_soam_wa, r, T); c.chk("soam_wd", d->dbg_soam_wd, r.e_soam_wd, r, T); }
    if (r.e_cap_valid) c.chk("cap", d->dbg_cap, r.e_cap, r, T);
    if (getenv("RP2_DBG") && d->col != r.e_col) {
        size_t n = r.idxh.size();
        fprintf(stderr, "COLDBG tick %lld (%d,%d): rtl col %d ref %d | ref idx[n-1..n-3]=%d %d %d rtl idx1=%d v=%04x refv=%04x mask=%02x pal ref=%d,%d,%d\n", (long long)T, r.line, r.dot, d->col, r.e_col,
                r.idxh[n-1], r.idxh[n-2], r.idxh[n-3], d->dbg_idx1, d->dbg_v, r.v, r.mask, r.pal[0], r.pal[1], r.pal[2]);
    }
    c.chk("col", d->col, r.e_col, r, T);
    c.chk("hblank", d->hblank, r.e_sync & 1, r, T);
    c.chk("vblank", d->vblank, (r.e_sync >> 1) & 1, r, T);
    c.chk("hsync", d->hsync, (r.e_sync >> 2) & 1, r, T);
    c.chk("vsync", d->vsync, (r.e_sync >> 3) & 1, r, T);
    c.chk("csync", d->csync, (r.e_sync >> 4) & 1, r, T);
    c.chk("int_n", d->int_n, !(r.vbl && (r.ctrl & 0x80) && r.vage >= r.NMI_DELAY), r, T);
    c.chk("ctrl", d->dbg_ctrl, r.ctrl, r, T);
    c.chk("mask", d->dbg_mask, r.mask, r, T);
    c.chk("rdbuf", d->dbg_rdbuf, r.rdbuf, r, T);
    c.chk("odd", d->dbg_odd, r.odd, r, T);
    c.chk("skip", d->dbg_skip, r.skip, r, T);
    c.chk("in_picture", d->in_picture, (r.line < 240 && r.dot >= 4 && r.dot <= 259), r, T);
}

// ---------------------------------------------------------------- random op generator
struct Gen {
    std::mt19937 rng;
    int mode, midw;
    std::deque<Op> q;
    bool frame_on = true;
    int zone_frame = -1;
    int hot[6];
    Gen(int seed, int mode_, int midw_) : rng(seed), mode(mode_), midw(midw_) {}
    int R(int n) { return (int)(rng() % (unsigned)n); }
    Op mk(int reg, bool read, uint8_t data) { Op o; o.reg = reg; o.read = read; o.data = data; return o; }
    uint8_t mask_value(bool on) {
        int m = R(256);
        m &= ~0x18;
        if (on) { int k = R(4); m |= (k == 0 ? 0x08 : k == 1 ? 0x10 : 0x18); }
        return m;
    }
    uint8_t oam_byte(int addr) {
        switch (addr & 3) {
            case 0: return R(3) ? (uint8_t)(hot[R(6)] + R(8)) : (uint8_t)R(256);
            case 1: return R(256);
            case 2: return R(256);
            default: return R(256);
        }
    }
    void queue_burst(int bytes, int start) {
        q.push_back(mk(3, false, start));
        bool bias = (start == 0) && (R(3) != 0);       // keep sprite 0 on screen so sprite-0 hits happen
        for (int i = 0; i < bytes; i++) {
            uint8_t b = oam_byte(start + i);
            if (bias && i == 0) b = 20 + R(150);
            if (bias && i == 3) b = R(200);
            q.push_back(mk(4, false, b));
        }
    }
    void fill_zone(const Ref& r) {
        // once per frame, when the PPU first enters the setup zone
        for (int i = 0; i < 6; i++) hot[i] = R(232);
        frame_on = (mode == 0) ? true : (mode == 1) ? false : (R(2) != 0);
        if (R(4) == 0) { q.push_back(mk(7, true, 0)); q.push_back(mk(7, true, 0)); }   // $2007 refill from v as rendering left it
        q.push_back(mk(1, false, 0x00));                       // rendering off first (as software does)
        q.push_back(mk(0, false, R(256) & 0xFB | 0x00));        // ctrl (increment bit cleared; set below sometimes)
        int rr = R(6);
        if (rr == 0) queue_burst(256, 0);
        else if (rr == 1) queue_burst(256, (R(64)) * 4);
        else if (rr == 2) queue_burst(256, R(256));             // unaligned start
        else queue_burst(64 + R(190), 0);
        // palette fill
        q.push_back(mk(2, true, 0));
        q.push_back(mk(6, false, 0x3F)); q.push_back(mk(6, false, 0x00));
        for (int i = 0; i < 32; i++) q.push_back(mk(7, false, R(64)));
        // VRAM read-back
        q.push_back(mk(6, false, 0x20 | R(4))); q.push_back(mk(6, false, R(256)));
        q.push_back(mk(7, true, 0)); q.push_back(mk(7, true, 0)); q.push_back(mk(7, true, 0));
        // palette read via $2007 (bypass)
        q.push_back(mk(6, false, 0x3F)); q.push_back(mk(6, false, R(32)));
        q.push_back(mk(7, true, 0)); q.push_back(mk(7, true, 0));
        // increment-by-32 variants
        q.push_back(mk(0, false, 0x04 | (R(256) & 0xFB)));
        q.push_back(mk(6, false, 0x20)); q.push_back(mk(6, false, R(256)));
        q.push_back(mk(7, false, R(256))); q.push_back(mk(7, true, 0));
        // final state: ctrl, scroll, mask
        q.push_back(mk(0, false, R(256) & 0xFB));
        q.push_back(mk(2, true, 0));
        q.push_back(mk(5, false, R(256))); q.push_back(mk(5, false, R(256)));
        if (R(3) == 0) { q.push_back(mk(6, false, R(256))); q.push_back(mk(6, false, R(256))); }
        q.push_back(mk(1, false, mask_value(frame_on)));
    }
    bool next(const Ref& r, Op& out, int64_t& gap) {
        gap = 12 + R(20);
        bool zone = r.line >= 243 && r.line <= 256;
        if (zone && zone_frame != frame_id) { zone_frame = frame_id; fill_zone(r); }
        if (!q.empty() && (zone || q.size() > 0) && r.line >= 243 && r.line <= 258) { out = q.front(); q.pop_front(); return true; }
        if (!q.empty() && !(r.line >= 243 && r.line <= 258)) { /* leftover queue: drop at the frame edge */ q.clear(); }
        if (!midw) { gap = 4000; return false; }
        if (r.line >= 243 && r.line <= 258) { gap = 200; return false; }
        gap = 40 + R(400);
        int k = R(100);
        if (k < 25) { out = mk(5, false, R(256)); }
        else if (k < 40) { out = mk(0, false, R(256) & 0xFB | (R(4) == 0 ? 4 : 0)); }
        else if (k < 50) { out = mk(6, false, R(256)); }
        else if (k < 60) { out = mk(2, true, 0); }
        else if (k < 70) { out = mk(4, R(2) != 0, R(256)); }
        else if (k < 78) { out = mk(7, R(2) != 0, R(256)); }
        else if (k < 84) { out = mk(3, false, R(256)); }
        else if (k < 92) { out = mk(R(8), true, 0); }
        else { out = mk(5, false, R(256)); }
        return true;
    }
    int frame_id = 0;
};

static bool op_phase_ok(const Sim& s, int64_t start, const Op& o) {
    int64_t e = start + EXEC_K - s.edge_n;
    int ph = (s.tph + (int)(e % 4)) & 3;
    if (ph == 3) return false;
    if ((o.reg == 3 || (o.reg == 4 && !o.read)) && ph == 2) return false;   // oam address -> sync read port needs 1 tick
    return true;
}

struct RunCfg { int seed, frames, mode, midw; int phase; };

// CHR look-ahead contract (la_addr / la_valid / la_cpu / cpu_rd): every pattern read (rd_n falling with vaddr < $2000)
// was announced earlier with the same address, la_cpu = cpu_rd of that read.  Lead = edges (master ticks) between the
// announcement and the start of the read.
struct LaTrack {
    struct Ann { int addr; int cpu; int64_t edge; };
    std::deque<Ann> ann, cpu_ann;     // render announcements (last 64); $2007 announcements (last 8, any age)
    int prev_rd = 1;
    int64_t reads[2] = {0, 0}, misses[2] = {0, 0}, late[2] = {0, 0}, min_lead[2] = {1 << 30, 1 << 30}, sum_lead[2] = {0, 0};
    int64_t post_reset = 0, start_edge = 0;      // reads in the first dot after reset release: nothing can precede them
    bool midw = false;                           // scenario has mid-frame CPU writes: late (re-announced) reads allowed
    void edge(Sim& s, Cmp& c, const Ref& r) {
        auto* d = s.d;
        int64_t e = s.edge_n;
        if (d->la_valid) {
            auto& q = d->la_cpu ? cpu_ann : ann;
            q.push_back({d->la_addr, d->la_cpu, e});
            if (q.size() > (d->la_cpu ? 8u : 64u)) q.pop_front();
        }
        if (prev_rd && !d->rd_n && d->vaddr < 0x2000) {
            int k = d->cpu_rd ? 1 : 0;
            reads[k]++;
            int64_t lead = -1;
            auto& q = k ? cpu_ann : ann;
            for (auto it = q.rbegin(); it != q.rend(); ++it)
                if (it->addr == d->vaddr && (k || e - it->edge <= 4 * 341)) { lead = e - it->edge; break; }
            if (lead >= 0 && lead < 8) {               // re-announced at the fetch's ALE dot (address changed by a CPU write)
                late[k]++;
                if (!midw) c.chk("la_late_without_cpu_write", 1, 0, r, r.ticks);
            }
            if (lead < 0 && e - start_edge <= 8) { post_reset++; reads[k]--; }
            else if (lead < 0) {
                misses[k]++; c.chk(k ? "la_cpu_miss" : "la_render_miss", 1, 0, r, r.ticks);
                if (getenv("RP2_LADBG") && misses[k] <= 12) {
                    fprintf(stderr, "LAMISS %s (%d,%d) read %04x ctrl %02x mask %02x | last:", k ? "cpu" : "render", r.line, r.dot, d->vaddr, r.ctrl, r.mask);
                    int n = 0;
                    for (auto it = ann.rbegin(); it != ann.rend() && n < 4; ++it, ++n) fprintf(stderr, " %04x%s@-%lld", it->addr, it->cpu ? "c" : "", (long long)(e - it->edge));
                    fprintf(stderr, "\n");
                }
            }
            else { if (lead < min_lead[k]) min_lead[k] = lead; sum_lead[k] += lead; }
        }
        prev_rd = d->rd_n;
    }
};
static LaTrack g_la;

static int run_timing(const Table& tb, RunCfg rc, Cmp& cmp, bool verbose) {
    Sim* sp = new Sim; Sim& s = *sp;
    // external memory: random contents (pattern / nametable)
    std::mt19937 mr(rc.seed * 7919 + 13);
    for (int i = 0; i < 16384; i++) s.mem[i] = mr() & 0xFF;
    // make some pattern bytes sparse so transparent pixels occur
    for (int i = 0; i < 0x2000; i++) if ((mr() & 3) == 0) s.mem[i] = 0;
    Ref r(MODEL_N, &tb, s.mem);
    Gen g(rc.seed, rc.mode, rc.midw);
    for (int i = 0; i < 8; i++) s.edge();
    s.release_reset();
    g_la.ann.clear(); g_la.cpu_ann.clear(); g_la.prev_rd = 1; g_la.start_edge = s.edge_n; g_la.midw = rc.midw != 0;
    int64_t next_start = 0;
    std::vector<Op*> live;
    int64_t target_dots = (int64_t)(rc.frames + 1) * 89342;
    Op* pending = nullptr;
    int last_frame_line = 0;
    while (r.ticks < target_dots) {
        // op generation
        if (!pending && s.edge_n >= next_start) {
            Op o; int64_t gap;
            if (g.next(r, o, gap)) {
                int64_t st = s.edge_n;
                for (int k = 0; k < 8 && !op_phase_ok(s, st, o); k++) st++;
                Op* p = new Op(o); p->start = st; s.ops.push_back(p); pending = p; live.push_back(p);
            }
            next_start = s.edge_n + gap;
        }
        bool tick = s.edge();
        g_la.edge(s, cmp, r);
        int64_t en = s.edge_n - 1;
        if (tick) {
            bool ph_ = r.hit, po_ = r.ovf;
            r.step();
            if (!ph_ && r.hit) cmp.cov["sprite0_hit_set"]++;
            if (!po_ && r.ovf) cmp.cov["overflow_set"]++;
            if (r.skip) cmp.cov["odd_frame_skip"]++;
            if (r.dot == 257 && r.line < 240 && r.rend()) { cmp.cov["rendered_lines"]++; if (r.found == 8) cmp.cov["lines_8_sprites"]++; if (r.spr0cur) cmp.cov["lines_spr0_in_range"]++; if (r.found == 0) cmp.cov["lines_0_sprites"]++; }
            if (r.e_vevt & 4) cmp.cov["hori_copy"]++;
            if (r.e_vevt & 8) cmp.cov["vert_copy"]++;
            if (r.e_vevt & 2) cmp.cov["inc_y"]++;
            if (r.line == 241 && r.dot == 1) cmp.cov["vbl_set"]++;
            if (r.line == 241 && r.dot == 1 && !r.vbl) cmp.cov["vbl_set_suppressed"]++;
            if (r.line == 0 && r.dot == 0 && last_frame_line != 0) g.frame_id++;
            last_frame_line = r.line == 0 && r.dot == 0 ? 0 : 1;
        }
        for (Op* o : live) {
            if (o->done && o->tag == 2) continue;
            if (en == o->start + 5 && o->read) {
                cmp.chk("dout", s.d->dout, o->exp, r, r.ticks);
            }
            if (en == o->start + EXEC_K) {
                if (o->read) o->exp = r.read_val(o->reg);
                if (r.rend() && Ref::vis_line(r.line)) cmp.cov["cpu_ops_while_rendering"]++;
                if (r.rend() && Ref::vis_line(r.line) && o->reg == 7) cmp.cov["2007_while_rendering"]++;
                if (o->reg == 5 || o->reg == 6) if (r.rend() && Ref::vis_line(r.line)) cmp.cov["scroll_writes_while_rendering"]++;
                cmp.cov["cpu_ops"]++;
                r.cpu(*o); o->tag = 2;
                if (pending == o) pending = nullptr;
            }
        }
        if (!live.empty() && live.front()->tag == 2) { delete live.front(); live.erase(live.begin()); s.ops.erase(s.ops.begin()); }
        if (s.tph == 3 && r.have_started && r.ticks > 2) compare(s, r, cmp);
    }
    if (verbose) printf("  scenario seed %d frames %d mode %d midw %d: %lld dots compared\n", rc.seed, rc.frames, rc.mode, rc.midw, (long long)cmp.dots);
    delete sp;
    return 0;
}

#include "tb_directed.h"

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    const char* dir = getenv("RP2_VERIFY_DIR");
    g_dir = dir ? dir : ".";
    std::string mode = argc > 1 ? argv[1] : "timing";
    bool quick = argc > 2 && std::string(argv[2]) == "quick";
    Table tb;
    if (!tb.load(g_dir)) { fprintf(stderr, "cannot load timing tables from %s\n", g_dir.c_str()); return 2; }
    if (mode == "directed") return run_directed(tb);
    // timing suite
    Cmp cmp;
    struct { int mode, midw, frames; } cfgs[] = {
        {0, 0, 3}, {1, 0, 2}, {2, 0, 5}, {0, 1, 3}, {2, 1, 5}, {1, 1, 2}, {0, 1, 3}, {2, 1, 4},
        {0, 0, 6}, {0, 1, 6}, {2, 0, 6}, {2, 1, 6}, {0, 1, 8}, {0, 0, 8}, {2, 1, 8}, {0, 1, 8}
    };
    int ncfg = quick ? 4 : 16;
    const int quick_set[4] = {0, 1, 2, 3};                     // quick includes a mid-frame-write scenario (3)
    int64_t frames_total = 0;
    for (int j = 0; j < ncfg; j++) {
        int i = quick ? quick_set[j] : j;
        RunCfg rc{1000 + i * 17, cfgs[i].frames, cfgs[i].mode, cfgs[i].midw, 0};
        run_timing(tb, rc, cmp, true);
        frames_total += cfgs[i].frames + 1;
    }
    printf("MODEL %d: %d scenarios, %lld frames (incl. warm-up), %lld dots compared, %lld field compares, %lld mismatches\n",
           MODEL_N, ncfg, (long long)frames_total, (long long)cmp.dots, (long long)cmp.compares, (long long)cmp.total);
    for (int k = 0; k < 2; k++)
        printf("  look-ahead %-7s reads %lld, misses %lld, late %lld, min lead %lld ticks, mean lead %.1f ticks\n", k ? "$2007" : "render",
               (long long)g_la.reads[k], (long long)g_la.misses[k], (long long)g_la.late[k], (long long)(g_la.reads[k] ? g_la.min_lead[k] : 0),
               g_la.reads[k] > g_la.misses[k] ? (double)g_la.sum_lead[k] / (double)(g_la.reads[k] - g_la.misses[k]) : 0.0);
    printf("  look-ahead post-reset reads (first dot after reset release, not counted) %lld\n", (long long)g_la.post_reset);
    for (auto& kv : cmp.cov) printf("  coverage %-30s %lld\n", kv.first.c_str(), (long long)kv.second);
    for (auto& kv : cmp.counts) printf("  mismatch %-10s %lld\n", kv.first.c_str(), (long long)kv.second);
    for (auto& f : cmp.first) printf("  first: %s\n", f.c_str());
    return cmp.total ? 1 : 0;
}
