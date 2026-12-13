// Copyright (C) 2026 Rodimus
// V35 functional runner (Verilator, tb_v35): SingleStepTests V20 v1 files run on x86sv35; final registers and RAM
// are compared (no cycle / bus comparison: the V35 bus is not the V20's). The instruction bytes are placed in memory
// behind the loaded queue; the test ends at the second non-prefix opcode taken from the queue.
//   s35 [-n N] [-i index] [-s] file.MOO.gz ...
// Skipped (counted as "skip"): tests touching the internal data area FFE00-FFFFF (IDB = FF), and instructions whose
// V35 meaning differs from the V20's: 63 (BRKN), F1 (BRKS), D8-DF / 66 / 67 (FPO traps), 0F 25 2D 91 92 94 95 9C 9E.
// POP PSW / RETI restore F0, F1, IBRK and MF on the V35 (constant on the V20): PSW bits 1, 3, 5, 15 not compared there.
#include "Vtb_v35.h"
#include "moo.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static Vtb_v35 *top;
static uint8_t mem[1 << 20];
static bool trace = false;

static const uint8_t PFX[] = {0x26, 0x2E, 0x36, 0x3E, 0xF0, 0xF2, 0xF3, 0x64, 0x65};
static bool is_pfx(uint8_t b) { for (uint8_t p : PFX) if (p == b) return true; return false; }

static void tick() { top->eval(); top->clk = 1; top->eval(); top->clk = 0; top->eval(); }
static void set_w(uint32_t *w, int bit, int n, uint32_t v) {
    for (int i = 0; i < n; i++) { int b = bit + i; if ((v >> i) & 1) w[b / 32] |= 1u << (b % 32); else w[b / 32] &= ~(1u << (b % 32)); }
}
static uint32_t get_w(const uint32_t *w, int bit, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) { int b = bit + i; v |= ((w[b / 32] >> (b % 32)) & 1u) << i; }
    return v;
}

enum { OK, FAIL, SKIP };
struct Result { int st = OK; std::vector<std::string> notes; };

static bool skip_test(const moo::Test &t, uint8_t &opc) {
    size_t i = 0;
    while (i < t.bytes.size() && is_pfx(t.bytes[i])) i++;
    opc = i < t.bytes.size() ? t.bytes[i] : 0x90;
    if (opc == 0x63 || opc == 0xF1 || opc == 0x66 || opc == 0x67 || (opc >= 0xD8 && opc <= 0xDF)) return true;
    if (opc == 0x0F && i + 1 < t.bytes.size()) {
        uint8_t o2 = t.bytes[i + 1];
        if (o2 == 0x25 || o2 == 0x2D || o2 == 0x91 || o2 == 0x92 || o2 == 0x94 || o2 == 0x95 || o2 == 0x9C || o2 == 0x9E) return true;
    }
    for (auto &m : t.init.ram) if ((m.first & 0xFFFFF) >= 0xFFE00) return true;
    for (auto &m : t.fina.ram) if ((m.first & 0xFFFFF) >= 0xFFE00) return true;
    return false;
}

static Result run(const moo::Test &t) {
    Result res;
    uint8_t opc;
    if (skip_test(t, opc)) { res.st = SKIP; return res; }
    memset(mem, 0x90, sizeof mem);
    std::map<uint32_t, uint8_t> init_ram, fina_ram;
    for (auto &m : t.init.ram) { mem[m.first & 0xFFFFF] = m.second; init_ram[m.first & 0xFFFFF] = m.second; }
    for (auto &m : t.fina.ram) fina_ram[m.first & 0xFFFFF] = m.second;
    size_t ql = t.init.queue.size() > 6 ? 6 : t.init.queue.size();
    uint32_t cs = t.init.regs[moo::R_CS], ip = t.init.regs[moo::R_IP];
    for (size_t k = ql; k < t.bytes.size(); k++) mem[((cs << 4) + ((ip + k) & 0xFFFF)) & 0xFFFFF] = t.bytes[k];

    top->reset = 1; top->tl_en = 0; top->tl_fast = 1; top->din = 0x9090; top->p1_i = 0xFF; top->sec = 0; top->dec_q = 0;
    tick(); tick();
    top->reset = 0;
    for (int i = 0; i < 7; i++) top->tl_regs[i] = 0;
    for (int r = 0; r < moo::R_NUM; r++) set_w(top->tl_regs, r * 16, 16, t.init.regs[r]);
    uint64_t qv = 0;
    for (size_t i = 0; i < ql; i++) qv |= (uint64_t)t.init.queue[i] << (8 * i);
    top->tl_qlen = ql; top->tl_queue = qv;
    top->tl_en = 1;
    tick();
    top->tl_en = 0;

    int opn = 0, pfxn = 0;
    std::vector<uint32_t> writes;
    bool done = false;
    for (int guard = 0; guard < 200000 && !done; guard++) {
        uint32_t a = top->addr & 0xFFFFF;
        top->din = top->iostb_n ? (uint16_t)(mem[a & ~1u] | (mem[(a | 1u) & 0xFFFFF] << 8)) : 0xFFFF;
        top->eval();
        if (top->cpu_ce) {
            if (trace && top->tstate == 3 && (!top->mstb_n || !top->iostb_n))
                printf("   %c %05X %04X ube%d\n", top->r_w ? 'R' : 'W', a, top->r_w ? top->din : top->dout, top->ube_n);
            if (top->tstate == 3 && !top->r_w && !top->mstb_n) {
                if (!(a & 1)) { mem[a] = top->dout & 0xFF; writes.push_back(a); }
                if (!top->ube_n) { uint32_t b = (a | 1u) & 0xFFFFF; mem[b] = top->dout >> 8; writes.push_back(b); }
            }
            if (top->dbg_pop && is_pfx(top->dbg_qb)) pfxn++;
            if (top->dbg_pop && !is_pfx(top->dbg_qb)) { if (++opn == 2) done = true; else pfxn = 0; }
        }
        if (!done) tick();
    }
    if (!done) { res.st = FAIL; res.notes.push_back("no end (timeout)"); }

    bool psw_x = opc == 0x9D || opc == 0xCF;
    tick();                             // write-back of the finished instruction; dbg_ip = the next opcode's address
    uint32_t *dr = top->dbg_regs;
    uint16_t ip_got = get_w(dr, moo::R_IP * 16, 16) - pfxn;   // the next instruction's start (its prefixes included)
    for (int r = 0; r < moo::R_NUM; r++) {
        uint16_t got = get_w(dr, r * 16, 16);
        uint16_t exp = (t.fina.mask & (1 << r)) ? t.fina.regs[r] : t.init.regs[r];
        uint16_t m = (r == moo::R_FLAGS && psw_x) ? 0x7FD5 : 0xFFFF;
        if (r == moo::R_IP) got = ip_got;
        if ((got ^ exp) & m) {
            res.st = FAIL;
            char b[96]; snprintf(b, sizeof b, "reg %s exp %04X got %04X", moo::reg_name[r], exp, got);
            res.notes.push_back(b);
        }
    }
    for (auto &m : fina_ram)
        if (mem[m.first] != m.second) {
            res.st = FAIL;
            char b[96]; snprintf(b, sizeof b, "mem %05X exp %02X got %02X", m.first, m.second, mem[m.first]);
            res.notes.push_back(b);
        }
    for (uint32_t a : writes) {
        if (fina_ram.count(a)) continue;
        auto it = init_ram.find(a);
        if ((it == init_ram.end() && mem[a] != 0x90) || (it != init_ram.end() && it->second != mem[a])) {
            res.st = FAIL;
            char b[96]; snprintf(b, sizeof b, "mem %05X unexpected write %02X", a, mem[a]);
            res.notes.push_back(b);
        }
    }
    return res;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    size_t nmax = (size_t)-1;
    long only = -1;
    bool stop = false, all = false;
    std::vector<std::string> files;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-n" && i + 1 < argc) nmax = strtoul(argv[++i], 0, 0);
        else if (a == "-i" && i + 1 < argc) only = strtol(argv[++i], 0, 0);
        else if (a == "-s") stop = true;
        else if (a == "-a") all = true;
        else if (a == "-d") trace = true;
        else if (a[0] != '+') files.push_back(a);
    }
    top = new Vtb_v35;
    top->clk = 0; top->eval();
    printf("%-14s %6s %6s %6s %6s\n", "file", "tests", "pass", "fail", "skip");
    long tot[4] = {};
    for (auto &fn : files) {
        moo::File f = moo::load(fn);
        std::string base = fn.substr(fn.find_last_of('/') + 1);
        if (base.size() > 7 && base.substr(base.size() - 7) == ".MOO.gz") base = base.substr(0, base.size() - 7);
        if (!f.error.empty()) { printf("%-14s ERROR %s\n", base.c_str(), f.error.c_str()); continue; }
        long cnt[4] = {};
        int shown = 0;
        for (size_t i = 0; i < f.tests.size() && i < nmax; i++) {
            if (only >= 0 && (long)i != only) continue;
            const moo::Test &t = f.tests[i];
            Result r = run(t);
            cnt[0]++;
            cnt[r.st == OK ? 1 : r.st == FAIL ? 2 : 3]++;
            if (r.st == FAIL && all) printf("F %u %s\n", t.index, t.name.c_str());
            if (r.st == FAIL && (shown < 3 || only >= 0)) {
                shown++;
                printf("# %s #%u %s bytes:", base.c_str(), t.index, t.name.c_str());
                for (auto b : t.bytes) printf(" %02X", b);
                printf("\n");
                for (auto &s : r.notes) printf("    %s\n", s.c_str());
                if (stop) break;
            }
        }
        printf("%-14s %6ld %6ld %6ld %6ld\n", base.c_str(), cnt[0], cnt[1], cnt[2], cnt[3]);
        fflush(stdout);
        for (int k = 0; k < 4; k++) tot[k] += cnt[k];
    }
    if (files.size() > 1) printf("%-14s %6ld %6ld %6ld %6ld\n", "TOTAL", tot[0], tot[1], tot[2], tot[3]);
    delete top;
    return 0;
}
