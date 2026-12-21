// tb_rgb_mame: rp2c0xsv_rgb (Verilator) vs MAME's ppu2c0x_rgb_device::init_palette_tables (verbatim, verify/mame/),
// synthetic 0xC0-byte palette (random 0..7, NOT a real palette ROM). 8 emphasis x 64 colours, per RGB device type.
#include "Vrgb.h"
#include "ref_ppu.h"
#include <cstdio>
#include <cstdlib>
#include <random>
int main() {
    std::mt19937 rng(12345);
    int bad = 0, n = 0;
    for (int type = 1; type <= 6; type++) {
        static uint8_t pal[192];
        for (int i = 0; i < 192; i++) pal[i] = rng() & 7;
        ref_set_identity(false);
        void* mp = ref_new(type, pal);
        Vrgb d;
        auto clk = [&]() { d.clk = 0; d.eval(); d.clk = 1; d.eval(); };
        for (int a = 0; a < 192; a++) { d.pal_we = 1; d.pal_a = a; d.pal_d = pal[a]; clk(); }
        d.pal_we = 0;
        int tb = 0;
        for (int e = 0; e < 8; e++) for (int c = 0; c < 64; c++) {
            d.col = c; d.emph = e; clk(); clk();
            uint32_t m = ref_pen_rgb(mp, e * 64 + c);
            int mr = (m >> 16) & 255, mg = (m >> 8) & 255, mb = m & 255;
            n++;
            // the 2C04 clone family may differ in MAME (own init_palette_tables); report per type
            if (d.r8 != mr || d.g8 != mg || d.b8 != mb) { if (tb++ < 3) printf("  type %d emph %d col %d rtl %d,%d,%d mame %d,%d,%d\n", type, e, c, d.r8, d.g8, d.b8, mr, mg, mb); bad++; }
        }
        printf("type %d: %d mismatches / 512\n", type, tb);
        ref_free(mp);
    }
    printf("rgb vs MAME: %d mismatches over %d entries\n", bad, n);
    return bad != 0;
}
