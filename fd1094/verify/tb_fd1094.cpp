// tb_fd1094.cpp -- lockstep: Verilator model of rtl/fd1094.sv against MAME's code (fd1094_ref.h, extracted verbatim).
// Modes (all fork one process per job, summed at the end):
//   exh : every 16-bit word x every state (256) x both IRQ modes, at a spread of (address, vector, key bytes) configs
//   rnd : random (address, word, key byte, state, irq mode, vector, enable, opcode) vectors
//   evt : random event sequences (reset / iack / rte / CMPI.L, also simultaneous) interleaved with accesses
//   pass: enable = 0 (and opcode = 0) pass-through, over random state traffic
// Per clock the bench checks: key_addr (MAME's key index) and `ready` before the edge; after the edge the output that
// is LAT clocks old, and (when ready) state_o / irq_o against MAME's state() / m_irqmode.
// The key ROM is a C++ array with the 1-clock-latency read port the chip assumes (key_data = keymem[key_addr of the
// previous clock]). Exit 0 = no mismatch, 1 = DIVERGENCE (first one printed to stderr).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include "Vfd1094.h"
#include "verilated.h"
#include "fd1094_ref.h"

#ifndef LAT
#define LAT 2
#endif

static uint64_t rs;                                    // xorshift64*
static inline uint64_t rnd64() { rs ^= rs >> 12; rs ^= rs << 25; rs ^= rs >> 27; return rs * 2685821657736338717ULL; }
static inline uint32_t rnd(uint32_t n) { return (uint32_t)((rnd64() >> 11) % n); }

struct Counters {
    uint64_t cycles = 0, compared = 0, passthru = 0, decrypted = 0, masked = 0, state_cmp = 0;
    uint64_t ev_reset = 0, ev_iack = 0, ev_rte = 0, ev_cmp = 0, cmp_hit = 0, ev_multi = 0, irq_acc = 0, vec_acc = 0, alt_acc = 0;
};

struct In {
    bool ev_reset = false, ev_iack = false, ev_rte = false, ev_cmp = false;
    uint8_t cmp_reg = 0; uint32_t cmp_imm = 0;
    bool enable = true, opcode = true, vec = false;
    uint32_t addr = 0; uint16_t din = 0;
};

struct Exp { bool valid; uint16_t w; };

struct Rig {
    Vfd1094 *d;
    uint8_t keymem[8192];
    fd1094_device *ref = nullptr;
    std::deque<Exp> q;
    uint8_t kd = 0;
    int age = -1000;                                   // posedges since the last reset-event posedge (<-1 = unknown)
    Counters c;
    const char *tag = "";
    uint64_t cyc = 0;

    Rig() {
        d = new Vfd1094;
        for (auto &k : keymem) k = (uint8_t)rnd64();
        ref = new fd1094_device(keymem);
        d->clk = 0; d->ev_reset = 0; d->ev_iack = 0; d->ev_rte = 0; d->ev_cmp = 0; d->cmp_reg = 0; d->cmp_imm = 0;
        d->enable = 0; d->addr = 0; d->din = 0; d->opcode = 0; d->vector_fetch = 0; d->key_data = 0;
        d->eval();
    }
    ~Rig() { d->final(); delete d; delete ref; }

    [[noreturn]] void fail(const char *what, uint64_t got, uint64_t want, const In &i) {
        fprintf(stderr, "DIVERGENCE [%s] cycle %llu: %s got %llx want %llx | addr %06x din %04x en %d op %d vec %d "
                        "ev r%d i%d t%d c%d reg %d imm %08x | ref state %02x irq %d key[0..3] %02x %02x %02x %02x\n",
                tag, (unsigned long long)cyc, what, (unsigned long long)got, (unsigned long long)want, i.addr, i.din,
                i.enable, i.opcode, i.vec, i.ev_reset, i.ev_iack, i.ev_rte, i.ev_cmp, i.cmp_reg, i.cmp_imm,
                ref->state(), (int)ref->m_irqmode, keymem[0], keymem[1], keymem[2], keymem[3]);
        exit(1);
    }

    // MAME's key index (fd1094.cpp: decrypt_one, "for address xx0000-xx0006 (but only if >= 000008)")
    static uint32_t key_index(uint32_t address) {
        if ((address & 0x0ffc) == 0 && address >= 4) return (address & 0x1fff) | 0x1000;
        return address & 0x1fff;
    }

    bool ready_now() const { return age >= 5; }

    void cycle(const In &i) {
        d->ev_reset = i.ev_reset; d->ev_iack = i.ev_iack; d->ev_rte = i.ev_rte; d->ev_cmp = i.ev_cmp;
        d->cmp_reg = i.cmp_reg; d->cmp_imm = i.cmp_imm;
        d->enable = i.enable; d->addr = i.addr; d->din = i.din; d->opcode = i.opcode; d->vector_fetch = i.vec;
        d->key_data = kd;
        d->clk = 0; d->eval();

        const bool rdy = ready_now();
        if (age >= -100) { if ((bool)d->ready != rdy) fail("ready", d->ready, rdy, i); }
        const uint32_t ka = d->key_addr;
        if (rdy && ka != key_index(i.addr)) fail("key_addr", ka, key_index(i.addr), i);

        Exp e; e.valid = rdy;
        if (!(i.enable && i.opcode)) { e.w = i.din; c.passthru++; }
        else {
            e.w = ref->decrypt_one(i.addr, i.din, keymem, ref->state(), i.vec);
            c.decrypted++;
            if (e.w == 0xffff) c.masked++;
            if (ref->m_irqmode) c.irq_acc++;
            if (i.addr < 4) c.vec_acc++;
            if (key_index(i.addr) != (i.addr & 0x1fff)) c.alt_acc++;
        }

        d->clk = 1; d->eval();
        kd = keymem[ka];                               // ROM latches the address presented this clock
        cyc++; c.cycles++;

        // events, MAME order of effect; priority reset > cmp > iack > rte
        const int nev = i.ev_reset + i.ev_iack + i.ev_rte + i.ev_cmp;
        if (nev > 1) c.ev_multi++;
        c.ev_reset += i.ev_reset; c.ev_iack += i.ev_iack; c.ev_rte += i.ev_rte; c.ev_cmp += i.ev_cmp;
        if (i.ev_reset) { ref->device_reset(); age = 0; }
        else {
            if (age > -100 && age < 100) age++;
            // MAME's cmp_callback does its own D0 / FFFF check; an ev_cmp that does not hit is no event at all: it does
            // not shadow iack / rte (the bench only needs `hit` for the priority and the counter)
            const bool hit = i.ev_cmp && i.cmp_reg == 0 && (i.cmp_imm & 0xffff) == 0xffff;
            if (i.ev_cmp) ref->cmp_callback(i.cmp_reg, i.cmp_imm);
            if (hit) c.cmp_hit++;
            else if (i.ev_iack) { device_t dv; ref->irq_callback(dv, 1 + (int)(i.cmp_imm % 7)); }
            else if (i.ev_rte) ref->rte_callback(1);
        }

        q.push_back(e);
        if ((int)q.size() == LAT) {
            Exp x = q.front(); q.pop_front();
            if (x.valid) {
                c.compared++;
                if (d->dout != x.w) fail("dout", d->dout, x.w, i);
            }
        }
        if (ready_now()) {
            c.state_cmp++;
            if (d->state_o != ref->state()) fail("state_o", d->state_o, ref->state(), i);
            if ((bool)d->irq_o != ref->m_irqmode) fail("irq_o", d->irq_o, ref->m_irqmode, i);
        }
    }

    // random accesses --------------------------------------------------------------------------------------------
    uint32_t rnd_addr() {
        switch (rnd(8)) {
            case 0: return rnd(16);                                          // vector / low
            case 1: return (rnd(0x7ff) + 1) << 12 | rnd(4);                  // alt-key addresses (bits 11:2 zero, >= 4)
            case 2: return (rnd(2) ? 0x1000u : 0x2000u) | rnd(4);
            case 3: return rnd(0x2000);
            case 4: return rnd(0x7fffff) & ~0x1ffcu | (rnd(4) << 0) | (rnd(2) ? 0x1000u : 0);
            default: return rnd(0x800000);
        }
    }
    In rnd_access(bool allow_pass = true) {
        In i;
        i.addr = rnd_addr();
        i.din = (uint16_t)rnd64();
        i.vec = rnd(2);
        i.enable = allow_pass ? rnd(8) != 0 : true;
        i.opcode = allow_pass ? rnd(8) != 0 : true;
        // key byte at the index this access uses: random per access, but never keys 0..3 (loaded constants)
        const uint32_t idx = key_index(i.addr);
        if (idx >= 4) keymem[idx] = (uint8_t)rnd64();
        return i;
    }
    void epoch() {                                      // new random key, reset, wait for ready (idle accesses)
        In r = rnd_access(); r.ev_reset = true; cycle(r);
        for (auto &k : keymem) k = (uint8_t)rnd64();       // after the reset cycle: its own access still used the old key
        for (int n = 0; n < 8; n++) { In a = rnd_access(); cycle(a); }
    }
    In rnd_event(In i, bool multi) {
        const uint32_t p = rnd(100);
        if (p < 3) { i.ev_reset = true; if (multi && rnd(2)) { i.ev_iack = rnd(2); i.ev_rte = rnd(2); i.ev_cmp = rnd(2); } }
        else if (p < 15) i.ev_iack = true;
        else if (p < 27) i.ev_rte = true;
        else if (p < 45) i.ev_cmp = true;
        else if (multi && p < 48) { i.ev_cmp = rnd(2); i.ev_iack = rnd(2); i.ev_rte = rnd(2); }
        if (i.ev_cmp || (i.ev_reset && multi)) {
            i.cmp_reg = rnd(2) ? 0 : rnd(8);
            const uint32_t lo = rnd(4) ? 0xffffu : (uint32_t)(rnd64() & 0xffff);
            uint32_t hi;
            switch (rnd(5)) {
                case 0: hi = rnd(0x100); break;                              // 0x00xx
                case 1: hi = 0x100 | rnd(0x100); break;                      // 0x01xx
                case 2: hi = 0x200 | rnd(0x100); break;                      // 0x02xx
                case 3: hi = 0x300 | rnd(0x100); break;                      // 0x03xx
                default: hi = (uint32_t)(rnd64() & 0xffff); break;           // anything (bits above 0x3ff ignored)
            }
            i.cmp_imm = hi << 16 | lo;
        } else i.cmp_imm = (uint32_t)rnd64();            // iack carries a random "line"; cmp_reg/cmp_imm must be ignored
        return i;
    }
};

// ------------------------------------------------------------------------------------------------ jobs
struct Opts { uint64_t cycles = 4000000; int seeds = 4; int stride = 1; int ncfg = 16; bool mut = false; int jobs = 16; };

static void job_exh(Rig &r, int cfg, const Opts &o) {
    static const struct { uint32_t addr; bool vec; } L[] = {
        {0, 1}, {1, 1}, {2, 1}, {3, 1}, {2, 0}, {0, 0}, {3, 0}, {0x1000, 0}, {0x1002, 0}, {0x2001, 0}, {5, 0}, {0x1234, 0},
        {0x40003, 1}, {0x1fff, 0}, {0x3000, 1}, {0x7fffff, 0}, {1, 0}, {0x0fff, 0}, {0x600000, 0}, {0x2003, 1}
    };
    r.tag = "exh";
    rs = 0x1234567ULL * (cfg + 1) + 99;
    for (auto &k : r.keymem) k = (uint8_t)rnd64();
    const uint32_t addr = L[cfg % 20].addr; const bool vec = L[cfg % 20].vec;
    const uint32_t idx = Rig::key_index(addr);
    // power-up reset
    { In a; a.ev_reset = true; r.cycle(a); r.cycle(a); }
    for (int n = 0; n < 8; n++) { In a; r.cycle(a); }
    auto words = [&]() {
        for (uint32_t w = (cfg * 13) % o.stride; w < 65536; w += o.stride) {
            In a; a.addr = addr; a.din = (uint16_t)w; a.vec = vec; r.cycle(a);
        }
    };
    const uint8_t base0 = r.keymem[0];
    // IRQ mode off: state set by CMPI.L #0x01SSFFFF, D0
    for (int st = 0; st < 256; st++) {
        In e; e.ev_cmp = true; e.cmp_reg = 0; e.cmp_imm = (0x100u | st) << 16 | 0xffff; r.cycle(e);
        words();
    }
    // IRQ mode on: key[0] = state, reset to load it, then an interrupt acknowledge
    for (int st = 0; st < 256; st++) {
        In e; e.ev_reset = true; r.cycle(e);
        r.keymem[0] = (uint8_t)st;                       // after the reset cycle (its access still used the old key[0])
        for (int n = 0; n < 7; n++) { In a; r.cycle(a); }
        In k; k.ev_iack = true; r.cycle(k);
        words();
    }
    r.keymem[0] = base0; (void)idx;
}

static void job_rnd(Rig &r, uint64_t seed, const Opts &o) {
    r.tag = "rnd";
    rs = seed * 0x9E3779B97F4A7C15ULL + 12345;
    r.epoch();
    uint64_t done = 0;
    while (done < o.cycles) {
        if (rnd(20000) == 0) r.epoch();
        // random (state, irq mode): set by events, then a burst of random vectors under it
        In e; e.ev_cmp = true; e.cmp_reg = 0; e.cmp_imm = ((rnd(2) ? 0x100u : 0u) | rnd(256)) << 16 | 0xffff;
        r.cycle(e);
        if (rnd(2)) { In k = r.rnd_access(); k.ev_iack = true; r.cycle(k); }
        for (int n = 0; n < 8; n++) { In a = r.rnd_access(); r.cycle(a); done++; }
    }
}

static void job_evt(Rig &r, uint64_t seed, const Opts &o) {
    r.tag = "evt";
    rs = seed * 0xD1B54A32D192ED03ULL + 777;
    r.epoch();
    uint64_t done = 0;
    while (done < o.cycles) {
        In a = r.rnd_access();
        if (r.ready_now() && rnd(100) < 40) a = r.rnd_event(a, true);
        else if (!r.ready_now() && rnd(100) < 3) a = r.rnd_event(a, true);   // events while loading: only resets matter
        if (!r.ready_now() && !a.ev_reset) { a.ev_iack = a.ev_rte = a.ev_cmp = false; }
        if (rnd(50000) == 0) { r.epoch(); continue; }
        r.cycle(a);
        if (a.ev_reset && rnd(4) == 0) for (auto &k : r.keymem) k = (uint8_t)rnd64();   // new key for the next load
        done++;
    }
}

static void job_pass(Rig &r, uint64_t seed, const Opts &o) {
    r.tag = "pass";
    rs = seed * 0xA24BAED4963EE407ULL + 31;
    r.epoch();
    for (uint64_t n = 0; n < o.cycles; n++) {
        In a = r.rnd_access();
        if (rnd(2)) a.enable = false; else a.opcode = false;
        if (r.ready_now() && rnd(100) < 30) a = r.rnd_event(a, false), a.enable = rnd(2), a.opcode = rnd(2);
        if (!r.ready_now() && !a.ev_reset) { a.ev_iack = a.ev_rte = a.ev_cmp = false; }
        r.cycle(a);
    }
}

// ------------------------------------------------------------------------------------------------ driver
struct Job { char kind; uint64_t arg; };

static void print_counters(const Counters &c, const char *what) {
    printf("%-10s cycles %llu, compared %llu (decrypted %llu, pass %llu, masked->FFFF %llu, IRQ-mode %llu, addr<4 %llu, alt-key addr %llu), "
           "state compares %llu, events: reset %llu iack %llu rte %llu cmp %llu (cmp hit %llu, simultaneous %llu)\n",
           what, (unsigned long long)c.cycles, (unsigned long long)c.compared, (unsigned long long)c.decrypted,
           (unsigned long long)c.passthru, (unsigned long long)c.masked, (unsigned long long)c.irq_acc, (unsigned long long)c.vec_acc,
           (unsigned long long)c.alt_acc, (unsigned long long)c.state_cmp, (unsigned long long)c.ev_reset, (unsigned long long)c.ev_iack,
           (unsigned long long)c.ev_rte, (unsigned long long)c.ev_cmp, (unsigned long long)c.cmp_hit, (unsigned long long)c.ev_multi);
}

static int run_job(const Job &j, const Opts &o, Counters &out) {
    Rig r;
    switch (j.kind) {
        case 'x': job_exh(r, (int)j.arg, o); break;
        case 'r': job_rnd(r, j.arg, o); break;
        case 'e': job_evt(r, j.arg, o); break;
        case 'p': job_pass(r, j.arg, o); break;
    }
    out = r.c;
    return 0;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    std::string mode = argc > 1 ? argv[1] : "all";
    Opts o;
    for (int a = 2; a < argc; a++) {
        std::string s = argv[a];
        if (s == "--cycles" && a + 1 < argc) o.cycles = strtoull(argv[++a], 0, 0);
        else if (s == "--seeds" && a + 1 < argc) o.seeds = atoi(argv[++a]);
        else if (s == "--stride" && a + 1 < argc) o.stride = atoi(argv[++a]);
        else if (s == "--cfgs" && a + 1 < argc) o.ncfg = atoi(argv[++a]);
        else if (s == "--jobs" && a + 1 < argc) o.jobs = atoi(argv[++a]);
        else if (s == "--mut") o.mut = true;
    }
    std::vector<Job> jobs;
    if (mode == "all" || mode == "exh") for (int c = 0; c < o.ncfg; c++) jobs.push_back({'x', (uint64_t)c});
    if (mode == "all" || mode == "rnd") for (int s = 0; s < o.seeds; s++) jobs.push_back({'r', (uint64_t)s + 1});
    if (mode == "all" || mode == "evt") for (int s = 0; s < o.seeds; s++) jobs.push_back({'e', (uint64_t)s + 1});
    if (mode == "all" || mode == "pass") jobs.push_back({'p', 1});

    // fork: one process per job, at most o.jobs at a time; each reports its counters through a pipe
    struct Child { pid_t pid; int fd; Job j; };
    std::vector<Child> running;
    Counters tot[4]; int nfail = 0;
    const char *names[4] = {"exh", "rnd", "evt", "pass"};
    auto kind_ix = [](char k) { return k == 'x' ? 0 : k == 'r' ? 1 : k == 'e' ? 2 : 3; };
    auto reap = [&]() {
        int st; pid_t p = wait(&st);
        for (size_t i = 0; i < running.size(); i++) if (running[i].pid == p) {
            Counters c; ssize_t n = read(running[i].fd, &c, sizeof c); close(running[i].fd);
            const bool ok = WIFEXITED(st) && WEXITSTATUS(st) == 0 && n == (ssize_t)sizeof c;
            if (!ok) nfail++;
            else {
                Counters &t = tot[kind_ix(running[i].j.kind)];
                t.cycles += c.cycles; t.compared += c.compared; t.passthru += c.passthru; t.decrypted += c.decrypted; t.masked += c.masked;
                t.state_cmp += c.state_cmp; t.ev_reset += c.ev_reset; t.ev_iack += c.ev_iack; t.ev_rte += c.ev_rte; t.ev_cmp += c.ev_cmp;
                t.cmp_hit += c.cmp_hit; t.ev_multi += c.ev_multi; t.irq_acc += c.irq_acc; t.vec_acc += c.vec_acc; t.alt_acc += c.alt_acc;
            }
            running.erase(running.begin() + i); return;
        }
    };
    for (const Job &j : jobs) {
        while ((int)running.size() >= o.jobs) reap();
        int fds[2]; if (pipe(fds)) return 2;
        fflush(stdout); fflush(stderr);
        pid_t p = fork();
        if (p == 0) {
            close(fds[0]);
            Counters c; int rc = run_job(j, o, c);
            if (write(fds[1], &c, sizeof c) != (ssize_t)sizeof c) _exit(2);
#ifdef COV
            exit(rc);                                   // coverage build: let gcov write its counters
#else
            _exit(rc);
#endif
        }
        close(fds[1]);
        running.push_back({p, fds[0], j});
    }
    while (!running.empty()) reap();
    for (int k = 0; k < 4; k++) if (tot[k].cycles) print_counters(tot[k], names[k]);
    uint64_t cmpd = 0, ev = 0;
    for (auto &t : tot) { cmpd += t.compared; ev += t.ev_reset + t.ev_iack + t.ev_rte + t.ev_cmp; }
    printf("TOTAL compared outputs %llu, events %llu, failed jobs %d\n", (unsigned long long)cmpd, (unsigned long long)ev, nfail);
    if (nfail) { fprintf(stderr, "DIVERGENCE: %d job(s) failed\n", nfail); return 1; }
    printf("PASS: 0 mismatches\n");
    return 0;
}
