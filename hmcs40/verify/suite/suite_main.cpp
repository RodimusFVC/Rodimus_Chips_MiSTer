//============================================================================
//  HMCS40 differential test suite: rtl/rodimus/hmcs40/hmcs40.sv vs MAME's
//  UNMODIFIED cpu/hmcs40 core. Bar: MAME parity.
//
//  Each test: identical architectural state + identical program words + identical
//  port-input pins are pushed into both models, both execute exactly ONE
//  instruction, then every architecturally visible bit is compared.
//============================================================================
#include "Vhmcs40_suite_tb.h"
#include "verilated.h"
#include "oracle.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <type_traits>

#define TB(f)  hmcs40_suite_tb__DOT__##f
#define CPU(f) hmcs40_suite_tb__DOT__u_wrap__DOT__u_mcu__DOT__##f

static Vhmcs40_suite_tb *dut;
static hmcs40_oracle    *ora;

static void tick() { dut->clk = 0; dut->eval(); dut->clk = 1; dut->eval(); }

static const int S_TOP = 1;

// ------------------------------------------------------------- RTL accessors
static void rtl_set(const hmcs40_state &s)
{
    dut->CPU(a) = s.a; dut->CPU(b) = s.b; dut->CPU(x) = s.x; dut->CPU(spx) = s.spx;
    dut->CPU(y) = s.y; dut->CPU(spy) = s.spy; dut->CPU(s) = s.s; dut->CPU(c) = s.c;
    dut->CPU(stack0) = s.stack[0]; dut->CPU(stack1) = s.stack[1];
    dut->CPU(stack2) = s.stack[2]; dut->CPU(stack3) = s.stack[3];
    dut->CPU(tc) = s.tc; dut->CPU(cf) = s.cf; dut->CPU(ie) = s.ie;
    dut->CPU(iri) = s.iri; dut->CPU(irt) = s.irt;
    dut->CPU(if0) = s.iflag[0]; dut->CPU(if1) = s.iflag[1]; dut->CPU(tf) = s.tf;
    dut->CPU(prescaler) = s.prescaler;
    dut->CPU(r_lat0) = s.r[0]; dut->CPU(r_lat1) = s.r[1]; dut->CPU(r_lat2) = s.r[2];
    dut->CPU(r_lat3) = s.r[3]; dut->CPU(r_lat4) = s.r[4]; dut->CPU(r_lat5) = s.r[5];
    dut->CPU(r_lat6) = s.r[6]; dut->CPU(r_lat7) = s.r[7];
    dut->CPU(d_lat) = s.d;
    dut->CPU(block_int) = s.block_int;
    dut->CPU(eint_line) = s.eint_line;
    dut->CPU(int0_q) = s.intp[0]; dut->CPU(int1_q) = s.intp[1];
}

static void rtl_get(hmcs40_state &s)
{
    s.a = dut->CPU(a); s.b = dut->CPU(b); s.x = dut->CPU(x); s.spx = dut->CPU(spx);
    s.y = dut->CPU(y); s.spy = dut->CPU(spy); s.s = dut->CPU(s); s.c = dut->CPU(c);
    s.pc = dut->CPU(pc); s.pc_upper = dut->CPU(pc_upper);
    s.stack[0] = dut->CPU(stack0); s.stack[1] = dut->CPU(stack1);
    s.stack[2] = dut->CPU(stack2); s.stack[3] = dut->CPU(stack3);
    s.tc = dut->CPU(tc); s.cf = dut->CPU(cf); s.ie = dut->CPU(ie);
    s.iri = dut->CPU(iri); s.irt = dut->CPU(irt);
    s.iflag[0] = dut->CPU(if0); s.iflag[1] = dut->CPU(if1); s.tf = dut->CPU(tf);
    s.prescaler = dut->CPU(prescaler);
    s.r[0] = dut->CPU(r_lat0); s.r[1] = dut->CPU(r_lat1); s.r[2] = dut->CPU(r_lat2);
    s.r[3] = dut->CPU(r_lat3); s.r[4] = dut->CPU(r_lat4); s.r[5] = dut->CPU(r_lat5);
    s.r[6] = dut->CPU(r_lat6); s.r[7] = dut->CPU(r_lat7);
    s.d = dut->CPU(d_lat);
    s.block_int = dut->CPU(block_int);
    s.prev_pc = 0; s.op = 0; s.prev_op = 0; s.i = 0;
    s.intp[0] = dut->CPU(int0_q); s.intp[1] = dut->CPU(int1_q);
    s.eint_line = dut->CPU(eint_line); s.halt = 0;
}

// settle the RTL at S_TOP with a clean reset, ready for state injection
static void rtl_reset()
{
    dut->reset = 1;
    for (int i = 0; i < 20; i++) tick();
    dut->reset = 0;
    for (int i = 0; i < 200 && dut->CPU(state) != S_TOP; i++) tick();
}

// run exactly one instruction: wait for the fetch commit, then back to S_TOP
static bool rtl_step_one(int budget = 400)
{
    int guard = 0;
    // leave S_TOP
    while (dut->CPU(state) == S_TOP && guard++ < budget) tick();
    // run until settled back at S_TOP (all writebacks landed)
    while (dut->CPU(state) != S_TOP && guard++ < budget) tick();
    return guard < budget;
}

// ------------------------------------------------------------------ compare
struct Diff { const char *field; long got, want; };

static void cmpf(std::vector<Diff> &d, const char *f, long got, long want)
{ if (got != want) d.push_back({ f, got, want }); }

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    unsigned CTX = 8, SEED = 1;
    int OPBEGIN = 0x000, OPEND = 0x3ff, MAXFAIL = 2, STEPS = 1;
    bool IRQ = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ctx")   && i+1 < argc) CTX = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i+1 < argc) SEED = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--begin") && i+1 < argc) OPBEGIN = strtol(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--end") && i+1 < argc) OPEND = strtol(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--maxfail") && i+1 < argc) MAXFAIL = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--steps") && i+1 < argc) STEPS = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--irq")) IRQ = true;
    }

    dut = new Vhmcs40_suite_tb;
    if (getenv("DBG")) {
        for (int i = 0; i < 16384; i++) dut->TB(rom)[i] = 0x00;
        rtl_reset();
        printf("after reset: state=%d pc=$%03X cen=%d\n", dut->CPU(state), dut->CPU(pc), dut->cen_o);
        dut->CPU(pc) = 0x0A1;
        printf("injected pc=$%03X\n", dut->CPU(pc));
        dut->eval();
        printf("after bare eval pc=$%03X n_pc=$%03X pc_fixedup=$%03X lpu_pend=%d state=%d\n",
               dut->CPU(pc), dut->CPU(n_pc), dut->CPU(pc_fixedup), dut->CPU(lpu_pend), dut->CPU(state));
        for (int i = 0; i < 40; i++) { tick();
            printf("  t%02d state=%d cen=%d pc=$%03X fetch_pc=$%03X rom_req=%d rom_addr=$%03X op=$%03X\n",
                   i, dut->CPU(state), dut->cen_o, dut->CPU(pc), dut->CPU(fetch_pc),
                   dut->CPU(rom_req), dut->CPU(rom_addr), dut->CPU(op_cur)); }
        return 0;
    }
    static hmcs40_oracle oracle;
    ora = &oracle;
    ora->begin();
    if (!ora->state_ok()) { printf("oracle state map incomplete: %s\n", ora->missing()); return 1; }

    long n_tests = 0, n_fail = 0;
    std::vector<std::string> report;
    // per-opcode pass/fail, keyed by the mnemonic MAME's disassembler gives
    std::vector<int> op_fail(0x400, 0), op_run(0x400, 0);

    for (int op = OPBEGIN; op <= OPEND; op++) {
        for (unsigned ctx = 0; ctx < CTX; ctx++) {
            std::mt19937 rng(SEED * 0x9E3779B1u ^ (unsigned(op) << 8) ^ ctx);
            auto rnd = [&](int m) { return int(rng() % m); };

            hmcs40_state in{};
            in.a = rnd(16); in.b = rnd(16); in.x = rnd(16); in.spx = rnd(16);
            in.y = rnd(16); in.spy = rnd(16); in.s = rnd(2); in.c = rnd(2);
            in.tc = rnd(16); in.cf = 0;
            in.ie = IRQ ? rnd(2) : 0; in.iri = IRQ ? rnd(2) : 0; in.irt = IRQ ? rnd(2) : 0;
            in.iflag[0] = rnd(2); in.iflag[1] = rnd(2); in.tf = rnd(2);
            in.prescaler = 0;
            for (int i = 0; i < 8; i++) in.r[i] = rnd(16);
            in.d = rng() & 0xffff;
            in.intp[0] = IRQ ? rnd(2) : 0; in.intp[1] = IRQ ? rnd(2) : 0;
            in.eint_line = IRQ ? rnd(2) : 0; in.halt = 0; in.block_int = IRQ ? rnd(2) : 0;
            for (int i = 0; i < 4; i++) in.stack[i] = rng() & 0x7ff;
            // PC is the one register that cannot be injected: hmcs40.sv consumes
            // pc_fixedup on the S_TOP->fetch edge and it does not re-derive from a
            // poked pc. So both models simply start at the natural reset PC.
            in.pc = 0x7ff;
            in.pc_upper = 0;
            in.prev_pc = in.pc; in.op = 0; in.prev_op = 0; in.i = 0;

            // identical port-input pins
            u8  rin[8]; for (int i = 0; i < 8; i++) rin[i] = rnd(16);
            u16 din = rng() & 0xffff;

            // identical RAM, generated already-folded so aliases agree
            u8 ram[256];
            { std::mt19937 rr(SEED ^ 0xBEEF ^ (unsigned(op) << 4) ^ ctx);
              u8 canon[256]; for (int i = 0; i < 256; i++) canon[i] = rr() & 0xf;
              for (int i = 0; i < 256; i++) ram[i] = canon[hmcs40_oracle::fold160(i)]; }

            // identical program words; opcode under test at in.pc
            u16 prog[2048];
            { std::mt19937 rp(SEED ^ 0xC0DE ^ (unsigned(op) << 3) ^ ctx);
              for (int i = 0; i < 2048; i++) prog[i] = rp() & 0x3ff; }
            prog[in.pc & 0x7ff] = u16(op);

            // ---- oracle ----
            ora->select();
            memcpy(ora->memory().wprog, prog, sizeof(prog));
            memcpy(ora->memory().data, ram, 256);
            for (int i = 0; i < 8; i++) ora->ports().r_in[i] = rin[i];
            ora->ports().d_in = din;
            ora->set_state(in);
            for (int k = 0; k < STEPS; k++) ora->step();
            hmcs40_state o_out; ora->get_state(o_out);

            // ---- RTL ----
            rtl_reset();
            for (int i = 0; i < 2048; i++) {
                dut->TB(rom)[2*i]     = prog[i] & 0xff;
                dut->TB(rom)[2*i + 1] = (prog[i] >> 8) & 0xff;
            }
            for (int i = 0; i < 256; i++) dut->CPU(dram)[i] = ram[i];
            dut->r0_in = rin[0]; dut->r1_in = rin[1]; dut->r2_in = rin[2]; dut->r3_in = rin[3];
            dut->r4_in = rin[4]; dut->r5_in = rin[5]; dut->r6_in = rin[6]; dut->r7_in = rin[7];
            dut->d_in = din; dut->int0_in = in.intp[0]; dut->int1_in = in.intp[1]; dut->hlt_in = 0;
            rtl_set(in);
            bool ok = true;
            for (int k = 0; k < STEPS; k++) ok = ok && rtl_step_one();
            hmcs40_state r_out; rtl_get(r_out);

            // ---- compare ----
            std::vector<Diff> d;
            if (!ok) d.push_back({ "rtl_timeout", 1, 0 });
            cmpf(d,"a",r_out.a,o_out.a);       cmpf(d,"b",r_out.b,o_out.b);
            cmpf(d,"x",r_out.x,o_out.x);       cmpf(d,"spx",r_out.spx,o_out.spx);
            cmpf(d,"y",r_out.y,o_out.y);       cmpf(d,"spy",r_out.spy,o_out.spy);
            cmpf(d,"s",r_out.s,o_out.s);       cmpf(d,"c",r_out.c,o_out.c);
            cmpf(d,"pc",r_out.pc,o_out.pc);
            cmpf(d,"tc",r_out.tc,o_out.tc);    cmpf(d,"cf",r_out.cf,o_out.cf);
            cmpf(d,"if0",r_out.iflag[0],o_out.iflag[0]);
            cmpf(d,"if1",r_out.iflag[1],o_out.iflag[1]);
            cmpf(d,"tf",r_out.tf,o_out.tf);
            cmpf(d,"ie",r_out.ie,o_out.ie);
            cmpf(d,"iri",r_out.iri,o_out.iri);
            cmpf(d,"irt",r_out.irt,o_out.irt);
            cmpf(d,"d",r_out.d,o_out.d);
            for (int i = 0; i < 8; i++) { char nm[8]; snprintf(nm,sizeof nm,"r%d",i);
                if (r_out.r[i] != o_out.r[i]) d.push_back({ strdup(nm), r_out.r[i], o_out.r[i] }); }
            for (int i = 0; i < 4; i++) if (r_out.stack[i] != o_out.stack[i])
                { char nm[10]; snprintf(nm,sizeof nm,"stack%d",i); d.push_back({ strdup(nm), r_out.stack[i], o_out.stack[i] }); }
            for (int i = 0; i < 256; i++) if (dut->CPU(dram)[i] != ora->memory().data[i])
                { char nm[12]; snprintf(nm,sizeof nm,"ram[%02X]",i);
                  d.push_back({ strdup(nm), dut->CPU(dram)[i], ora->memory().data[i] }); break; }

            n_tests++;
            op_run[op]++;
            if (!d.empty()) {
                n_fail++; op_fail[op]++;
                if (op_fail[op] <= MAXFAIL) {
                    char buf[512];
                    memcpy(ora->memory().wprog, prog, sizeof(prog));
                    std::string dis = ora->disasm(in.pc & 0x7ff);
                    snprintf(buf,sizeof buf,"op $%03X %-18s ctx%u pc=$%03X a=%X b=%X x=%X y=%X s=%d c=%d d=$%04X",
                             op, dis.c_str(), ctx, in.pc, in.a, in.b, in.x, in.y, in.s, in.c, in.d);
                    std::string line = buf;
                    for (auto &f : d) { snprintf(buf,sizeof buf,"\n      %-10s rtl=%ld mame=%ld", f.field, f.got, f.want); line += buf; }
                    report.push_back(line);
                }
            }
        }
    }

    printf("\n=== HMCS40 differential suite ===\n");
    printf("tests %ld   failures %ld   (%.2f%%)\n", n_tests, n_fail, 100.0*n_fail/n_tests);
    int distinct = 0; for (int op = 0; op < 0x400; op++) if (op_fail[op]) distinct++;
    printf("failing opcodes: %d distinct\n\n", distinct);
    for (size_t i = 0; i < report.size() && i < 40; i++) printf("%s\n", report[i].c_str());
    return n_fail ? 1 : 0;
}
