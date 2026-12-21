// rp2c0xsv directed tests.  Expected values are written by hand from the NESdev pages (cited per test); no reference
// model is involved.  Own code (Copyright (C) 2026 Rodimus, MIT).
#pragma once
#include <cstdarg>

struct Dr {
    Sim* s = nullptr;
    int pass = 0, fail = 0;
    std::string cur;

    void begin(const char* name) { cur = name; }
    void check(bool ok, const char* fmt, ...) {
        char b[256]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
        if (ok) pass++; else fail++;
        printf("  [%s] %-34s %s\n", ok ? "PASS" : "FAIL", cur.c_str(), b);
    }
    void fresh(uint8_t fill = 0xFF) {
        delete s; s = new Sim;
        memset(s->mem, fill, sizeof s->mem);
        for (int i = 0; i < 8; i++) s->edge();
        s->release_reset();
    }
    // run one edge; returns true on tick edge
    bool e() { return s->edge(); }
    int line() { return s->d->line; }
    int dot() { return s->d->dot; }
    void run_to(int l, int d) {
        for (int guard = 0; guard < 4 * 89342 * 3; guard++) { bool t = e(); if (t && line() == l && dot() == d) return; }
        fprintf(stderr, "run_to(%d,%d) timed out\n", l, d); exit(3);
    }
    void run_ticks(int n) { int c = 0; while (c < n) if (e()) c++; }
    // blocking CPU op (exec edge never on a tick edge; sync-read-port rule for $2003/$2004 writes)
    uint8_t exec(int reg, bool read, uint8_t data) {
        Op* o = new Op; o->reg = reg; o->read = read; o->data = data;
        int64_t st = s->edge_n;
        for (int k = 0; k < 8; k++) {
            int64_t ee = st + EXEC_K - s->edge_n; int ph = (s->tph + (int)(ee % 4)) & 3;
            if (ph != 3 && !((reg == 3 || (reg == 4 && !read)) && ph == 2)) break;
            st++;
        }
        o->start = st; s->ops.push_back(o);
        while (s->edge_n <= st + 12) e();
        uint8_t r = o->dout; s->ops.clear(); delete o; return r;
    }
    void wr(int reg, uint8_t v) { exec(reg, false, v); }
    void wrc(uint8_t v) { exec(MODEL_N >= 3 ? 1 : 0, false, v); }   // PPUCTRL (swapped with PPUMASK on the 2C05)
    void wrm(uint8_t v) { exec(MODEL_N >= 3 ? 0 : 1, false, v); }   // PPUMASK
    uint8_t rd(int reg) { return exec(reg, true, 0); }
    // CPU op whose exec edge lies `sub` (1..3) edges after the tick edge into (l, d)
    uint8_t exec_at(int reg, bool read, uint8_t data, int l, int d, int sub) {
        { int pl = l, pd = d - 2; if (pd < 0) { pl--; pd += 341; } run_to(pl, pd); }
        int64_t E0 = s->edge_n - 1;
        Op* o = new Op; o->reg = reg; o->read = read; o->data = data; o->start = E0 + 2 + sub + 6 - EXEC_K;
        s->ops.push_back(o);
        while (s->edge_n <= o->start + 7) e();
        uint8_t r = o->dout; s->ops.clear(); delete o; return r;
    }
    void sync_after_reset() { run_to(261, 3); run_to(0, 10); }   // $2000/$2001/$2005/$2006 writes accepted from (261,1) on

    // ------------------------------------------------------------ helpers for picture tests
    void load_oam(const uint8_t* oam) { wr(3, 0); for (int i = 0; i < 256; i++) wr(4, oam[i]); }
    void set_scroll0() { wrc(0); rd(2); wr(5, 0); wr(5, 0); }

    // ------------------------------------------------------------ tests
    void t_vbl_dots() {
        begin("VBL set/clear dots");
        fresh(); sync_after_reset();
        int set_l = -1, set_d = -1, clr_l = -1, clr_d = -1; bool prev = s->d->dbg_vbl;
        run_to(100, 0);
        for (int g = 0; g < 89342 + 10 && clr_l < 0;) {
            bool t = e(); if (!t) continue; g++;
            bool cur_v = s->d->dbg_vbl;
            if (!prev && cur_v && set_l < 0) { set_l = line(); set_d = dot(); }
            if (prev && !cur_v && set_l >= 0 && clr_l < 0) { clr_l = line(); clr_d = dot(); }
            prev = cur_v;
        }
        check(set_l == 241 && set_d == 1, "set at (%d,%d), expect (241,1)  [PPU_rendering 'Vertical blanking lines', NMI.wiki]", set_l, set_d);
        check(clr_l == 261 && clr_d == 1, "cleared at (%d,%d), expect (261,1)  [NMI.wiki; 6820-dot wording: 20 lines x 341 after set = (261,1)]", clr_l, clr_d);
    }

    // $2002 read race (PPU_frame_timing 'VBL Flag Timing', NMI.wiki 'Race condition').  returns via out params
    void race_case(int dotpos, uint8_t& val, bool& nmi_low, bool& vbl_after) {
        // run_to(l,d-2) inside exec_at; keep the frame count: start from (240, 0)
        fresh(); sync_after_reset();
        wrc(0x80);                       // NMI enable (rendering off)
        run_to(240, 0);
        // watch int_n from (241,0) to (243,0)
        nmi_low = false;
        // exec_at runs the sim up to the target; record int_n continuously with a wrapper
        Op* o = new Op; o->reg = 2; o->read = true;
        { int pl = 241, pd = dotpos - 2; if (pd < 0) { pl--; pd += 341; } run_to(pl, pd); }
        int64_t E0 = s->edge_n - 1; o->start = E0 + 2 + 2 + 6 - EXEC_K;     // exec on the 2nd edge after the tick into (241,dotpos)
        s->ops.push_back(o);
        while (s->edge_n <= o->start + 7) { e(); if (!s->d->int_n) nmi_low = true; }
        val = o->dout; s->ops.clear(); delete o;
        vbl_after = s->d->dbg_vbl;
        for (int g = 0; g < 4 * 341 * 3; g++) { e(); if (!s->d->int_n) nmi_low = true; }
    }
    void t_race() {
        begin("$2002 read race");
        uint8_t v; bool n, va;
        // doc: read one PPU clock BEFORE the flag -> reads clear, flag not set, no NMI
        race_case(0, v, n, va);   check((v & 0x80) == 0 && !n && !va, "read in (241,0): bit7=%d NMI=%d flag_after=%d  [expect 0,0,0]", v >> 7, n, va);
        // doc: read on the same PPU clock or one after -> reads set, clears, NMI still not generated
        // phase 2: NMI_DELAY is calibrated to 0 (ppu_vbl_nmi 05-nmi_timing wins over the doc), so /NMI pulses low for
        // 1-2 dots here; the CPU does not take it (ppu_vbl_nmi 06-suppression passes).  The pin pulse itself is not checked.
        race_case(1, v, n, va);   check((v & 0x80) != 0 && !va, "read in (241,1): bit7=%d NMI-pulse=%d(not checked) flag_after=%d  [expect 1,-,0]", v >> 7, n, va);
        race_case(2, v, n, va);   check((v & 0x80) != 0 && !va, "read in (241,2): bit7=%d NMI-pulse=%d(not checked) flag_after=%d  [expect 1,-,0]", v >> 7, n, va);
        // doc: two or more clocks after -> normal: reads the flag, clears it, NMI was generated
        race_case(3, v, n, va);   check((v & 0x80) != 0 && n && !va, "read in (241,3): bit7=%d NMI=%d flag_after=%d  [expect 1,1,0]", v >> 7, n, va);
        race_case(6, v, n, va);   check((v & 0x80) != 0 && n && !va, "read in (241,6): bit7=%d NMI=%d flag_after=%d  [expect 1,1,0]", v >> 7, n, va);
    }
    void t_nmi_edge() {
        begin("NMI enable 0->1 while VBL set");
        fresh(); sync_after_reset();
        run_to(245, 0);
        bool vb = s->d->dbg_vbl; bool low0 = !s->d->int_n;
        wrc(0x80);
        bool low1 = !s->d->int_n;
        wrc(0x00);
        bool low2 = !s->d->int_n;
        check(vb && !low0 && low1 && !low2, "int_n low only while PPUCTRL.7=1 & flag set (before=%d after_on=%d after_off=%d)  [PPU_registers 'Vblank NMI']", low0, low1, low2);
    }

    // build a standard picture: all pattern bytes $FF (pixel 3), nametable 0, sprite 0 at given y/x, other sprites hidden
    void picture_setup(const uint8_t* oam, uint8_t mask) {
        fresh(0x00);
        for (int i = 0; i < 0x2000; i++) s->mem[i] = 0xFF;
        sync_after_reset();
        run_to(243, 20);
        wrm(0); wrc(0);
        load_oam(oam);
        set_scroll0();
        wrm(mask);
    }
    // first (line,dot) at which dbg_hit rises, scanning from the current position until line `lim`
    bool find_hit(int lim, int& hl, int& hd) {
        bool prev = s->d->dbg_hit;
        for (int g = 0; g < 89342 * 2;) {
            bool t = e(); if (!t) continue; g++;
            bool h = s->d->dbg_hit;
            if (!prev && h) { hl = line(); hd = dot(); return true; }
            prev = h;
            if (line() == lim) return false;
        }
        return false;
    }
    void oam_blank(uint8_t* oam) { for (int i = 0; i < 256; i += 4) { oam[i] = 0xFF; oam[i + 1] = 0; oam[i + 2] = 0; oam[i + 3] = 0; } }
    void hit_case(const char* nm, int x, uint8_t mask, int exp_l, int exp_d) {
        uint8_t oam[256]; oam_blank(oam); oam[0] = 39; oam[1] = 0; oam[2] = 0; oam[3] = x;
        picture_setup(oam, mask);
        run_to(261, 5);
        int hl = -1, hd = -1; bool f = find_hit(100, hl, hd);
        if (exp_l < 0) check(!f, "%s: no hit expected, got %s (%d,%d)", nm, f ? "HIT" : "none", hl, hd);
        else check(f && hl == exp_l && hd == exp_d, "%s: hit at (%d,%d) expect (%d,%d)  [PPU_OAM 'Sprite 0 hits', PPU_rendering 'Cycles 1-256']", nm, hl, hd, exp_l, exp_d);
    }
    void t_sprite0() {
        begin("sprite-0 hit dots");
        hit_case("x=100 (first hit pixel x, dot=x+2)", 100, 0x1E, 40, 102);
        hit_case("x=0, left clip off (mask 1E)", 0, 0x1E, 40, 2);
        hit_case("x=4, clip on (mask 18): hit from x=8", 4, 0x18, 40, 10);
        hit_case("x=250 (sprite 250..255)", 250, 0x1E, 40, 252);
        hit_case("x=255 only pixel at x=255: never", 255, 0x1E, -1, -1);
        hit_case("x=254: pixels 254,255 -> hit at x=254", 254, 0x1E, 40, 256);
        hit_case("BG disabled (mask 14)", 100, 0x16, -1, -1);
        hit_case("sprites disabled (mask 0A)", 100, 0x0E, -1, -1);
        // not at x=255 even with the pixel opaque: covered above.  A read of $2002 shows bit 6
        {
            uint8_t oam[256]; oam_blank(oam); oam[0] = 39; oam[3] = 100;
            picture_setup(oam, 0x1E); run_to(100, 10);
            uint8_t st = rd(2);
            check((st & 0x40) != 0, "$2002 bit6 set after hit (read %02X)", st);
            run_to(261, 3);
            uint8_t st2 = rd(2);
            check((st2 & (MODEL_N == 4 ? 0x40 : 0x60)) == 0, "flags cleared at (261,1): read %02X (bit 5 is the ID on -02)  [PPU_registers 'PPUSTATUS']", st2);
        }
    }

    // overflow bug cases; OAM bytes constructed from PPU_sprite_evaluation 'Sprite overflow bug'
    bool find_ovf(int lim, int& ol, int& od) {
        bool prev = s->d->dbg_ovf;
        for (int g = 0; g < 89342 * 2;) {
            bool t = e(); if (!t) continue; g++;
            bool o = s->d->dbg_ovf;
            if (!prev && o) { ol = line(); od = dot(); return true; }
            prev = o;
            if (line() == lim) return false;
        }
        return false;
    }
    void ovf_case(const char* nm, uint8_t* oam, bool exp, int exp_d) {
        picture_setup(oam, 0x1E);
        run_to(261, 5);
        int ol = -1, od = -1; bool f = find_ovf(100, ol, od);
        if (!exp) check(!f, "%s: no overflow expected, got %s (%d,%d)", nm, f ? "SET" : "none", ol, od);
        else check(f && ol == 50 && od == exp_d, "%s: overflow set at (%d,%d) expect (50,%d)", nm, ol, od, exp_d);
    }
    void t_overflow() {
        begin("sprite overflow bug");
        uint8_t oam[256];
        // A: 9 sprites in range (all Y=50): the 9th is the first check: n=8 read dot 129, write dot 130
        oam_blank(oam); for (int i = 0; i < 9; i++) oam[i * 4] = 50;
        ovf_case("A 9 in range (true positive)", oam, true, 130);
        // B: 8 in range, sprite 8 out of range, sprite 9 in range: diagonal scan never looks at OAM[9][0] -> no flag.
        //    All other bytes are $FF (never in range at line 50).
        oam_blank(oam); for (int i = 0; i < 8; i++) oam[i * 4] = 50; oam[9 * 4] = 50;
        ovf_case("B 9th in range but missed (false negative)", oam, false, 0);
        // C: 8 in range, sprite 8 out of range, OAM[9][1] (tile byte) happens to be in range -> flag (false positive)
        oam_blank(oam); for (int i = 0; i < 8; i++) oam[i * 4] = 50; oam[9 * 4 + 1] = 50;
        //    n=8 pair: dots 129/130 fails; then (n=9,m=1): read dot 131, set on write dot 132
        ovf_case("C tile byte read as Y (false positive)", oam, true, 132);
        // D: 8 in range, then the diagonal reaches OAM[10][2]: attr byte in range -> flag at the 3rd check (dots 133/134)
        oam_blank(oam); for (int i = 0; i < 8; i++) oam[i * 4] = 50; oam[10 * 4 + 2] = 50;
        ovf_case("D attribute byte read as Y (false positive)", oam, true, 134);
        // E: only 7 in range: 8th..: no flag
        oam_blank(oam); for (int i = 0; i < 7; i++) oam[i * 4] = 50;
        ovf_case("E 7 in range", oam, false, 0);
        // F: 8 in range + sprite 8 in range after a gap in sprites 8: ovf only when n=8 Y itself is in range
        oam_blank(oam); for (int i = 0; i < 8; i++) oam[i * 4] = 50; oam[8 * 4] = 50;
        ovf_case("F exactly 9 consecutive", oam, true, 130);
    }

    // OAMADDR at dot 65 picks the starting sprite; forced to 0 on dots 257-320
    void t_oamaddr() {
        begin("OAMADDR dot 65 / 257-320");
        fresh(0x00); sync_after_reset();
        run_to(243, 20);
        wrm(0); wrc(0);
        uint8_t oam[256]; oam_blank(oam);
        oam[0] = 50; oam[1] = 0x11; oam[2] = 0; oam[3] = 5;        // sprite 0 in range at line 50
        oam[16] = 50; oam[17] = 0x22; oam[18] = 0; oam[19] = 9;    // sprite 4 in range at line 50
        load_oam(oam);
        wr(3, 0x10);                                                // OAMADDR = sprite 4
        // enable rendering mid-line 49 (after dot 320 of the pre-render line, so OAMADDR is not cleared again before dot 65)
        run_to(260, 0);
        // leave rendering off through the pre-render line; enable at (49,20): effective 3 dots later
        run_to(49, 20);
        wrm(0x1E);
        // line 50 evaluation: OAMADDR at dot 65 must still be 0x10 (rendering was enabled mid-frame after line 49 dot 20;
        // lines 49's 257-320 zero it) -> look at line 49 instead, where the enable happened before dot 65
        bool ok65 = false; uint8_t a65 = 0xEE; uint8_t wd = 0, wa = 0xFF; bool got_we = false; bool zero_ok = true; int zc = 0;
        // we are now inside line 49 (dot ~30)
        for (int g = 0; g < 341 * 2;) {
            bool t = e(); if (!t) continue; g++;
            if (line() == 49 && dot() == 65) { a65 = s->d->dbg_oam_addr; ok65 = true; }
            if (line() == 49 && dot() == 66) { got_we = s->d->dbg_soam_we; wa = s->d->dbg_soam_wa; wd = s->d->dbg_soam_wd; }
            if ((line() == 49 || line() == 50) && dot() >= 257 && dot() <= 320) { zc++; if (s->d->dbg_oam_addr != 0) zero_ok = false; }
            if (line() == 50 && dot() == 330) break;
        }
        check(ok65 && a65 == 0x10, "OAMADDR at dot 65 = %02X expect 10 (evaluation starts at sprite 4)  [PPU_registers 'Values during rendering']", a65);
        check(got_we && wa == 0 && wd == 50, "dot 66 write: soam[%d] <= %d  (sprite 4's Y=50 first into secondary OAM)", wa, wd);
        check(zero_ok && zc == 128, "OAMADDR == 0 on all 128 dots of 257-320 on 2 lines (%d checked)  [PPU_registers; PPU_sprite_evaluation]", zc);
    }

    // frame length: odd-frame dot skip, MODEL 0 only (PPU_frame_timing 'Even/Odd Frames', Vs._System.wiki)
    int frame_ticks(bool render_on, int nframes, int* lens) {
        int n = 0, last = -1, cnt = 0;
        int64_t ticks = 0;
        (void)render_on;
        while (n < nframes + 1) {
            bool t = e(); if (!t) continue;
            ticks++; cnt++;
            if (line() == 0 && dot() == 0) { if (last >= 0 && n - 0 <= nframes) {} if (last >= 0) lens[n - 1] = cnt; last = 1; cnt = 0; n++; }
        }
        return n;
    }
    void t_oddframe() {
        begin("odd-frame skip");
        int lens[8];
        for (int on = 0; on < 2; on++) {
            fresh(); sync_after_reset();
            run_to(243, 20); wrm(on ? 0x1E : 0x00); wrc(0); set_scroll0();
            run_to(10, 10);
            frame_ticks(on, 5, lens);
            // lens[0..3] are full frames
            int mn = 1 << 30, mx = 0; for (int i = 0; i < 4; i++) { mn = std::min(mn, lens[i]); mx = std::max(mx, lens[i]); }
            if (MODEL_N == 0 && on) check(mn == 89341 && mx == 89342, "MODEL 0 rendering on: frame lengths %d..%d expect alternating 89341/89342", mn, mx);
            else check(mn == 89342 && mx == 89342, "MODEL %d rendering %s: frame lengths %d..%d expect 89342 always%s", MODEL_N, on ? "on" : "off", mn, mx, MODEL_N == 0 ? " (rendering off: no skip)" : "  [Vs._System.wiki: RGB PPUs never skip]");
        }
    }

    // 2C05: $2000/$2001 swap, ID in $2002 bits 4-0 (PPU_registers '2C05 identifier'; PPU_palettes '2C03 and 2C05')
    void t_2c05() {
        begin("2C05 swap + IDs");
        fresh(); sync_after_reset();
        wr(0, 0x18);        // CPU writes "$2000"
        wr(1, 0x80);        // CPU writes "$2001"
        uint8_t ctrl = s->d->dbg_ctrl, mask = s->d->dbg_mask;
        if (MODEL_N >= 3) check(ctrl == 0x80 && mask == 0x18, "swapped: write $2000=18 -> mask=%02X, write $2001=80 -> ctrl=%02X", mask, ctrl);
        else check(ctrl == 0x18 && mask == 0x80, "not swapped: ctrl=%02X mask=%02X", ctrl, mask);
        wr(0, 0x00); wr(1, 0x00);
        wr(2, 0x15);        // refill the I/O latch
        uint8_t st = rd(2);
        if (MODEL_N >= 3) {
            uint8_t idv = MODEL_N == 3 ? 0x1B : MODEL_N == 4 ? 0x3D : MODEL_N == 5 ? 0x1C : 0x1B;
            uint8_t im = MODEL_N == 4 ? 0x3F : 0x1F;
            check((st & im) == idv, "RC2C05-0%d $2002 = %02X, ID bits (mask %02X) %02X expect %02X", MODEL_N - 2, st, im, st & im, idv);
        } else check((st & 0x1F) == 0x15, "$2002 low bits are open bus (%02X, expect 15)", st & 0x1F);
    }

    // palette mirrors, palette bypass read, $2007 read buffer (PPU_registers '$2007', PPU_palettes mirrors)
    void setaddr(uint16_t a) { rd(2); wr(6, a >> 8); wr(6, a & 0xFF); }
    void t_ppudata() {
        begin("palette mirrors / $2007 buffer");
        fresh(0x00); sync_after_reset();
        // palette writes and mirrors
        setaddr(0x3F10); wr(7, 0x2A);              // $3F10 mirrors $3F00
        setaddr(0x3F00); uint8_t p0 = rd(7);
        check((p0 & 0x3F) == 0x2A, "write $3F10, read $3F00 = %02X expect 2A", p0 & 0x3F);
        setaddr(0x3F04); wr(7, 0x11); setaddr(0x3F14); wr(7, 0x2B);   // $3F14 mirrors $3F04
        setaddr(0x3F04); uint8_t p4 = rd(7);
        check((p4 & 0x3F) == 0x2B, "write $3F04=11,$3F14=2B, read $3F04 = %02X expect 2B", p4 & 0x3F);
        setaddr(0x3F11); wr(7, 0x05); setaddr(0x3F01); wr(7, 0x06);   // $3F11 does NOT mirror $3F01
        setaddr(0x3F11); uint8_t p11 = rd(7); setaddr(0x3F01); uint8_t p1 = rd(7);
        check((p11 & 0x3F) == 0x05 && (p1 & 0x3F) == 0x06, "$3F11=%02X $3F01=%02X expect 05 06 (no mirror)", p11 & 0x3F, p1 & 0x3F);
        // read buffer on nametable data
        setaddr(0x2000); wr(7, 0xA0); wr(7, 0xA1); wr(7, 0xA2);
        run_ticks(10);
        setaddr(0x2000); uint8_t r0 = rd(7); run_ticks(8); uint8_t r1 = rd(7); run_ticks(8); uint8_t r2 = rd(7); run_ticks(8); uint8_t r3 = rd(7);
        check(r1 == 0xA0 && r2 == 0xA1 && r3 == 0xA2, "buffered reads (prime=%02X) -> %02X %02X %02X expect A0 A1 A2", r0, r1, r2, r3);
        // palette read returns palette directly; buffer is loaded from the memory 'underneath'
        s->mem[0x3F00] = 0x77; s->mem[0x3F10] = 0x77;
        setaddr(0x3F00); uint8_t pr = rd(7); run_ticks(8);
        setaddr(0x2000); uint8_t rb = rd(7);
        check((pr & 0x3F) == 0x2A && rb == 0x77, "palette read %02X (expect 2A, no priming); next buffered read %02X expect 77 (memory under the palette)", pr & 0x3F, rb);
        // greyscale bit masks the palette value on reads (PPU_registers PPUMASK greyscale / palette read)
        wrm(0x01); setaddr(0x3F00); uint8_t pg = rd(7); wrm(0x00);
        check((pg & 0x3F) == 0x20, "greyscale on: palette read %02X expect 20 (2A & 30)", pg & 0x3F);
        // increment by 32
        wrc(0x04); setaddr(0x2000); wr(7, 1); wr(7, 2); wrc(0x00);
        check(s->mem[0x2000] == 1 && s->mem[0x2020] == 2, "increment-32 writes: [2000]=%d [2020]=%d expect 1 2", s->mem[0x2000], s->mem[0x2020]);
    }

    // rendering-disabled backdrop override: v in $3Fxx draws that colour (PPU_rendering 'Rendering disabled')
    void t_backdrop() {
        begin("backdrop override");
        fresh(0x00); sync_after_reset();
        setaddr(0x3F00); wr(7, 0x0F); wr(7, 0x21); wr(7, 0x22);
        setaddr(0x3F01);      // v -> $3F01 (colour 0x21)
        run_to(100, 50); run_ticks(10);
        uint8_t c = s->d->col;
        check(c == 0x21, "col = %02X expect 21 (v=$3F01 overrides the backdrop while rendering is off)", c);
        setaddr(0x2000); run_ticks(12);
        check(s->d->col == 0x0F, "col = %02X expect 0F ($3F00 backdrop when v is outside the palette)", s->d->col);
    }

    // no BG fetch when rendering is off, bus idle shows v; fetch dot pattern when on
    void t_bus_idle() {
        begin("bus: idle=v, fetch pattern");
        fresh(); sync_after_reset();
        setaddr(0x2345);
        run_to(100, 20);
        bool ok = true; for (int i = 0; i < 400; i++) { if (e() && (s->d->ale || !s->d->rd_n || s->d->vaddr != 0x2345)) ok = false; }
        check(ok, "rendering off: ALE/RD never asserted, vaddr stays v=$2345");
        run_to(243, 20); wrm(0x08); setaddr(0x0000); wrc(0); rd(2); wr(5, 0); wr(5, 0);
        run_to(10, 0);
        int ale = 0, rdc = 0;
        for (int g = 0; g < 341 * 4;) { if (e()) { g++; } }
        // count ALE / RD dots on one full line
        run_to(20, 0); ale = rdc = 0;
        for (int g = 0; g < 341;) { if (e()) { g++; ale += s->d->ale; rdc += !s->d->rd_n; } }
        check(ale == 170 && rdc == 170, "rendering on: %d ALE dots, %d RD dots per line, expect 170/170 (dots 1-340, every dot occupied)", ale, rdc);
    }

    int run_all() {
        fresh();
        t_vbl_dots();
        t_race();
        t_nmi_edge();
        t_sprite0();
        t_overflow();
        t_oamaddr();
        t_oddframe();
        t_2c05();
        t_ppudata();
        t_backdrop();
        t_bus_idle();
        printf("MODEL %d directed: %d pass, %d fail\n", MODEL_N, pass, fail);
        delete s;
        return fail ? 1 : 0;
    }
};

static int run_directed(const Table&) {
    Dr d;
    return d.run_all();
}
