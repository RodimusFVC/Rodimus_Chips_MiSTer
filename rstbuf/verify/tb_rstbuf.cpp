// tb_rstbuf.cpp - lockstep rstbuf (RTL, Verilator) against MAME's rst_buffer_device (ref_rstbuf.h).
// usage: Vrstbuf rand <steps> <seed>   exit 0 = no mismatch
#include "Vrstbuf.h"
#include "verilated.h"
#include "ref_rstbuf.h"
#include <cstdio>
#include <cstdlib>
#include <random>

int main(int argc, char **argv)
{
    long steps = argc > 2 ? atol(argv[2]) : 1000000;
    unsigned seed = argc > 3 ? atoi(argv[3]) : 1;
    std::mt19937 rng(seed);
    Vrstbuf t;
    rst_buffer_device ref;
    const u8 mask[3] = {0x08, 0x10, 0x20};
    t.clk = 0; t.rst = 1; t.pos = 0; t.in = 0; t.eval();
    t.clk = 1; t.eval(); t.clk = 0; t.rst = 0; t.eval();
    long bad = 0, ints = 0, both = 0;
    unsigned prev = 0;
    for (long n = 0; n < steps; n++) {
        if (rng() % 50000 == 0) t.pos = rng() & 1;          // modification: fixed per board, switched rarely
        unsigned in = t.in;
        for (int k = 0; k < 3; k++) if (rng() % 7 == 0) in ^= 1u << k;
        t.in = in; t.eval();
        // before the edge: still the old buffer
        u8 vb = t.pos ? ref.get_vector_pos() : ref.get_vector_neg();
        if (t.int_o != (ref.m_input_buffer != 0) || t.vec != vb) bad++;
        // MAME: every line change reaches sync_input; unchanged lines are repeated at random (a latch's pending
        // callback fires on every write)
        for (int k = 0; k < 3; k++) {
            bool chg = ((in ^ prev) >> k) & 1;
            if (chg || rng() % 3 == 0) ref.sync_input((in >> k) & 1, mask[k]);
        }
        prev = in;
        t.clk = 1; t.eval(); t.clk = 0; t.eval();
        u8 va = t.pos ? ref.get_vector_pos() : ref.get_vector_neg();
        if (t.int_o != ref.m_int_cb.line || t.int_o != (ref.m_input_buffer != 0) || t.vec != va) {
            if (bad < 10) printf("step %ld: in %u rtl int %d vec %02X ref int %d buf %02X vec %02X\n", n, in, t.int_o,
                                 t.vec, ref.m_int_cb.line, ref.m_input_buffer, va);
            bad++;
        }
        ints += t.int_o; both += (ref.m_input_buffer & 0x30) == 0x30;
    }
    printf("rstbuf lockstep: %ld steps seed %u, int asserted %ld, RST18+RST28 together %ld, mismatches %ld\n",
           steps, seed, ints, both, bad);
    return bad ? 1 : 0;
}
