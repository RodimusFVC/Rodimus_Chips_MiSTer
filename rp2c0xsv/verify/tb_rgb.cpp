// tb_rgb: functional check of rp2c0xsv_rgb (ROM load order, emphasis forcing, 8-bit expansion). usage: tb_rgb
#include "Vrgb.h"
#include <cstdio>
int main() {
    Vrgb d; int bad = 0;
    auto clk = [&]() { d.clk = 0; d.eval(); d.clk = 1; d.eval(); };
    for (int c = 0; c < 64; c++) for (int ch = 0; ch < 3; ch++) {
        d.pal_we = 1; d.pal_a = c * 3 + ch; d.pal_d = ((c + ch * 3) & 7) | 0xF8; clk();
    }
    d.pal_we = 0;
    for (int c = 0; c < 64; c++) for (int e = 0; e < 8; e++) {
        d.col = c; d.emph = e; clk(); clk();
        int er = (c & 7), eg = ((c + 3) & 7), eb = ((c + 6) & 7);
        if (e & 1) er = 7; if (e & 2) eg = 7; if (e & 4) eb = 7;
        static const int x8[8] = {0, 36, 73, 109, 146, 182, 219, 255};
        if (d.r != er || d.g != eg || d.b != eb || d.r8 != x8[er] || d.g8 != x8[eg] || d.b8 != x8[eb]) {
            if (bad++ < 5) printf("rgb mismatch col %d emph %d: %d%d%d\n", c, e, d.r, d.g, d.b);
        }
    }
    printf("rgb: %d mismatches over 512 col/emph combos\n", bad);
    return bad != 0;
}
