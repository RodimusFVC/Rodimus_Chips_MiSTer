// tb_6802.cpp -- directed test of the m6800sv top, MODEL "MC6802": on-chip RAM at $0000-$007F (RE high) answers
// inside the chip (x_cs = 0, external memory untouched); with RE low the same addresses go to the external bus.
#include "Vm6800sv.h"
#include "verilated.h"
#include <cstdio>
#include <vector>
int main() {
    // program at $F000: LDAA #$5A; STAA $10; CLRA; LDAA $10; STAA $8000; LDAB $20; STAB $8001; BRA *
    std::vector<uint8_t> mem(65536, 0x00);
    const uint8_t prog[] = {0x86, 0x5A, 0x97, 0x10, 0x4F, 0x96, 0x10, 0xB7, 0x80, 0x00, 0xD6, 0x20, 0xF7, 0x80, 0x01, 0x20, 0xFE};
    for (unsigned i = 0; i < sizeof prog; i++) mem[0xF000 + i] = prog[i];
    mem[0xFFFE] = 0xF0; mem[0xFFFF] = 0x00;
    mem[0x0010] = 0xEE; mem[0x0020] = 0x77;              // external bytes under the RAM window
    int fails = 0;
    for (int re = 1; re >= 0; re--) {
        Vm6800sv *t = new Vm6800sv;
        std::vector<uint8_t> m = mem;
        t->halt_n = 1; t->mr = 1; t->re = re; t->irq_n = 1; t->nmi_n = 1; t->cen4 = 1; t->reset_n = 0;
        int ext_low_writes = 0;
        for (int i = 0; i < 4000; i++) {
            if (i == 20) t->reset_n = 1;
            t->d = m[t->a]; t->clk = 0; t->eval();
            // write strobe at the end of the bus cycle: the core's cyc_end is internal; use the phase via e/q:
            // commit on the clk where E falls (e high now, low after the edge)
            int e_before = t->e;
            t->clk = 1; t->eval();
            if (e_before && !t->e && !t->rw && t->x_cs) { m[t->a] = t->dout; if (t->a < 0x80) ext_low_writes++; }
        }
        // RAM window: with RE high, $10 is internal: ext $8000 gets $5A, external $10 untouched (EE), and LDAB $20
        // reads the internal RAM (0 after power-up in this model), not the external 77.
        printf("RE=%d: ext[$8000]=%02X ext[$0010]=%02X ext[$8001]=%02X ext writes below $80: %d\n",
               re, m[0x8000], m[0x0010], m[0x8001], ext_low_writes);
        if (re) fails += (m[0x8000] != 0x5A) + (m[0x0010] != 0xEE) + (m[0x8001] == 0x77) + (ext_low_writes != 0);
        else    fails += (m[0x8000] != 0x5A) + (m[0x0010] != 0x5A) + (m[0x8001] != 0x77);
        delete t;
    }
    printf("%s\n", fails ? "FAIL" : "PASS");
    return fails != 0;
}
