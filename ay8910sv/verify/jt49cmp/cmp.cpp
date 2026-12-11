// cmp: information-only comparison of ay8910sv with jotego's jt49_bus (scratch copy, COMP 0). Not pass / fail: it
// prints what each does for the cases where they were expected to differ, as evidence for the migration notes.
// cen every 12 clk (4 MHz at 48 MHz). ay8910sv's behaviour here is MAME's (proved by the lockstep).
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include "Vtb_cmp.h"
#include "verilated.h"

double sc_time_stamp() { return 0; }

static Vtb_cmp *t;
static uint64_t cyc = 0, msamples = 0, jsamples = 0;
static int cen_cnt = 0;
static std::vector<int> mtog[3], jtog[3];          // sample indices of tone toggles
static int last_mt = 0, last_jt = 0;

static void clk1()
{
    t->cen = (cen_cnt == 0);
    cen_cnt = (cen_cnt + 1) % 12;
    t->clk = 0; t->eval();
    t->clk = 1; t->eval();
    cyc++;
    if (t->m_sample) {
        msamples++;
        for (int c = 0; c < 3; c++) if (((t->m_tout >> c) & 1) != ((last_mt >> c) & 1)) mtog[c].push_back((int)msamples);
        last_mt = t->m_tout;
    }
    if (t->j_sample) {
        jsamples++;
        for (int c = 0; c < 3; c++) if (((t->j_bit >> c) & 1) != ((last_jt >> c) & 1)) jtog[c].push_back((int)jsamples);
        last_jt = t->j_bit;
    }
}
static void clk(int n) { for (int i = 0; i < n; i++) clk1(); }
static void samples(int n) { uint64_t s = msamples; while (msamples < s + (uint64_t)n) clk1(); }
static void bus(int bdir, int bc1, int d, int len) { t->bdir = bdir; t->bc1 = bc1; t->din = d; clk(len); t->bdir = 0; t->bc1 = 0; clk(2); }
static void latch(int a) { bus(1, 1, a, 3); }
static void wr(int r, int v) { latch(r); bus(1, 0, v, 3); }
struct Rd { int m, l, j; };
static Rd rd_cur() { t->bdir = 0; t->bc1 = 1; clk(4); Rd r{ t->m_dout, t->l_dout, t->j_dout }; t->bc1 = 0; clk(2); return r; }
static Rd rd(int r) { latch(r); return rd_cur(); }
static void reset() { t->rst = 1; clk(4); t->rst = 0; clk(4); }
static void clear_tog() { for (int c = 0; c < 3; c++) { mtog[c].clear(); jtog[c].clear(); } }

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    t = new Vtb_cmp;
    t->ioa_in = 0xff; t->iob_in = 0xff;
    reset();

    printf("== 1. after reset, no address latched yet\n");
    { Rd r = rd_cur(); printf("   read: ay8910sv %02X (MAME: not selected -> FF), jt49 %02X\n", r.m, r.j); }
    bus(1, 0, 0x55, 3);   // data write without an address
    { Rd r = rd(0); printf("   data write 55 before any address, then read R0: ay8910sv %02X (MAME ignores it), jt49 %02X\n", r.m, r.j); }

    printf("== 2. read-back masks (write FF, read): reg: ay8910sv / jt49\n   ");
    for (int r = 0; r < 14; r++) { if (r == 7) continue; wr(r, 0xff); Rd x = rd(r); printf("R%d %02X/%02X  ", r, x.m, x.j); }
    printf("\n   (MAME masks for the AY-3-8910 only; AY-3-8912 / 8913 / YM2149 read back all 8 bits)\n");

    printf("== 3. registers 14 / 15 over a reset\n");
    wr(7, 0xc0); wr(14, 0x77); wr(15, 0x66); reset(); wr(7, 0xc0);
    { Rd a = rd(14), b = rd(15); printf("   R14 / R15 after reset (ports set to output): ay8910sv latch mode %02X / %02X (MAME keeps them), jt49 %02X / %02X\n", a.l, b.l, a.j, b.j); }

    printf("== 4. port A read-back, pins = A5, R14 = 3C\n");
    t->ioa_in = 0xa5; wr(7, 0x00); wr(14, 0x3c);
    { Rd r = rd(14); printf("   port input : ay8910sv pins mode %02X, latch mode %02X, jt49 %02X\n", r.m, r.l, r.j); }
    wr(14, 0x3c); wr(7, 0x40);
    { Rd r = rd(14); printf("   port output: ay8910sv pins mode %02X, latch mode %02X, jt49 %02X\n", r.m, r.l, r.j); }

    printf("== 5. port A output pins\n");
    reset(); t->ioa_in = 0xff;
    wr(14, 0x12); printf("   input, R14 = 12 : ay8910sv ioa_out %02X, jt49 IOA_out %02X\n", t->m_ioa_out, t->j_ioa_out);
    wr(7, 0x40);  printf("   set to output   : ay8910sv %02X, jt49 %02X\n", t->m_ioa_out, t->j_ioa_out);
    wr(7, 0x00);  printf("   back to input   : ay8910sv %02X (MAME sends FF), jt49 %02X\n", t->m_ioa_out, t->j_ioa_out);

    printf("== 6. tone toggles per 4000 samples (channel A), period: ay8910sv / jt49\n   ");
    reset(); wr(7, 0x3e); wr(8, 0x0f);
    for (int p : { 0, 1, 2, 3, 5, 100, 4095 }) {
        wr(0, p & 0xff); wr(1, p >> 8); samples(50); clear_tog(); samples(p == 4095 ? 40000 : 4000);
        printf("P%d %zu/%zu  ", p, mtog[0].size(), jtog[0].size());
    }
    printf("\n");

    printf("== 7. period lowered below the running count (1000 -> new period after a random wait)\n");
    {
        int same = 0, n = 0;
        uint32_t s = 12345;
        for (int k = 0; k < 40; k++) {
            reset(); wr(7, 0x3e); wr(8, 0x0f); wr(0, 1000 & 0xff); wr(1, 1000 >> 8);
            s = s * 1103515245 + 12345; int w = 100 + (s >> 8) % 850; s = s * 1103515245 + 12345; int np = 2 + (s >> 8) % 60;
            samples(w); wr(0, np); wr(1, 0); samples(3 * np + 4);
            int mo = t->m_tout & 1, jo = t->j_bit & 1;
            same += (mo == jo); n++;
            if (k < 4) printf("   wait %d, new period %d: output level afterwards ay8910sv %d, jt49 %d\n", w, np, mo, jo);
        }
        printf("   same output level after the change in %d of %d cases (MAME subtracts the period as often as it fits and\n"
               "   toggles that many times; jt49 toggles once and restarts its count)\n", same, n);
    }

    printf("== 8. noise bit vs MAME's (ay8910sv), best lag within +-70 samples: equal / inverted fraction (lag)\n   ");
    for (int np : { 0, 1, 2, 5, 17, 31 }) {
        reset(); wr(6, np); samples(10);
        std::vector<int> mb, jb;
        for (int i = 0; i < 8000; i++) { uint64_t s = msamples; while (msamples == s) clk1(); mb.push_back(t->m_rng & 1); jb.push_back(t->j_noise); }
        double best_eq = 0, best_inv = 0; int lag_inv = 0;
        for (int lag = -70; lag <= 70; lag++) {
            int eq = 0, nn = 0;
            for (int i = 80; i < 7900; i++) { eq += mb[i] == jb[i + lag]; nn++; }
            best_eq = std::max(best_eq, (double)eq / nn);
            if (1.0 - (double)eq / nn > best_inv) { best_inv = 1.0 - (double)eq / nn; lag_inv = lag; }
        }
        printf("NP%d %.3f / %.3f (%+d)  ", np, best_eq, best_inv, lag_inv);
    }
    printf("\n");

    printf("== 9. envelope shape 0E (/\\/\\), period 1, one value per sample: ay8910sv (0-15) | jt49 (0-31)\n");
    reset(); wr(7, 0x3f); wr(8, 0x10); wr(11, 1); wr(12, 0); wr(13, 0x0e); samples(4);
    { std::string a, b; for (int i = 0; i < 40; i++) { uint64_t s = msamples; while (msamples == s) clk1(); a += std::to_string(t->m_evol) + " "; b += std::to_string(t->j_env) + " "; }
      printf("   ay8910sv: %s\n   jt49    : %s\n", a.c_str(), b.c_str()); }

    printf("== 10. envelope period 0 and 1, samples per full 0E cycle: ay8910sv / jt49\n");
    for (int ep : { 0, 1, 2 }) {
        reset(); wr(7, 0x3f); wr(8, 0x10); wr(11, ep); wr(12, 0); wr(13, 0x0e); samples(200);
        int mfirst = -1, mlast = -1, jfirst = -1, jlast = -1, mc = 0, jc = 0, pm = -1, pj = -1;
        for (int i = 0; i < 2000; i++) {
            uint64_t s = msamples; while (msamples == s) clk1();
            int mv = t->m_evol, jv = t->j_env;
            if (mv == 0 && pm != 0) { if (mfirst < 0) mfirst = i; else { mlast = i; mc++; } }
            if (jv == 0 && pj != 0) { if (jfirst < 0) jfirst = i; else { jlast = i; jc++; } }
            pm = mv; pj = jv;
        }
        printf("   EP%d: %.1f / %.1f\n", ep, mc ? (double)(mlast - mfirst) / mc : 0.0, jc ? (double)(jlast - jfirst) / jc : 0.0);
    }

    printf("== 11. shape rewritten mid-step (period 50, shape 0C rewritten 37 samples after the last step): samples to the next step\n");
    {
        reset(); wr(7, 0x3f); wr(8, 0x10); wr(11, 50); wr(12, 0); wr(13, 0x0c); samples(300);
        int pm = t->m_evol, pj = t->j_env; int i = 0;
        while (t->m_evol == pm) { uint64_t s = msamples; while (msamples == s) clk1(); }
        samples(37); wr(13, 0x0c);
        pm = t->m_evol; pj = t->j_env; int md = -1, jd = -1;
        for (i = 0; i < 400 && (md < 0 || jd < 0); i++) {
            uint64_t s = msamples; while (msamples == s) clk1();
            if (md < 0 && t->m_evol != pm) md = i + 1;
            if (jd < 0 && t->j_env != pj) jd = i + 1;
        }
        printf("   ay8910sv %d (MAME: the count runs on, 100 - 37 - the write's own samples), jt49 %d\n", md, jd);
    }

    printf("== 12. one channel, fixed volume v (tone / noise off): ay8910sv ch_val (MAME legacy, 1 kOhm) | jt49 A (COMP 0)\n");
    reset(); wr(7, 0x3f);
    for (int v = 0; v < 16; v++) {
        wr(8, v); wr(9, 0); wr(10, 0); samples(3);
        int cv = (int16_t)(t->m_ch_val & 0xffff);
        printf("   v%-2d ch_val %6d  jt49 A %3d  jt49 sound %4d  mix %6d\n", v, cv, t->j_a, t->j_sound, ((int32_t)(t->m_mix << 14)) >> 14);
    }
    printf("done\n");
    return 0;
}
