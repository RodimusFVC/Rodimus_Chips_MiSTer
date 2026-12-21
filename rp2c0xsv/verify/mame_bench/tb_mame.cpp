// tb_mame: function oracle.  rp2c0xsv (Verilator) vs MAME's ppu2c0x (verbatim, verify/mame/) on the palette index of
// every visible pixel, per frame.  Own code (Copyright (C) 2026 Rodimus, MIT).
//   usage: tb_mame [frames] [seed] [midframe 0|1]
// Register writes: whole-frame state in VBL (both models get the same op stream), and, with midframe=1, a few mid-frame
// writes whose effect is the same on a per-scanline model: a $2006 pair in dots 262-276 of line L-1 (a split), PPUMASK
// bits 0/1/2/5/6/7 at dot 270 of line L-1, PPUCTRL sprite-table / sprite-size bits at dot 12 of line L-1 (the MAME side
// is written after its line L-1 tick).  MAME renders line L at the end of line L and the RTL at dots 4-259 of line L.
#include "tb_common.h"
#include "ref_ppu.h"
#include <random>
#include <map>

#ifndef MODEL_N
#define MODEL_N 1
#endif

struct Ev { int frame, line, dot, slot, reg; bool rd; uint8_t data; bool started = false, applied = false; };

struct FrameSt {
    uint8_t oam[256]; uint8_t ctrl = 0, mask = 0;
    uint8_t mask_l[240], ctrl_l[240];
    bool valid = false;
};

static std::mt19937 rng;
static int R(int n) { return (int)(rng() % (unsigned)n); }

static int PXOFF = getenv("MB_PXOFF") ? atoi(getenv("MB_PXOFF")) : 0;
static uint8_t pal192[192];         // 0xC0 bytes
static uint8_t mmem[16384];

static int phys(int reg) { return (MODEL_N >= 3 && MODEL_N <= 6 && reg < 2) ? (reg ^ 1) : reg; }

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    int nframes = argc > 1 ? atoi(argv[1]) : 100;
    int seed = argc > 2 ? atoi(argv[2]) : 1;
    int midframe = argc > 3 ? atoi(argv[3]) : 0;
    bool verbose = getenv("MB_VERBOSE") != nullptr;
    rng.seed(seed);
    for (int i = 0; i < 192; i++) pal192[i] = R(8);
    static const int mtype[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    void* mp = ref_new(mtype[MODEL_N], pal192);
    ref_set_identity(true);
    ref_set_bus([](uint32_t a) -> uint8_t { return mmem[a & 0x3FFF]; }, [](uint32_t a, uint8_t d) { mmem[a & 0x3FFF] = d; });

    Sim s;
    s.release_reset();
    std::vector<Ev> evs;
    FrameSt cur, nxt;
    memset(cur.oam, 0, 256); memset(nxt.oam, 0, 256);
    int cur_frame = 0, prev_line = 0, gen_for = -1;
    int64_t next_start = 0;
    std::vector<Op*> live;
    static uint16_t rtl_px[240][256];
    int64_t mism = 0, cmp = 0, rowsbad = 0, rows = 0, pending_n = 0;
    std::map<std::string, int64_t> cls;
    std::vector<std::string> firsts;
    int64_t frames_cmp = 0, nmi0 = 0;
    std::vector<int> mame_nmi;

    auto mame_apply = [&](Ev& e) {
        if (e.rd) (void)ref_read(mp, e.reg); else ref_write(mp, e.reg, e.data);
        e.applied = true;
    };
    auto fill_mem = [&]() {
        int mode = R(4);
        for (int a = 0; a < 0x2000; a += 16) {
            int t = R(8);
            for (int b = 0; b < 16; b++) {
                uint8_t lo = R(256), hi = R(256);
                if (mode == 1) { lo &= R(256); hi &= R(256); }
                if (t == 0) { lo = 0; hi = 0; }
                if (t == 1) { lo = 0xFF; hi = 0xFF; }
                if (t == 2) { lo = (b & 1) ? 0xFF : 0x00; hi = 0; }
                mmem[a + b] = (b < 8) ? lo : hi;       // keep planes independent bytes
                (void)hi;
            }
        }
        for (int a = 0x2000; a < 0x3000; a++) mmem[a] = (mode == 2 && (a & 0x3FF) < 0x3C0) ? R(4) : R(256);
        if (getenv("MB_FILL")) { for (int q = 0; q < 0x3000; q++) mmem[q] = 0; for (int q = 0; q < 0x2000; q += 16) { mmem[q] = 0xAA; mmem[q+1]=0xAA; mmem[q+8] = (getenv("MB_FILL")[0]=='2') ? 0xCC : 0; } }
        if (getenv("MB_FILL") && getenv("MB_FILL")[0]=='3') { for (int q = 0; q < 0x2000; q += 16) for (int r = 0; r < 8; r++) { mmem[q+r] = getenv("MB_FILL")[1] ? (getenv("MB_P0") ? (uint8_t)strtol(getenv("MB_P0"),0,16) : 0xAA) : ((r & 1) ? 0xFF : 0); mmem[q+8+r] = getenv("MB_FILL")[1] ? (getenv("MB_P1") ? (uint8_t)strtol(getenv("MB_P1"),0,16) : 0xCC) : ((r & 2) ? 0xFF : 0); } }
        if (getenv("MB_ALT")) { for (int q = 16; q < 32; q++) mmem[q] = (q & 8) ? 0xFF : (uint8_t)strtol(getenv("MB_ALT"),0,16); for (int q = 0x2000; q < 0x23C0; q++) mmem[q] = (q & 1); for (int q = 0x23C0; q < 0x2400; q++) mmem[q] = 0; }
        memcpy(s.mem, mmem, 0x3000);
    };
    auto gen_frame = [&](int f) {
        // setup for frame f+1, in the VBL of frame f
        fill_mem();
        FrameSt& n = nxt;
        int hot[4]; for (int i = 0; i < 4; i++) hot[i] = R(225);
        for (int i = 0; i < 64; i++) {
            uint8_t y = (R(3) ? hot[R(4)] + R(6) : R(256));
            if (i == 0 && R(2)) y = 8 + R(200);
            uint8_t xx = R(8) == 0 ? (R(2) ? R(9) : 248 + R(8)) : R(256);
            if (R(40) == 0) xx = 254;
            n.oam[i*4+0] = y; n.oam[i*4+1] = R(256); n.oam[i*4+2] = R(256); n.oam[i*4+3] = xx;
        }
        if (getenv("MB_NOSPR")) for (int i = 0; i < 64; i++) n.oam[i*4] = 0xFF;
        int ntbits = getenv("MB_NOSCROLL") ? 0 : R(4);
        uint8_t ctrl = (uint8_t)((R(2) ? 0x08 : 0) | (R(2) ? 0x10 : 0) | (R(2) ? 0x20 : 0) | ntbits);
        int mode = R(100);
        uint8_t en = mode < 60 ? 0x18 : mode < 72 ? 0x08 : mode < 84 ? 0x10 : 0x00;
        uint8_t mask = (uint8_t)((R(256) & ~0x18) | en);
        if (R(3) == 0) mask |= 0x06;                     // both left columns shown more often
        if (getenv("MB_MASK")) mask = (uint8_t)strtol(getenv("MB_MASK"), 0, 16);
        if (getenv("MB_CTRL")) ctrl = (uint8_t)strtol(getenv("MB_CTRL"), 0, 16);
        n.ctrl = ctrl; n.mask = mask;
        int base = 243 * 341;
        (void)base;
        int line = 243, dot = 0;
        auto add = [&](int reg, bool rd, int data) { evs.push_back({f, line, dot, -1, phys(reg), rd, (uint8_t)data}); };
        add(1, false, 0x00);
        add(6, false, 0x3F); add(6, false, 0x00);
        for (int i = 0; i < 32; i++) add(7, false, R(256));
        add(3, false, 0x00);
        int oam_n = 256;
        for (int i = 0; i < oam_n; i++) add(4, false, n.oam[i]);
        add(2, true, 0);                                  // reset the write toggle
        int sx = getenv("MB_NOSCROLL") ? 0 : R(256), sy = getenv("MB_NOSCROLL") ? 0 : R(240);
        add(5, false, sx); add(5, false, sy);
        add(0, false, ctrl & 0xFB);                       // after the $2006/$2005 writes: the nametable bits of t come from here
        bool pal_show = (en == 0) && R(2);
        if (pal_show) { add(6, false, 0x3F); add(6, false, R(256)); }
        line = 255; dot = 0;
        add(1, false, mask);
        // mid-frame events of frame f+1
        for (int l = 0; l < 240; l++) { n.mask_l[l] = mask; n.ctrl_l[l] = ctrl & 0xFB; }
        if (midframe && !pal_show) {
            int nm = 1 + R(3);
            uint8_t m = mask, c = ctrl & 0xFB;
            // phase 3: the events are drawn first and sorted by line, so that the per-line "intended" mask / ctrl (mask_l, ctrl_l)
            // follows the order in which the writes really happen (before, an event drawn later with an earlier line made the
            // intended state wrong for the lines after the other event: 3 bench-artefact mismatch classes in 200-frame runs)
            std::vector<std::pair<int,int>> lt;
            for (int k = 0; k < nm; k++) { int L0 = 8 + R(220); int ty = R(3); lt.push_back({L0, ty}); }
            std::stable_sort(lt.begin(), lt.end());
            for (int k = 0; k < nm; k++) {
                int L = lt[k].first;                 // line whose render sees the change
                int type = lt[k].second;
                int fr = f + 1;
                (void)0;
                if (getenv("MB_EV")) printf("  EV frame %d line %d type %d (k %d of %d)\n", fr, L, type, k, nm);
                if (type == 0) {
                    int hi = R(0x40), lo = R(256);
                    evs.push_back({fr, L - 1, 262, L, phys(6), false, (uint8_t)hi});
                    evs.push_back({fr, L - 1, 276, L, phys(6), false, (uint8_t)lo});
                } else if (type == 1) {
                    m = (m & 0x18) | (R(256) & ~0x18);
                    evs.push_back({fr, L - 1, 270, L, phys(1), false, m});
                    for (int l = L; l < 240; l++) n.mask_l[l] = m;
                } else {
                    c = (c & ~0x28) | (R(2) ? 0x08 : 0) | (R(2) ? 0x20 : 0);
                    evs.push_back({fr, L - 1, 12, L, phys(0), false, c});
                    for (int l = L; l < 240; l++) n.ctrl_l[l] = c;
                }
            }
            // the mid-frame events of one frame must run in time order, one op at a time
            std::vector<Ev> mine;
            std::vector<Ev> rest;
            for (auto& e : evs) (e.frame == f + 1 ? mine : rest).push_back(e);
            std::stable_sort(mine.begin(), mine.end(), [](const Ev& a, const Ev& b) { return a.line != b.line ? a.line < b.line : a.dot < b.dot; });
            evs = rest; for (auto& e : mine) evs.push_back(e);
        }
        n.valid = true;
    };

    auto classify = [&](int y, int x, uint16_t r, uint32_t m, const FrameSt& F) -> std::string {
        char b[160];
        int ctl = F.ctrl_l[y], msk = F.mask_l[y];
        int size = (ctl & 0x20) ? 16 : 8, cnt = 0, s0 = 0;
        for (int i = 0; i < 64; i++) {
            int yy = F.oam[i*4] + 1;
            if (yy <= y && y < yy + size) { cnt++; if (i == 0) s0 = 1; }
        }
        int s0x254 = (F.oam[3] == 254);
        snprintf(b, sizeof b, "bg%d spr%d clipBG%d clipSP%d x%s cnt%s s0in%d s0x254=%d",
            (msk >> 3) & 1, (msk >> 4) & 1, !((msk >> 1) & 1), !((msk >> 2) & 1), x < 8 ? "<8" : x > 247 ? ">247" : "mid", cnt > 8 ? ">8" : cnt ? "1-8" : "0", s0, s0x254);
        (void)r; (void)m;
        return b;
    };

    // ---------------------------------------------------------------- run
    int64_t edges = 0;
    int rtl_wait = 0;
    (void)rtl_wait;
    int mame_cnt = ref_scanline(mp);
    int ref_frame_ticks = 0;
    (void)ref_frame_ticks;
    int64_t limit = (int64_t)(nframes + 3) * 262 * 341 * 4 + 400000;
    while (cur_frame < nframes + 2 && edges < limit) {
        bool tick = s.edge();
        edges++;
        int line = s.d->line, dot = s.d->dot;
        if (tick) {
            if (line < prev_line) {                       // frame wrap
                cur_frame++; cur = nxt;
                if (getenv("MB_STATE")) { int mv, mt, mx, mw; ref_scroll(mp, &mv, &mt, &mx, &mw);
                    printf("FRAME %d: rtl mask %02x ctrl %02x v %04x t %04x x %d w %d | mame v %04x t %04x x %d w %d\n", cur_frame, s.d->dbg_mask, s.d->dbg_ctrl, s.d->dbg_v, s.d->dbg_t, s.d->dbg_x, s.d->dbg_w, mv, mt, mx, mw); }
            }
            prev_line = line;
            if (line == 241 && gen_for != cur_frame) { gen_for = cur_frame; gen_frame(cur_frame); }
            if (getenv("MB_PROBE") && cur_frame == atoi(getenv("MB_PROBE")) && (line == 5 || line == 100) && (dot == 0 || dot == 100 || dot == 300))
                printf("PROBE f%d (%d,%d) v %04x mask %02x ctrl %02x vaddr %04x rd_n %d col %02x\n", cur_frame, line, dot, s.d->dbg_v, s.d->dbg_mask, s.d->dbg_ctrl, s.d->vaddr, s.d->rd_n, s.d->col);
            if (s.d->in_picture && line < 240 && dot - 4 - PXOFF >= 0) rtl_px[line][dot - 4 - PXOFF] = (uint16_t)(s.d->col | (s.d->emph << 6));
            if (dot >= 261 && ref_scanline(mp) == line) {
                int L = line;
                // MAME events due before this tick
                for (auto& e : evs) if (e.started && !e.applied && e.slot >= 0 && e.slot <= ref_scanline(mp)) mame_apply(e);
                { int nb = ref_nmi_count(); ref_tick(mp);
                  if (ref_nmi_count() != nb) { mame_nmi.push_back(ref_scanline(mp)); if (getenv("MB_NMI")) printf("NMI mame after tick of line %d: scanline now %d\n", L, ref_scanline(mp)); } }
                if (L < 240 && cur.valid && cur_frame >= 1) {
                    const uint32_t* row = ref_row(mp, L);
                    rows++; bool bad = false;
                    if (getenv("MB_DUMP") && L < atoi(getenv("MB_DUMP")) && cur_frame == (getenv("MB_DUMPF") ? atoi(getenv("MB_DUMPF")) : 1)) { printf("L%d R:", L); for (int x = 0; x < 40; x++) printf(" %02x", rtl_px[L][x]); { int t=mmem[0x2003]; printf("\nNT3=%02x p0=%02x p1=%02x at=%02x", t, mmem[t*16], mmem[t*16+8], mmem[0x23C0]); } printf("\nL%d M:", L); for (int x = 0; x < 40; x++) printf(" %02x", row[x]); printf("\n"); }
                    for (int x = 0; x < 256; x++) {
                        cmp++;
                        if (row[x] != rtl_px[L][x]) {
                            mism++; bad = true;
                            if (getenv("MB_XH")) cls[std::string("xmod ")+char('0'+(x&7))]++;
                            std::string c = classify(L, x, rtl_px[L][x], row[x], cur);
                            cls[c]++;
                            if (getenv("MB_CLS") && c.find(getenv("MB_CLS")) != std::string::npos) printf("  MIS frame %d line %d x %d rtl %03x mame %03x : %s\n", cur_frame, L, x, rtl_px[L][x], row[x], c.c_str());
                            if (getenv("MB_SPR")) {
                                const FrameSt& F = cur;
                                printf("  SPR frame %d line %d x %d rtl %03x mame %03x, ctrl %02x; sprites on the line (OAM order):\n", cur_frame, L, x, rtl_px[L][x], row[x], F.ctrl);
                                for (int i = 0, n = 0; i < 64 && n < 10; i++) { int yy = F.oam[i*4] + 1; if (yy <= L && L < yy + 8) { n++;
                                    printf("    #%d y %d tile %02x attr %02x x %d%s\n", i, F.oam[i*4], F.oam[i*4+1], F.oam[i*4+2], F.oam[i*4+3], (x >= F.oam[i*4+3] && x < F.oam[i*4+3] + 8) ? "  <- covers x" : ""); } }
                            }
                            if (firsts.size() < 12) { char b[128]; snprintf(b, sizeof b, "frame %d line %d x %d rtl %03x mame %03x : ", cur_frame, L, x, rtl_px[L][x], row[x]); firsts.push_back(b + c); }
                        }
                    }
                    if (bad) rowsbad++;
                    if (L == 239 && cur.valid) frames_cmp++;
                }
                for (auto& e : evs) if (e.started && !e.applied && e.slot >= 0 && e.slot <= ref_scanline(mp)) mame_apply(e);
            }
        }
        // retire finished ops
        for (size_t i = 0; i < live.size();) { if (live[i]->done) { auto& v = s.ops; for (size_t j = 0; j < v.size(); j++) if (v[j] == live[i]) { v.erase(v.begin() + j); break; } delete live[i]; live.erase(live.begin() + i); } else i++; }
        // start the next due event (one op at a time, one CPU cycle = 12 edges apart)
        if (s.edge_n >= next_start) {
            for (auto& e : evs) {
                if (e.started) continue;
                bool due = e.frame < cur_frame || (e.frame == cur_frame && (line > e.line || (line == e.line && dot >= e.dot)));
                if (!due) break;
                Op* o = new Op; o->start = s.edge_n; o->reg = e.reg; o->read = e.rd; o->data = e.data;
                s.ops.push_back(o); live.push_back(o);
                e.started = true; next_start = s.edge_n + 12;
                if (e.slot < 0) mame_apply(e);
                break;
            }
        }
        // drop finished events occasionally
        if ((edges & 0xFFFF) == 0) { size_t k = 0; while (k < evs.size() && evs[k].started && evs[k].applied) k++; if (k) evs.erase(evs.begin(), evs.begin() + k); }
    }
    pending_n = 0; for (auto& e : evs) if (!e.started) pending_n++;
    printf("MODEL %d seed %d midframe %d: %d frames compared (%lld rows, %lld pixels), %lld mismatching pixels in %lld rows; %lld events unstarted\n",
        MODEL_N, seed, midframe, (int)frames_cmp, (long long)rows, (long long)cmp, (long long)mism, (long long)rowsbad, (long long)pending_n);
    for (auto& f : firsts) printf("  %s\n", f.c_str());
    for (auto& kv : cls) printf("  class %-80s %lld\n", kv.first.c_str(), (long long)kv.second);
    (void)verbose; (void)nmi0;
    return mism != 0;
}
