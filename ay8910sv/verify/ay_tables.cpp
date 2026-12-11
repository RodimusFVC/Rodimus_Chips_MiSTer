// ay_tables: output tables for ay8910sv, computed by MAME's own build_mixer_table() (ay8910_ref.h).
//   ay_tables <kind 0-3> <flags> <load_a> <load_b> <load_c>
// kind: 0 AY-3-8910, 1 AY-3-8912, 2 AY-3-8913, 3 YM2149. flags: MAME's set_flags() value (1 legacy, 2 single output,
// 4 discrete, 8 resistor). Prints one value per line (gen_tables.py packs them into SV parameters):
//   vol <ch> <j> <n>   env <ch> <j> <n>   t3d <k> <n>   (n = round(32768 x value), see ay_bench.h)
// For single-output flags the vol / env tables are those of the same flags without AY8910_SINGLE_OUTPUT, and every
// one of MAME's 8 x 32 x 32 x 32 tied-output entries is checked against the 969-entry table (exit 2 on a mismatch).
#include "ay_bench.h"

int main(int argc, char **argv)
{
    if (argc != 6) { fprintf(stderr, "usage: ay_tables <kind> <flags> <load_a> <load_b> <load_c>\n"); return 1; }
    AyCfg c;
    c.kind = atoi(argv[1]) & 3;
    c.flags = (int)strtol(argv[2], nullptr, 0);
    for (int i = 0; i < 3; i++) c.load[i] = atoi(argv[3 + i]);
    c.mix3d = (c.flags & AY8910_SINGLE_OUTPUT) != 0;
    if ((c.flags & AY8910_RESISTOR_OUTPUT) && (c.flags & AY8910_SINGLE_OUTPUT)) { fprintf(stderr, "resistor output is three-output only\n"); return 1; }
    if (c.mix3d && c.kind == K_YM2149) { fprintf(stderr, "tied outputs are not provided for the YM2149\n"); return 1; }

    AyRef a;
    try { a.start(c); } catch (const std::exception &e) { fprintf(stderr, "MAME: %s\n", e.what()); return 1; }
    printf("cfg kind=%d (%s) flags=0x%x loads=%d,%d,%d\n", c.kind, kind_name(c.kind), c.flags, c.load[0], c.load[1], c.load[2]);
    for (int ch = 0; ch < 3; ch++)
        for (int j = 0; j < 16; j++) printf("vol %d %d %d\n", ch, j, a.table_val(ch, j, 0));
    int nenv = (c.kind == K_YM2149) ? 32 : 16;
    for (int ch = 0; ch < 3; ch++)
        for (int j = 0; j < 32; j++) printf("env %d %d %d\n", ch, j, j < nenv ? a.table_val(ch, j, 1) : 0);
    if (c.mix3d) {
        std::vector<int32_t> t3(969, INT32_MIN);
        long checked = 0;
        for (int e = 0; e < 8; e++)
            for (int j2 = 0; j2 < 16; j2++)
                for (int j1 = 0; j1 < 16; j1++)
                    for (int j0 = 0; j0 < 16; j0++) {
                        int indx = (e << 15) | (j2 << 10) | (j1 << 5) | j0;
                        int32_t v = qfix((double)a.R->m_vol3d_table[indx], 18);
                        int k = code3_addr(chan_code(j0, e & 1), chan_code(j1, (e >> 1) & 1), chan_code(j2, (e >> 2) & 1));
                        if (t3[k] == INT32_MIN) t3[k] = v;
                        else if (t3[k] != v) { fprintf(stderr, "tied-output entry %d differs between orders (%d / %d)\n", indx, t3[k], v); return 2; }
                        checked++;
                    }
        for (int k = 0; k < 969; k++) {
            if (t3[k] == INT32_MIN) { fprintf(stderr, "tied-output entry %d never produced\n", k); return 2; }
            printf("t3d %d %d\n", k, t3[k]);
        }
        printf("check3d %ld\n", checked);
    }
    return 0;
}
