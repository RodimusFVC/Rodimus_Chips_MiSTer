//============================================================================
//  ALPHA-8201 WRAPPER differential: rtl/rodimus/hmcs40/alpha8201.sv vs MAME's
//  UNMODIFIED alpha8201.cpp + cpu/hmcs40. Both run the REAL Talbot 8201 ROM
//  from reset with identical mcu_start / bus_dir stimulus; after every MCU
//  instruction the entire 1KB shared RAM is compared.
//
//  This is the layer the opcode suite does not reach, and the layer that
//  generates the writes corrupting Talbot's $63D2 dispatch vector.
//============================================================================
#include "Vwrap_tb.h"
#include "verilated.h"
#include "wrap_oracle.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#define TB(f)   wrap_tb__DOT__##f
#define WRP(f)  wrap_tb__DOT__u_wrap__DOT__##f
#define CPU(f)  wrap_tb__DOT__u_wrap__DOT__u_mcu__DOT__##f

static Vwrap_tb *dut;
static void tick() { dut->clk = 0; dut->eval(); dut->clk = 1; dut->eval(); }
static const int S_TOP = 1;

static bool rtl_step_one(int budget = 20000)
{
    int g = 0;
    while (dut->CPU(state) == S_TOP && g++ < budget) tick();
    while (dut->CPU(state) != S_TOP && g++ < budget) tick();
    return g < budget;
}

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    long N = 200000;
    int  START = 1, BUSDIR = 1;
    long TOGGLE = 0;   // Talbot ISR pattern period, in MCU instructions
    long EXTWR  = 0;   // Z80 ext-port writes per MCU instruction window (collision test)
    // MCU ROM hex lives outside the tree: $HMCS40_ROM, or --rom <file> (see Makefile run_wrap)
    const char *romfile = getenv("HMCS40_ROM") ? getenv("HMCS40_ROM") : "../hmcs40/rom/alpha8201_mcu.hex";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--n") && i+1 < argc) N = atol(argv[++i]);
        else if (!strcmp(argv[i], "--start") && i+1 < argc) START = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--busdir") && i+1 < argc) BUSDIR = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--rom") && i+1 < argc) romfile = argv[++i];
        else if (!strcmp(argv[i], "--toggle") && i+1 < argc) TOGGLE = atol(argv[++i]);
        else if (!strcmp(argv[i], "--extwr") && i+1 < argc) EXTWR = atol(argv[++i]);
    }

    // ---- load the real MCU ROM ----
    std::vector<u8> rom;
    { FILE *f = fopen(romfile, "r");
      if (!f) { printf("cannot open %s\n", romfile); return 1; }
      unsigned v; while (fscanf(f, "%x", &v) == 1) rom.push_back(u8(v)); fclose(f); }
    printf("MCU ROM %s: %zu bytes\n", romfile, rom.size());
    if (rom.size() < 4096) { printf("rom too small\n"); return 1; }

    static wrap_oracle ora;
    ora.begin();
    for (size_t i = 0; i + 1 < rom.size() && i/2 < 2048; i += 2)
        ora.mcu().memory().wprog[i/2] = u16(rom[i] | (rom[i+1] << 8)) & 0x3ff;

    dut = new Vwrap_tb;
    for (size_t i = 0; i < rom.size() && i < 8192; i++) dut->TB(rom)[i] = rom[i];

    dut->reset = 1; dut->mcu_start = 0; dut->bus_dir = 0;
    dut->ext_addr = 0; dut->ext_din = 0; dut->ext_we = 0;
    for (int i = 0; i < 400; i++) tick();
    dut->reset = 0;
    for (int i = 0; i < 20000 && dut->CPU(state) != S_TOP; i++) tick();

    // identical stimulus into both
    ora.bus_dir_w(BUSDIR);
    ora.mcu_start_w(START);
    dut->bus_dir = BUSDIR; dut->mcu_start = START;
    for (int i = 0; i < 8; i++) tick();

    {   hmcs40_state cs; ora.mcu().get_state(cs);
        printf("oracle after init: cpu d=$%04X r0=%X r1=%X r2=%X r3=%X | shared[$3FF]=$%02X "
               "cb(rd=%d wr=%d wd=%d)\n",
               cs.d, cs.r[0], cs.r[1], cs.r[2], cs.r[3], ora.ext_ram_r(0x3FF),
               shim_cb<alpha_8201_device>::rd != nullptr,
               shim_cb<alpha_8201_device>::wr != nullptr,
               shim_cb<alpha_8201_device>::wd != nullptr);
        printf("   host calls: rd=%ld wr=%ld wd=%ld\n", ora.n_rd, ora.n_wr, ora.n_wd);
        printf("rtl    after init: shared[$3FF]=$%02X d=$%04X r2=%X r3=%X\n",
               dut->WRP(shared_ram)[0x3FF], dut->CPU(d_lat), dut->CPU(r_lat2), dut->CPU(r_lat3));
    }
    printf("replaying %ld MCU instructions (mcu_start=%d bus_dir=%d)\n\n", N, START, BUSDIR);

    // per-step write log for both sides, so the divergent commit can be named
    static u8 prev_o[1024], prev_r[1024];
    for (int a2 = 0; a2 < 1024; a2++) { prev_o[a2] = ora.ext_ram_r(a2); prev_r[a2] = dut->WRP(shared_ram)[a2]; }
    struct WLog { long n; char side; int addr; u8 from, to; unsigned pc; u8 r2, r3; u16 d; };
    std::vector<WLog> wlog;

    long diffs = 0;
    for (long n = 0; n < N; n++) {
        // Talbot's ISR drives the LS259 every frame: mcu_start=1,bus_dir=0 -> the three
        // ldir block transfers -> bus_dir=1,mcu_start=0 (champbas $00C9 / $00F5).
        // bus_dir edges are a write trigger on BOTH sides, so replay them identically.
        if (TOGGLE) {
            long ph = n % TOGGLE;
            if (ph == 0)          { ora.bus_dir_w(0); ora.mcu_start_w(1);
                                    dut->bus_dir = 0; dut->mcu_start = 1; for (int k=0;k<4;k++) tick(); }
            else if (ph == TOGGLE/2) { ora.bus_dir_w(1); ora.mcu_start_w(0);
                                    dut->bus_dir = 1; dut->mcu_start = 0; for (int k=0;k<4;k++) tick(); }
        }
        // Z80 ext-port writes DURING the MCU instruction window. Talbot's ISR ldirs
        // $8C30-$8C3F -> $63C0 every frame, so Z80 and MCU writes collide constantly.
        // alpha8201.sv resolves a same-clock collision with `else if`, dropping the MCU
        // write; MAME cannot -- ext_ram_w and mcu_writeram() are independent calls.
        if (EXTWR) {
            for (long k = 0; k < EXTWR; k++) {
                unsigned a3 = 0x3C0 + ((n + k) & 0x0F);
                u8       v3 = u8(0x10 + ((n + k) & 0x0F));
                ora.ext_ram_w(a3, v3);
                dut->ext_addr = a3; dut->ext_din = v3; dut->ext_we = 1;
                tick();
                dut->ext_we = 0;
            }
        }
        ora.step();
        if (getenv("PROBE") && n >= atol(getenv("PROBE")) && n <= atol(getenv("PROBE"))+3) {
            // step the RTL clock-by-clock, watching the wrapper's commit terms
            printf("  [instr %ld] stepping RTL, watching commit terms:\n", n);
            int g = 0;
            while (dut->CPU(state) == S_TOP && g++ < 4000) tick();
            while (dut->CPU(state) != S_TOP && g++ < 4000) {
                tick();
                if (dut->WRP(mcu_d_we) || dut->WRP(mcu_r03_we) || dut->WRP(bus_dir_edge))
                    printf("     trig d_we=%d r03_we=%d bd_edge=%d | wr_en=%d bus_dir=%d "
                           "d_lat=$%04X addr=$%03X data=$%02X commit=%d\n",
                           dut->WRP(mcu_d_we), dut->WRP(mcu_r03_we), dut->WRP(bus_dir_edge),
                           dut->WRP(mcu_wr_en), dut->bus_dir, dut->CPU(d_lat),
                           dut->WRP(mcu_ram_addr),
                           (dut->CPU(r_lat0) << 4) | dut->CPU(r_lat1), dut->WRP(mcu_wr_commit));
            }
            continue;
        }
        if (!rtl_step_one()) { printf("RTL timeout at instr %ld\n", n); break; }
        // let any same-machine-cycle writeback settle before sampling: the RTL commits
        // shared_ram one CLK after the instruction's commit edge, which is still inside
        // the same 512-clk machine cycle on hardware.
        { int st = getenv("SETTLE") ? atoi(getenv("SETTLE")) : 0; for (int k = 0; k < st; k++) tick(); }

        // HARNESS GUARD: if the two models are not on the same instruction, any
        // shared-RAM difference is desync, not an RTL fault. (Injecting ext writes with
        // their own tick()s can push the RTL past a machine-cycle boundary.)
        {   hmcs40_state cs; ora.mcu().get_state(cs);
            if (cs.pc != dut->dbg_pc) {
                printf("HARNESS DESYNC at instr %ld: rtl pc=$%03X mame pc=$%03X "
                       "-- not an RTL divergence; reduce --extwr or raise CEN_DIV\n",
                       n, dut->dbg_pc, cs.pc);
                return 2;
            }
        }
        if (getenv("TRACE1")) {
            long lo = atol(getenv("TRACE1"));
            if (n >= lo && n <= lo + 6)
                printf("  n=%ld  mame[$001]=$%02X  rtl[$001]=$%02X   (rtl nextPC=$%03X d=$%04X)\n",
                       n, ora.ext_ram_r(1), dut->WRP(shared_ram)[1], dut->dbg_pc, dut->CPU(d_lat));
        }
        for (int a2 = 0; a2 < 1024; a2++) {
            u8 o = ora.ext_ram_r(a2), r = dut->WRP(shared_ram)[a2];
            if (o != prev_o[a2]) { wlog.push_back({n,'M',a2,prev_o[a2],o,dut->dbg_pc,
                                   (u8)dut->CPU(r_lat2),(u8)dut->CPU(r_lat3),(u16)dut->CPU(d_lat)}); prev_o[a2]=o; }
            if (r != prev_r[a2]) { wlog.push_back({n,'R',a2,prev_r[a2],r,dut->dbg_pc,
                                   (u8)dut->CPU(r_lat2),(u8)dut->CPU(r_lat3),(u16)dut->CPU(d_lat)}); prev_r[a2]=r; }
        }
        if (wlog.size() > 400) wlog.erase(wlog.begin(), wlog.begin()+200);

        // compare the whole shared RAM (the thing that corrupts Talbot)
        for (int a = 0; a < 1024; a++) {
            u8 om = ora.ext_ram_r(a);
            u8 rm = dut->WRP(shared_ram)[a];
            if (om != rm) {
                printf("*** DIVERGENCE at MCU instr %ld: shared_ram[$%03X] rtl=$%02X mame=$%02X\n",
                       n, a, rm, om);
                printf("    rtl mcuPC=$%03X  a=%X b=%X x=%X y=%X d=$%04X r2=%X r3=%X\n",
                       dut->dbg_pc, dut->CPU(a), dut->CPU(b), dut->CPU(x), dut->CPU(y),
                       dut->CPU(d_lat), dut->CPU(r_lat2), dut->CPU(r_lat3));
                hmcs40_state os; ora.mcu().get_state(os);
                printf("    mame  pc=$%03X  a=%X b=%X x=%X y=%X d=$%04X r2=%X r3=%X\n",
                       os.pc, os.a, os.b, os.x, os.y, os.d, os.r[2], os.r[3]);
                if (getenv("TRACE1")) continue;
                if (++diffs >= 1) {
                    printf("\n--- last shared-RAM writes (M=mame R=rtl) ---\n");
                    size_t st = wlog.size() > 24 ? wlog.size()-24 : 0;
                    for (size_t k = st; k < wlog.size(); k++)
                        printf("  %c instr %-6ld $%03X: $%02X -> $%02X   (nextPC=$%03X r2=%X r3=%X d=$%04X)\n",
                               wlog[k].side, wlog[k].n, wlog[k].addr, wlog[k].from, wlog[k].to,
                               wlog[k].pc, wlog[k].r2, wlog[k].r3, wlog[k].d);
                    return 1;
                }
            }
        }
        if ((n % 20000) == 0 && n) printf("  ... %ld instrs, shared RAM still identical\n", n);
    }
    printf("\n%s after %ld instructions\n", diffs ? "DIVERGED" : "shared RAM IDENTICAL", N);
    return diffs ? 1 : 0;
}
