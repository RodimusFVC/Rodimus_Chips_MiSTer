// tb_sega68k_decrypt.cpp - equivalence of sega68k_decrypt against fd1089 / fd1094 instanced directly (tb_top.sv).
//
// Every clock n the bench presents one access (chip, op, a, din) and the FD1094 events to the wrapper and the
// FD1094 reference; one of the two FD1089 references takes the access per its own contract (ping-pong). Each key
// port (wrapper, FD1094 ref, both FD1089 refs) is a C++ read of one 8 KB key image with one clock of latency.
// Checked every clock:
//   ready / fd1094_state / fd1094_irq  = the FD1094 reference's
//   key_a                              = the FD1094 ref's key address while not ready or for an FD1094 access,
//                                        else the key address of the FD1089 ref that took the access
//   dout (access n - LAT)              chip 0: din; chip 1 / 2: the FD1089 ref's dout for that access; chip 3: the
//                                        FD1094 ref's dout. FD1089 / FD1094 accesses are compared when the wrapper was
//                                        ready in the access clock; FD1089 accesses also need op unchanged in the next
//                                        clock (the FD1089 contract), others are counted as skipped.
// Usage: Vtb_top [all | rnd sw evt optog hold rst ...] [--seeds N] [--cycles M]
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#ifndef LAT
#define LAT 2
#endif

struct Acc { int chip, op; uint32_t a; uint16_t din; bool ready; };

struct Stats {
    uint64_t clocks = 0, cmp_none = 0, cmp_89 = 0, cmp_94 = 0, skip_op = 0, skip_rdy = 0, keya = 0, stat = 0;
    uint64_t ev_reset = 0, ev_iack = 0, ev_rte = 0, ev_cmp = 0, cmp_hit = 0, multi = 0, chip_sw = 0, newkey = 0;
    uint64_t fail = 0;
    void add(const Stats &o)
    {
        clocks += o.clocks; cmp_none += o.cmp_none; cmp_89 += o.cmp_89; cmp_94 += o.cmp_94; skip_op += o.skip_op;
        skip_rdy += o.skip_rdy; keya += o.keya; stat += o.stat; ev_reset += o.ev_reset; ev_iack += o.ev_iack;
        ev_rte += o.ev_rte; ev_cmp += o.ev_cmp; cmp_hit += o.cmp_hit; multi += o.multi; chip_sw += o.chip_sw;
        newkey += o.newkey; fail += o.fail;
    }
};

struct Mode {
    const char *name;
    double p_chip;              // chance per access of a new chip value
    int    chip_bias;           // -1 uniform, else this chip 3 / 4 of the time
    double p_op;                // chance per access of flipping op (1.0 = every clock)
    int    hold_min, hold_max;  // clocks an access is held (68000 bus cycle); 1 = new access every clock
    double p_iack, p_rte, p_cmp, p_reset, p_multi;
};

static const Mode MODES[] = {
    //  name     p_chip  bias  p_op   hold   iack    rte     cmp     reset    multi
    {"rnd",    1.0/32,  -1, 1.0/8,  1, 1,  0.002,  0.002,  0.004,  0.0002,  0.0},
    {"sw",     1.0,     -1, 1.0/8,  1, 1,  0.002,  0.002,  0.004,  0.0002,  0.0},
    {"evt",    1.0/64,   3, 1.0/8,  1, 1,  0.03,   0.03,   0.05,   0.002,   0.01},
    {"optog",  1.0/16,  -1, 1.0,    1, 1,  0.002,  0.002,  0.004,  0.0002,  0.0},
    {"hold",   1.0/256, -1, 1.0/4,  4, 12, 0.002,  0.002,  0.004,  0.0002,  0.0},
    {"rst",    1.0/4,   -1, 1.0/8,  1, 1,  0.01,   0.01,   0.02,   0.01,    0.0},
};

struct Bench {
    Vtb_top *t;
    std::mt19937_64 rng;
    uint8_t key[8192];
    std::vector<Acc> hist;                  // by clock (ring)
    std::vector<int> op_at;                 // op presented to the wrapper, by clock (ring)
    uint32_t ka_dut = 0, ka_94 = 0, ka_a = 0, ka_b = 0;
    Acc refacc[2] = {};                     // access each FD1089 ref took on its last access clock
    uint64_t n = 0;
    Stats s;
    int shown = 0;
    static constexpr int RING = 64;

    explicit Bench(uint64_t seed) : t(new Vtb_top), rng(seed), hist(RING), op_at(RING) { newkey(); }
    ~Bench() { t->final(); delete t; }

    uint32_t rnd(uint32_t m) { return uint32_t(rng() % m); }
    bool chance(double p) { return std::uniform_real_distribution<double>(0, 1)(rng) < p; }

    void newkey()
    {
        for (auto &k : key) k = rnd(8) == 0 ? 0 : uint8_t(rng());
    }

    uint32_t addr()
    {
        switch (rnd(5)) {
        case 0: return rnd(8);                                              // vector words (FD1094 vector rules)
        case 1: return (rnd(0x7FF) + 1) << 12 | rnd(4);                     // FD1094 alternate key path
        case 2: return rnd(0x8000);                                         // low program space
        default: return rnd(1u << 23);
        }
    }

    void fail(const char *what, uint64_t clk, uint32_t got, uint32_t exp, const Acc *acc)
    {
        s.fail++;
        if (shown++ < 12) {
            if (acc)
                printf("  MISMATCH %s clock %llu: got %04x expected %04x (chip %d op %d a %06x din %04x ready %d)\n", what,
                       (unsigned long long)clk, got, exp, acc->chip, acc->op, acc->a, acc->din, acc->ready);
            else
                printf("  MISMATCH %s clock %llu: got %x expected %x\n", what, (unsigned long long)clk, got, exp);
        }
    }

    // one clock: present access cur + events, check, rising edge
    void step(const Acc &cur, int rst, int iack, int rte, int cmp, int creg, uint32_t cimm)
    {
        int p = n & 1;                                              // FD1089 ref taking this access
        const Acc &prev = hist[(n + RING - 1) % RING];

        t->chip = cur.chip; t->op = cur.op; t->a = cur.a; t->din = cur.din;
        t->ev_reset = rst; t->ev_iack = iack; t->ev_rte = rte; t->ev_cmp = cmp; t->cmp_reg = creg; t->cmp_imm = cimm;
        t->key_d = key[ka_dut]; t->r94_kd = key[ka_94]; t->r89a_kd = key[ka_a]; t->r89b_kd = key[ka_b];
        t->r94_en = cur.chip == 3;
        // ref p: the access clock (a / op); its din / chip / key byte belong to nothing: noise
        // ref 1-p: the clock after its access (op held, din / chip / key byte of that access)
        refacc[p] = cur;
        uint8_t  c_p  = rnd(4);
        uint16_t d_p  = uint16_t(rng());
        uint8_t  c_q  = refacc[1 - p].chip == 3 ? 0 : refacc[1 - p].chip;
        if (p == 0) {
            t->r89a_a = cur.a; t->r89a_op = cur.op; t->r89a_chip = c_p; t->r89a_din = d_p;
            t->r89b_a = refacc[1].a; t->r89b_op = refacc[1].op; t->r89b_chip = c_q; t->r89b_din = refacc[1].din;
        } else {
            t->r89b_a = cur.a; t->r89b_op = cur.op; t->r89b_chip = c_p; t->r89b_din = d_p;
            t->r89a_a = refacc[0].a; t->r89a_op = refacc[0].op; t->r89a_chip = c_q; t->r89a_din = refacc[0].din;
        }
        t->clk = 0;
        t->eval();

        Acc here = cur;
        here.ready = t->ready;
        hist[n % RING] = here;
        op_at[n % RING] = cur.op;

        // status
        s.stat++;
        if (t->ready != t->r94_ready) fail("ready", n, t->ready, t->r94_ready, nullptr);
        if (t->st != t->r94_st) fail("fd1094_state", n, t->st, t->r94_st, nullptr);
        if (t->irq != t->r94_irq) fail("fd1094_irq", n, t->irq, t->r94_irq, nullptr);
        // key address
        uint32_t ka_ref = (!t->ready || cur.chip == 3) ? t->r94_ka : (p == 0 ? t->r89a_ka : t->r89b_ka);
        s.keya++;
        if (t->key_a != ka_ref) fail("key_a", n, t->key_a, ka_ref, &here);
        // output of access n - LAT
        if (n >= LAT + 1) {
            uint64_t k = n - LAT;
            const Acc &ak = hist[k % RING];
            int op_next = op_at[(k + 1) % RING];
            uint32_t exp = 0;
            bool check = true;
            if (ak.chip == 0) { exp = ak.din; s.cmp_none++; }
            else if (!ak.ready) { check = false; s.skip_rdy++; }
            else if (ak.chip == 3) { exp = t->r94_dout; s.cmp_94++; }
            else if (op_next != ak.op) { check = false; s.skip_op++; }
            else { exp = (k & 1) ? t->r89b_dout : t->r89a_dout; s.cmp_89++; }
            if (check && t->dout != exp) fail("dout", n, t->dout, exp, &ak);
        }
        ka_dut = t->key_a; ka_94 = t->r94_ka; ka_a = t->r89a_ka; ka_b = t->r89b_ka;
        if (cur.chip != prev.chip) s.chip_sw++;

        t->clk = 1;
        t->eval();
        n++;
        s.clocks++;
    }

    void run(const Mode &m, uint64_t cycles)
    {
        // power-up reset
        Acc cur{rnd(4) == 0 ? 3 : int(rnd(4)), int(rnd(2)), addr(), uint16_t(rng()), false};
        for (int i = 0; i < 4; i++) step(cur, 1, 0, 0, 0, 0, 0);
        s.ev_reset++;
        int held = 0;
        int rst_left = 0;
        while (s.clocks < cycles) {
            if (held <= 0) {
                if (chance(m.p_chip))
                    cur.chip = (m.chip_bias >= 0 && rnd(4) != 0) ? m.chip_bias : int(rnd(4));
                if (chance(m.p_op)) cur.op ^= 1;
                cur.a = addr();
                cur.din = uint16_t(rng());
                held = m.hold_min + int(rnd(m.hold_max - m.hold_min + 1));
            }
            held--;
            int rst = 0, iack = 0, rte = 0, cmp = 0, creg = 0;
            uint32_t cimm = 0;
            if (rst_left > 0) { rst = 1; rst_left--; }
            else if (chance(m.p_reset)) {
                rst = 1; rst_left = int(rnd(4)); s.ev_reset++;
                if (rnd(4) == 0) { newkey(); s.newkey++; }
            }
            bool multi = chance(m.p_multi);
            if (multi || chance(m.p_iack)) { iack = 1; s.ev_iack++; }
            if (multi || chance(m.p_rte)) { rte = 1; s.ev_rte++; }
            if (multi || chance(m.p_cmp)) {
                cmp = 1; s.ev_cmp++;
                creg = rnd(2) ? 0 : int(rnd(8));
                cimm = uint32_t(rng());
                if (rnd(2)) cimm = (cimm & 0xFFFF0000u) | 0xFFFFu;
                if (creg == 0 && (cimm & 0xFFFF) == 0xFFFF) s.cmp_hit++;
            }
            if (multi) s.multi++;
            step(cur, rst, iack, rte, cmp, creg, cimm);
        }
    }
};

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    std::vector<std::string> jobs;
    int seeds = 4;
    uint64_t cycles = 1000000;
    for (int i = 1; i < argc; i++) {
        std::string x = argv[i];
        if (x == "--seeds" && i + 1 < argc) seeds = atoi(argv[++i]);
        else if (x == "--cycles" && i + 1 < argc) cycles = strtoull(argv[++i], nullptr, 0);
        else if (x == "all") for (auto &m : MODES) jobs.push_back(m.name);
        else if (x[0] != '+') jobs.push_back(x);
    }
    if (jobs.empty()) for (auto &m : MODES) jobs.push_back(m.name);
    Stats tot;
    printf("sega68k_decrypt equivalence, LATENCY %d, %d seed(s) x %llu clocks per job\n", LAT, seeds,
           (unsigned long long)cycles);
    for (auto &j : jobs) {
        const Mode *m = nullptr;
        for (auto &mm : MODES) if (j == mm.name) m = &mm;
        if (!m) { printf("unknown job %s\n", j.c_str()); return 2; }
        Stats js;
        for (int sd = 0; sd < seeds; sd++) {
            Bench b(0x5e6a68d0ULL * 1000 + sd * 7919 + std::hash<std::string>{}(j));
            b.run(*m, cycles);
            js.add(b.s);
        }
        printf("%-6s clocks %10llu | dout compared: none %9llu fd1089 %9llu fd1094 %9llu | skipped: op %8llu not-ready %6llu"
               " | key_a %10llu | events: reset %6llu iack %7llu rte %7llu cmp %7llu (hit %7llu) multi %6llu | chip changes %8llu"
               " new keys %5llu | mismatches %llu\n",
               j.c_str(), (unsigned long long)js.clocks, (unsigned long long)js.cmp_none, (unsigned long long)js.cmp_89,
               (unsigned long long)js.cmp_94, (unsigned long long)js.skip_op, (unsigned long long)js.skip_rdy,
               (unsigned long long)js.keya, (unsigned long long)js.ev_reset, (unsigned long long)js.ev_iack,
               (unsigned long long)js.ev_rte, (unsigned long long)js.ev_cmp, (unsigned long long)js.cmp_hit,
               (unsigned long long)js.multi, (unsigned long long)js.chip_sw, (unsigned long long)js.newkey,
               (unsigned long long)js.fail);
        tot.add(js);
    }
    uint64_t cmp = tot.cmp_none + tot.cmp_89 + tot.cmp_94;
    printf("TOTAL  clocks %llu, dout compared %llu (none %llu, fd1089 %llu, fd1094 %llu), key_a %llu, status %llu, "
           "events %llu, mismatches %llu -> %s\n",
           (unsigned long long)tot.clocks, (unsigned long long)cmp, (unsigned long long)tot.cmp_none,
           (unsigned long long)tot.cmp_89, (unsigned long long)tot.cmp_94, (unsigned long long)tot.keya,
           (unsigned long long)tot.stat,
           (unsigned long long)(tot.ev_reset + tot.ev_iack + tot.ev_rte + tot.ev_cmp), (unsigned long long)tot.fail,
           tot.fail ? "FAIL" : "PASS");
    return tot.fail ? 1 : 0;
}
