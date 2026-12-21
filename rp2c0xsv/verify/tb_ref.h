// rp2c0xsv timing oracle: a dot-level behavioural model written from the NESdev pages (via verify/timing_table.csv
// for the per-dot schedule, and the page pseudo-code for v / sprite evaluation / pixel rules).  It is driven with
// the same CPU ops as the RTL and compared per dot window.  Own code (Copyright (C) 2026 Rodimus, MIT).
#pragma once
#include "tb_common.h"

struct Ref {
    int MODEL;
    const Table* tb;
    uint8_t* mem;
    // parameters mirrored from the RTL defaults
    int MASK_DELAY = 1, NMI_DELAY = 0, WARMUP = 1;

    // position
    int line = 0, dot = 0; bool odd = false, skip = false;
    // registers
    uint16_t v = 0, t = 0; uint8_t fx = 0; bool w = false;
    uint8_t ctrl = 0, mask = 0; int shbg[3] = {0, 0, 0}, shspr[3] = {0, 0, 0};
    uint8_t oam[256], soam[32]; uint8_t oamaddr = 0;
    bool vbl = false, hit = false, ovf = false, ireset = true, supp = false; int vage = 0;
    uint8_t rdbuf = 0; int vp1 = 0, vp2 = 0;
    uint8_t pal[32];
    uint8_t io = 0;
    // $2007 transaction
    bool txreq = false, txrw = false; uint16_t txaddr = 0; uint8_t txdata = 0; int txstate = 0;
    // bus expectation for the current window
    bool e_ale = false, e_rd = true, e_wr = true; uint16_t e_vaddr = 0; uint16_t bus_addr = 0;
    // BG
    uint8_t ntb = 0, ptlo = 0, pthi = 0; int atb = 0;
    uint16_t bglo = 0, bghi = 0; uint16_t atlo = 0, athi = 0;
    // sprites
    uint8_t sx[8], slo[8], shi[8]; int spal[8], sprio[8]; uint8_t sptlo = 0;
    bool spr0cur = false, spr0next = false;
    // eval
    int ev_state = 0, ev_n = 0, ev_m = 0, ev_ptr = 0, ev_copy = 0, found = 0; bool ev_first = false; uint8_t evb = 0; uint8_t oambus = 0;
    // pixel history: idx per absolute dot
    std::vector<uint8_t> idxh;
    // pending capture from previous dot
    std::string pcap; int pdot = 0;
    // expected outputs sampled by the compare
    uint8_t e_col = 0;
    int e_vevt = 0; bool e_reload = false, e_shift = false;
    bool e_soam_we = false; int e_soam_wa = 0, e_soam_wd = 0;
    bool e_oamrd = false;
    uint8_t e_cap = 0; bool e_cap_valid = false;
    uint8_t e_sync = 0;
    int64_t ticks = 0;
    bool have_started = false;

    void reset(bool por) {
        line = 0; dot = 0; odd = false; skip = false;
        ctrl = 0; mask = 0; t = 0; fx = 0; w = false; rdbuf = 0;
        for (int i = 0; i < 3; i++) shbg[i] = shspr[i] = 0;
        ireset = (WARMUP != 0); supp = false; vage = 0; vp1 = vp2 = 0; txreq = false; txstate = 0;
        e_ale = false; e_rd = true; e_wr = true;
        ev_state = 0; ev_copy = 0; found = 0; ev_ptr = 0; spr0cur = spr0next = false;
        for (int i = 0; i < 8; i++) { sx[i] = slo[i] = shi[i] = 0; spal[i] = sprio[i] = 0; }
        pcap = ""; idxh.assign(4, 0);
        if (por) { v = 0; oamaddr = 0; vbl = hit = ovf = false; io = 0; ntb = 0; bglo = bghi = atlo = athi = 0; }
    }
    Ref(int model, const Table* t_, uint8_t* m) : MODEL(model), tb(t_), mem(m) {
        memset(oam, 0, sizeof oam); memset(soam, 0, sizeof soam); memset(pal, 0, sizeof pal);
        memset(sx, 0, sizeof sx); memset(slo, 0, sizeof slo); memset(shi, 0, sizeof shi);
        for (int i = 0; i < 8; i++) { spal[i] = sprio[i] = 0; }
        reset(true);
    }

    bool en_bg() const { return MASK_DELAY == 0 ? (mask >> 3) & 1 : shbg[MASK_DELAY - 1]; }
    bool en_spr() const { return MASK_DELAY == 0 ? (mask >> 4) & 1 : shspr[MASK_DELAY - 1]; }
    bool rend() const { return en_bg() || en_spr(); }

    static bool vis_line(int l) { return l < 240 || l == 261; }

    uint8_t id_val() const { return MODEL == 3 ? 0x1B : MODEL == 4 ? 0x3D : MODEL == 5 ? 0x1C : 0x1B; }
    uint8_t id_mask() const { return MODEL == 4 ? 0x3F : 0x1F; }
    int reg_eff(int a) const { if (MODEL >= 3) a ^= ((a & 3) == 0) ? 1 : 0; return a; }   // A0' = A0 xor (A1 nor A2)

    // ------------------------------------------------------------- helpers (page pseudo-code)
    static uint16_t inc_coarse_x(uint16_t v) {
        if ((v & 0x001F) == 31) { v &= ~0x001F; v ^= 0x0400; } else v += 1; return v;
    }
    static uint16_t inc_y(uint16_t v) {
        if ((v & 0x7000) != 0x7000) v += 0x1000;
        else {
            v &= ~0x7000; int y = (v & 0x03E0) >> 5;
            if (y == 29) { y = 0; v ^= 0x0800; } else if (y == 31) y = 0; else y += 1;
            v = (v & ~0x03E0) | (y << 5);
        }
        return v;
    }
    static int pal_idx(int i) { return (i & 3) == 0 ? (i & 0x0F) : i; }
    bool in_range(uint8_t y, int ln) const { int d = ln - y; return d >= 0 && d < ((ctrl & 0x20) ? 16 : 8); }   // no wrap-around: Y=$EF-$FF hides a sprite

    uint8_t status_val() const {
        uint8_t s = (vbl << 7) | (hit << 6) | (ovf << 5) | (io & 0x1F);
        if (MODEL >= 3) s = (s & ~id_mask()) | (id_val() & id_mask());
        return s;
    }
    uint8_t read_val(int a) {
        int r = reg_eff(a);
        bool rv = rend() && vis_line(line);
        switch (r) {
            case 2: return status_val();
            case 4: return rv ? oambus : ((oamaddr & 3) == 2 ? (oam[oamaddr] & 0xE3) : oam[oamaddr]);
            case 7: return ((v & 0x3F00) == 0x3F00) ? ((io & 0xC0) | (pal[pal_idx(v & 31)] & ((mask & 1) ? 0x30 : 0x3F))) : rdbuf;
            default: return io;
        }
    }

    // ------------------------------------------------------------- one dot tick
    void step() {
        ticks++;
        int rendNow = rend();
        // next position
        int nl = line, nd = dot + 1; bool nodd = odd, nskip = false;
        if (MODEL == 0 && odd && rendNow && line == 261 && dot == 339) { nd = 0; nl = 0; nodd = !odd; nskip = true; }
        else if (dot == 340) { nd = 0; if (line == 261) { nl = 0; nodd = !odd; } else nl = line + 1; }
        const Row& R = tb->row(nl, nd, rendNow);
        bool nvis = vis_line(nl); bool nfetch = nvis && rendNow;
        // mask delay chain (old values used above)
        int bg0 = (mask >> 3) & 1, sp0 = (mask >> 4) & 1;
        e_vevt = 0; e_reload = false; e_shift = false; e_soam_we = false; e_oamrd = false; e_cap_valid = false;
        bool suppPrev = supp_prev;
        bool vbl_old = vbl;

        // ---- capture of the previous dot's RD
        uint16_t prev_bus = bus_addr; uint8_t data = mem[prev_bus & 0x3FFF];
        uint8_t hi_now = pthi;
        int pgrp = ((pdot - 257) >> 3) & 7;
        if (pcap == "BG_NT" || pcap == "NT_ONLY") { ntb = data; e_cap = data; e_cap_valid = true; }
        else if (pcap == "BG_AT") { int sh = ((v >> 4) & 4) | (v & 2); atb = (data >> sh) & 3; e_cap = data; e_cap_valid = true; }
        else if (pcap == "BG_PTLO") { ptlo = data; e_cap = data; e_cap_valid = true; }
        else if (pcap == "BG_PTHI") { pthi = data; hi_now = data; e_cap = data; e_cap_valid = true; }
        else if (pcap == "SPR_PTLO") { sptlo = data; e_cap = data; e_cap_valid = true; }
        else if (pcap == "SPR_PTHI") {
            e_cap = data; e_cap_valid = true;
            uint8_t attr = soam[pgrp * 4 + 2];
            bool valid = pgrp < found && line != 261;
            uint8_t lo = valid ? sptlo : 0, hi = valid ? data : 0;
            if (valid && (attr & 0x40)) { auto rv = [](uint8_t b) { uint8_t r = 0; for (int i = 0; i < 8; i++) if (b & (1 << i)) r |= 0x80 >> i; return r; }; lo = rv(lo); hi = rv(hi); }
            slo[pgrp] = lo; shi[pgrp] = hi;
        }
        pcap = "";

        uint16_t vold = v;     // fetch addresses of this dot use v as it was before this tick's updates
        // ---- delayed $2006 load
        if (vp2) { v = t; vp2 = 0; }
        if (vp1) { vp2 = 1; vp1 = 0; }

        // ---- flags
        position_set(nl, nd, nodd, nskip);   // updates line/dot/odd/skip
        if (line == 241 && dot == 1) { if (!suppPrev) { vbl = true; vage = 0; } }
        if (line == 261 && dot == 1) { vbl = hit = ovf = false; if (!in_reset_hold) ireset = false; }
        if (vbl) { if (vbl_old && vage < 3) vage++; } else vage = 0;

        // ---- pixel pipeline
        uint8_t idx_new = 0;
        bool picwin = line < 240 && dot >= 2 && dot <= 257 && rendNow;
        int enbg = en_bg(), enspr = en_spr();
        if (picwin) {
            int x = dot - 2; int bgp = 0, bgpal = 0;
            if (enbg && (x >= 8 || (mask & 2))) {
                bgp = (((bghi >> (15 - fx)) & 1) << 1) | ((bglo >> (15 - fx)) & 1);
                bgpal = (((athi >> (15 - fx)) & 1) << 1) | ((atlo >> (15 - fx)) & 1);
            }
            int sp = 0, spp = 0, sprio_sel = 0; bool got = false; int u0 = 0;
            for (int i = 0; i < 8; i++) {
                if (sx[i] == 0) {
                    int px = (((shi[i] >> 7) & 1) << 1) | ((slo[i] >> 7) & 1);
                    if (i == 0) u0 = px;
                    if (!got && enspr && (x >= 8 || (mask & 4)) && px) { got = true; sp = px; spp = spal[i]; sprio_sel = sprio[i]; }
                    slo[i] <<= 1; shi[i] <<= 1;
                } else sx[i]--;
            }
            if (spr0cur && u0 && bgp && enspr && enbg && x != 255 && (x >= 8 || ((mask & 2) && (mask & 4)))) hit = true;
            if (!bgp && !sp) idx_new = 0;
            else if (!bgp) idx_new = 16 | (spp << 2) | sp;
            else if (!sp) idx_new = (bgpal << 2) | bgp;
            else idx_new = sprio_sel ? ((bgpal << 2) | bgp) : (16 | (spp << 2) | sp);
        } else {
            idx_new = (!rendNow && (v & 0x3F00) == 0x3F00) ? (v & 31) : 0;
        }
        idxh.push_back(idx_new);

        // ---- BG shifters
        if (rendNow && nvis) {
            if ((dot >= 2 && dot <= 257) || (dot >= 322 && dot <= 337)) { bglo = (uint16_t)(bglo << 1); bghi = (uint16_t)((bghi << 1) | 1); atlo = (uint16_t)(atlo << 1); athi = (uint16_t)(athi << 1); e_shift = true; }
            if (R.bg_reload) { bglo = (bglo & 0xFF00) | ptlo; bghi = (bghi & 0xFF00) | hi_now; atlo = (atlo & 0xFF00) | ((atb & 1) ? 0xFF : 0); athi = (athi & 0xFF00) | (((atb >> 1) & 1) ? 0xFF : 0); e_reload = true; }
        }

        // ---- v updates
        if (nfetch) {
            for (char c : R.vupd) {
                if (c == 'X') { v = inc_coarse_x(v); e_vevt |= 1; }
                if (c == 'Y') { v = inc_y(v); e_vevt |= 2; }
                if (c == 'H') { v = (v & ~0x041F) | (t & 0x041F); e_vevt |= 4; }
                if (c == 'V') { v = (v & ~0x7BE0) | (t & 0x7BE0); e_vevt |= 8; }
            }
        }
        // ---- sprite output unit loads
        if (nfetch && R.spr_load.size()) {
            int g = R.spr_load.back() - '0';
            if (R.spr_load[0] == 'A') { uint8_t at = soam[g * 4 + 2]; spal[g] = at & 3; sprio[g] = (at >> 5) & 1; }
            else sx[g] = soam[g * 4 + 3];
        }
        if (nfetch && dot == 257) spr0cur = spr0next;

        // ---- secondary OAM clear / eval
        bool evalLine = line < 240 && rendNow;
        if (evalLine) {
            if (dot == 1) { found = 0; ev_ptr = 0; spr0next = false; ev_state = 0; ev_copy = 0; }
            if (R.oam == "CLR_RD") oambus = 0xFF;
            if (R.oam == "CLR_WR") { soam[dot / 2 - 1] = 0xFF; e_soam_we = true; e_soam_wa = dot / 2 - 1; e_soam_wd = 0xFF; }
            if (dot == 65) { ev_first = true; ev_n = oamaddr >> 2; ev_m = oamaddr & 3; }
            if (R.oam == "EV_RD") { ev_n = oamaddr >> 2; ev_m = oamaddr & 3; evb = oam[oamaddr]; oambus = evb; e_oamrd = true; }
            if (R.oam == "EV_WR") { ev_n = oamaddr >> 2; ev_m = oamaddr & 3; eval_even(); }
        }
        if (nfetch) {
            if (R.oamaddr_zero) oamaddr = 0;
            if (dot >= 257 && dot <= 320) { int k = (dot - 257) & 7, g = (dot - 257) >> 3; oambus = soam[g * 4 + (k >= 4 ? 3 : k)]; }
            else if (dot >= 321 && dot <= 340) oambus = soam[0];
        }
        if (evalLine && R.oam == "EV_WR") oamaddr = (ev_n << 2) | ev_m;   // n / m live in OAMADDR

        // ---- bus expectation
        e_ale = false; e_rd = true; e_wr = true;
        e_vaddr = v & 0x3FFF;
        uint16_t va = 0; bool have = false;
        if (nfetch && R.bus != "IDLE_V") {
            const std::string& K = R.kind;
            if (K == "BG_NT" || K == "UNUSED_NT" || K == "IGNORED_NT") {
                va = 0x2000 | (vold & 0x0FFF);
                if (dot == 257 && K == "UNUSED_NT") va = 0x2000 | (vold & 0x00FF) | (v & 0x0F00);   // mix: upper bits reloaded, low byte not yet
            } else if (K == "BG_AT") va = 0x23C0 | (vold & 0x0C00) | ((vold >> 4) & 0x38) | ((vold >> 2) & 7);
            else if (K == "BG_PTLO" || K == "BG_PTHI" || K == "IDLE_LSB")
                va = ((ctrl & 0x10) ? 0x1000 : 0) | (ntb << 4) | (K == "BG_PTHI" ? 8 : 0) | ((vold >> 12) & 7);
            else if (K == "SPR_PTLO" || K == "SPR_PTHI") {
                int g = ((dot - 257) >> 3) & 7; uint8_t sy = soam[g * 4], tile = soam[g * 4 + 1], at = soam[g * 4 + 2];
                int d = (((nl == 261) ? 0xFF : nl) - sy) & 0xFF; int hi = (K == "SPR_PTHI");
                int d4 = d & 0xF; if (at & 0x80) d4 = (~d4) & 0xF;
                if (ctrl & 0x20) va = ((tile & 1) ? 0x1000 : 0) | ((tile & 0xFE) << 4) | ((d4 >> 3) << 4) | (hi << 3) | (d4 & 7);
                else va = ((ctrl & 8) ? 0x1000 : 0) | (tile << 4) | (hi << 3) | (at & 0x80 ? ((~d) & 7) : (d & 7));
            }
            if (R.bus == "ALE") { e_ale = true; bus_addr = va; e_vaddr = va; }
            else if (R.bus == "RD") { e_rd = false; e_vaddr = bus_addr; }
            else if (R.bus == "IDLE_LSB") { e_vaddr = va; }
            have = true; pcap = R.cap; pdot = dot;
            // the RTL does not capture the second 'ignored NT' of the tail / sprite groups: table says cap only on NT_ONLY
        } else if (nfetch && R.bus == "IDLE_V") {
            e_vaddr = v & 0x3FFF;
        }
        if (R.kind == "IDLE_LSB" && rendNow && line <= 240) {}
        if (rendNow && line <= 240 && dot == 0 && !skip) {
            e_vaddr = ((ctrl & 0x10) ? 0x1000 : 0) | (ntb << 4) | ((vold >> 12) & 7); e_ale = false; e_rd = true;
        }
        if (skip) { e_rd = false; e_vaddr = bus_addr; pcap = ""; }
        (void)have;

        // ---- $2007 transaction on the free bus
        if (!nfetch && !skip) {
            if (txstate == 2) { if (txrw) rdbuf = mem[bus_addr & 0x3FFF]; txstate = 0; e_vaddr = v & 0x3FFF; }
            else if (txstate == 1) { e_vaddr = txaddr; bus_addr = txaddr; if (txrw) e_rd = false; else e_wr = false; txstate = 2; }
            else if (txreq) { e_ale = true; e_vaddr = txaddr; bus_addr = txaddr; txstate = 1; txreq = false; }
        } else {
            if (txstate != 0) { if (txstate == 2 && txrw) rdbuf = mem[bus_addr & 0x3FFF]; txstate = 0; }
            txreq = false;
        }

        // ---- mask chain shift
        shbg[2] = shbg[1]; shbg[1] = shbg[0]; shbg[0] = bg0;
        shspr[2] = shspr[1]; shspr[1] = shspr[0]; shspr[0] = sp0;

        // ---- sync
        e_sync = tb->sync[line * 341 + dot];
        // ---- col (palette read at this dot with the idx evaluated two dots ago)
        size_t n = idxh.size();
        uint8_t ix = n >= 3 ? idxh[n - 3] : 0;
        e_col = pal[pal_idx(ix)] & ((mask & 1) ? 0x30 : 0x3F);
        have_started = true;
        supp_prev = false;
    }

    // sticky copies used inside step()
    bool supp_prev = false;     // a status read in the previous window at (241,0): suppresses the set at (241,1)
    bool in_reset_hold = false;

    void position_set(int nl, int nd, bool nodd, bool nskip) { line = nl; dot = nd; odd = nodd; skip = nskip; }

    // doc step list: sprite evaluation, even (write) dot
    void eval_even() {
        oambus = evb;
        bool inr = in_range(evb, line);
        auto adv1 = [&](bool& wrapped) {         // m++ with carry into n
            ev_m++; wrapped = false;
            if (ev_m == 4) { ev_m = 0; ev_n++; if (ev_n == 64) { ev_n = 0; wrapped = true; } }
        };
        bool wrapped = false;
        if (ev_state == 0) {
            if (ev_copy == 0) {
                soam[ev_ptr] = evb; e_soam_we = true; e_soam_wa = ev_ptr; e_soam_wd = evb;
                bool wasFirst = ev_first; ev_first = false;
                if (inr) {
                    if (wasFirst) spr0next = true;
                    ev_ptr++; ev_copy = 3; adv1(wrapped);
                } else {
                    ev_n++; if (ev_n == 64) { ev_n = 0; ev_state = 2; ev_m = 0; }
                }
            } else {
                soam[ev_ptr] = evb; e_soam_we = true; e_soam_wa = ev_ptr; e_soam_wd = evb; ev_ptr++;
                adv1(wrapped); ev_copy--;
                if (ev_copy == 0) {
                    found++;
                    if (wrapped) { ev_state = 2; ev_m = 0; }
                    else if (found == 8) { ev_state = 1; ev_m = 0; }
                }
            }
        } else if (ev_state == 1) {
            oambus = soam[0];
            if (ev_copy) { adv1(wrapped); ev_copy--; if (wrapped) { ev_state = 2; ev_m = 0; } }
            else if (inr) { ovf = true; ev_copy = 3; adv1(wrapped); if (wrapped) { ev_state = 2; ev_m = 0; } }
            else { // hardware bug: n and m both increment, m without carry
                ev_m = (ev_m + 1) & 3; ev_n++;
                if (ev_n == 64) { ev_n = 0; ev_state = 2; ev_m = 0; }
            }
        } else {
            oambus = soam[0];
            ev_n = (ev_n + 1) & 63; ev_m = 0;
        }
    }

    // ------------------------------------------------------------- CPU access (executed on a non-tick edge)
    void cpu(const Op& op) {
        int r = reg_eff(op.reg);
        bool rd = op.read; uint8_t din = op.data;
        bool rv = rend() && vis_line(line);
        if (!rd) io = din;
        switch (r) {
            case 0: if (!rd && !ireset) { ctrl = din; t = (t & ~0x0C00) | ((din & 3) << 10); } break;
            case 1: if (!rd && !ireset) mask = din; break;
            case 2: if (rd) {
                uint8_t s = status_val();
                vbl = false; w = false; io = (io & 0x1F) | (s & 0xE0);
                if (line == 241 && dot == 0) supp_prev = true;
                if (!vbl) vage = 0;
            } break;
            case 3: if (!rd) oamaddr = din; break;
            case 4:
                if (rd) io = read_val(4);
                else if (rv) oamaddr = (((oamaddr >> 2) + 1) << 2) | (oamaddr & 3);
                else { oam[oamaddr] = din; oamaddr++; }
                break;
            case 5: if (!rd && !ireset) {
                if (!w) { t = (t & ~0x1F) | (din >> 3); fx = din & 7; w = true; }
                else { t = (t & ~0x73E0) | ((din & 7) << 12) | ((din >> 3) << 5); w = false; }
            } break;
            case 6: if (!rd && !ireset) {
                if (!w) { t = (t & 0x00FF) | ((din & 0x3F) << 8); w = true; }
                else { t = (t & 0xFF00) | din; w = false; vp1 = 1; }
            } break;
            default: {
                txreq = true; txrw = rd; txaddr = v & 0x3FFF; txdata = din;
                if (rd) {
                    if ((v & 0x3F00) == 0x3F00) io = (io & 0xC0) | (read_val(7) & 0x3F);
                    else io = rdbuf;
                } else if ((v & 0x3F00) == 0x3F00) pal[pal_idx(v & 31)] = din & 0x3F;
                if (rv) {
                    // the dot logic's own increments on this window are not repeated (never coincident here)
                    v = inc_coarse_x(v); v = inc_y(v);
                } else v = (v + ((ctrl & 4) ? 32 : 1)) & 0x7FFF;
            }
        }
    }
};
