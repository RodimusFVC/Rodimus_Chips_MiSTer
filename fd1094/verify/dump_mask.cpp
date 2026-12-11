// dump_mask.cpp -- prints MAME's masked-opcode lookup (built by MAME's own constructor code in fd1094_ref.h) as
// "<key_F> <hi byte, 2 hex> <lo-7 pattern, 32 hex>" lines for gen_mask.py. Bit n of the pattern = word v with
// (v >> 1) == hi:n, i.e. the table is indexed by val[15:1] (val[0] is ignored by MAME: ((val >> 1) & 7)).
#include <cstdio>
#include "fd1094_ref.h"
int main(int argc, char **argv) {
    FILE *f = argc > 1 ? std::fopen(argv[1], "w") : stdout;
    if (!f) return 1;
    static uint8_t key[8192];
    fd1094_device d(key);
    for (int kf = 0; kf < 2; kf++)
        for (int hi = 0; hi < 256; hi++) {
            std::fprintf(f, "%d %02x ", kf, hi);
            for (int nib = 31; nib >= 0; nib--) {            // 128 bits, MSB nibble first
                int n = 0;
                for (int b = 0; b < 4; b++) {
                    int lo7 = nib * 4 + b;                    // val[7:1]
                    unsigned val = (hi << 8) | (lo7 << 1);
                    n |= ((d.m_masked_opcodes_lookup[kf][val >> 4] >> ((val >> 1) & 7)) & 1) << b;
                }
                std::fprintf(f, "%x", n);
            }
            std::fprintf(f, "\n");
        }
    if (f != stdout) std::fclose(f);
    return 0;
}
