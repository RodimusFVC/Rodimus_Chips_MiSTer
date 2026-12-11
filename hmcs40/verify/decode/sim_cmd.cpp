//============================================================================
//  sim_cmd.cpp — ALPHA-8201/8302 COMMAND-PATH test.
//
//  Replays the Z80 side of exctsccr's "TESTING 6" self-test loop
//  (exctsccr_maincpu.dasm $0E57 / $0E7E / $0E9C) against alpha8201.sv:
//
//     $6005 = 3                      ; command
//     $6300-$637F = 128 checksum bytes of ROM $0000-$07FF   (round 1)
//     loop: mcu_start 0 -> long delay -> 1 -> short delay
//           read $6005 ; < 8  => loop forever      <-- the observed hang
//
//  Reports raw observations only: what the MCU wrote, where, and what
//  $6005 reads back as after each GO strobe. No pass/fail verdict.
//
//  Run:  ./obj_dir_cmd/Vtb_top +mcurom=rom/alpha8302_mcu.hex
//============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
#include <algorithm>
#include "Vtb_top.h"
#include "verilated.h"

static Vtb_top* dut;
static vluint64_t main_time = 0;
double sc_time_stamp() { return main_time; }

// clk = 49.152 MHz.  Z80 = 3.072 MHz -> 16 clk per Z80 cycle.
// $0E9C holds mcu_start low for c=$20 * (djnz b=256) ~= 107k Z80 cycles,
// then raises it and waits only b=$08 djnz ~= 104 Z80 cycles before the read.
static const vluint64_t CLK_PER_Z80 = 16;
static const vluint64_t LOW_CLKS    = 107000 * CLK_PER_Z80;
static const vluint64_t HIGH_CLKS   =    104 * CLK_PER_Z80;

// observations
static std::map<int,int> mcu_writes;      // shared-RAM addr -> write count
static std::map<int,int> mcu_reads;       // shared-RAM addr -> read count
static std::map<int,int> pc_hist;         // dbg_pc -> visit count
static int wr_q = 0, rd_q = 0, pc_q = -1;
static FILE* pctrace = nullptr;
static vluint64_t        n_wr = 0, n_rd = 0;
static vluint64_t        n_illegal = 0;
static int               first_illegal_pc = -1;

static void tick(int n = 1)
{
    for (int i = 0; i < n; i++) {
        dut->clk = 0; dut->eval();
        dut->clk = 1; dut->eval();
        main_time++;

        // count RISING EDGES, not held levels — rd_en/wr_en are level signals
        // and stay high for many clks at CEN_DIV=511.
        if (dut->dbg_mcu_wr_en && !wr_q) { mcu_writes[dut->dbg_mcu_ram_addr]++; n_wr++; }
        if (dut->dbg_mcu_rd_en && !rd_q) { mcu_reads[dut->dbg_mcu_ram_addr]++;  n_rd++; }
        wr_q = dut->dbg_mcu_wr_en;
        rd_q = dut->dbg_mcu_rd_en;
        if (dut->dbg_pc != pc_q) {
            pc_hist[dut->dbg_pc]++; pc_q = dut->dbg_pc;
            if (pctrace) fprintf(pctrace, "0:%02X:%02X:\n", (dut->dbg_pc >> 6) & 0x1f, dut->dbg_pc & 0x3f);
        }
        if (dut->dbg_illegal) {
            if (first_illegal_pc < 0) first_illegal_pc = dut->dbg_pc;
            n_illegal++;
        }
    }
}

static void z80_write(int addr, int data)
{
    dut->ext_addr = addr & 0x3ff;
    dut->ext_din  = data & 0xff;
    dut->ext_we   = 1;  tick();
    dut->ext_we   = 0;  tick();
}

static int z80_read(int addr)
{
    dut->ext_addr = addr & 0x3ff;
    tick(4);
    return dut->ext_dout & 0xff;
}

static int load_hex(const char* path, unsigned char* dst, int max)
{
    FILE* f = fopen(path, "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
    int n = 0; unsigned v;
    while (n < max && fscanf(f, "%x", &v) == 1) dst[n++] = (unsigned char)v;
    fclose(f);
    return n;
}

int main(int argc, char** argv)
{
    Verilated::commandArgs(argc, argv);
    dut = new Vtb_top;
    pctrace = fopen("rtl_pc.trace", "w");

    unsigned char csum[128];
    int ncs = load_hex("rom/round1_checksums.hex", csum, 128);
    printf("round-1 checksum block: %d bytes, first = %02x %02x %02x %02x\n",
           ncs, csum[0], csum[1], csum[2], csum[3]);

    // ---- reset ------------------------------------------------------------
    // Z80 $0000 is 'ld a,$01 / ld ($A006),a' — INT0 is ASSERTED from the very
    // first instruction the game executes. The MCU's TI0/BR wait loop spins
    // while INT0 is HIGH (op_ti0: m_s = m_int[0]; op_br: branch iff ST) and is
    // released when it goes LOW. Starting this at 0 pops the MCU out of its
    // wait loop before any command exists.
    dut->reset = 1; dut->mcu_start = 1; dut->bus_dir = 0;
    dut->ext_addr = 0; dut->ext_din = 0; dut->ext_we = 0;
    tick(64);
    dut->reset = 0;
    tick(4096);

    // Boot ($01B7) sets mainlatch Q7 -> bus_dir = 1 and leaves it there;
    // $0E57 never touches $A007, so bus_dir is high for the whole self-test.
    dut->bus_dir = 1;
    tick(1024);

    // ---- round 1 setup ($0E5D / $0E7E) -----------------------------------
    z80_write(0x005, 0x03);                       // $6005 = command 3
    for (int i = 0; i < 128; i++)
        z80_write(0x300 + i, csum[i]);            // $6300-$637F

    printf("after setup: $6005 = %02x\n", z80_read(0x005));
    printf("--- GO strobes ($0E9C), watching $6005 for >= 0x08 ---\n");

    // ---- retry loop ($0E65 - $0E6D) --------------------------------------
    for (int iter = 1; iter <= 8; iter++) {
        vluint64_t wr0 = n_wr, rd0 = n_rd;

        dut->mcu_start = 0; tick(LOW_CLKS);       // MCU runs during this window
        dut->mcu_start = 1; tick(HIGH_CLKS);      // GO edge, then Z80 reads

        int v = z80_read(0x005);
        printf("  iter %d: $6005 = %02x  %-14s  mcu_wr=%llu mcu_rd=%llu  pc=%03x\n",
               iter, v, (v >= 0x08 ? "-> WOULD EXIT" : "-> loops again"),
               (unsigned long long)(n_wr - wr0),
               (unsigned long long)(n_rd - rd0),
               dut->dbg_pc);
        if (v >= 0x08) break;
    }

    // ---- what did the MCU actually touch? --------------------------------
    printf("--- shared RAM $6000-$600F as the Z80 would read it ---\n  ");
    for (int i = 0; i < 16; i++) printf("%02x ", z80_read(i));
    printf("\n--- $6380/$6381 (continuation address, $0E74) ---\n  %02x %02x\n",
           z80_read(0x380), z80_read(0x381));

    printf("--- MCU shared-RAM write activity ---\n");
    printf("  total writes: %llu   total reads: %llu   distinct addrs: %zu\n",
           (unsigned long long)n_wr, (unsigned long long)n_rd, mcu_writes.size());
    int shown = 0;
    for (auto& kv : mcu_writes) {
        printf("    addr %03x : %d writes\n", kv.first, kv.second);
        if (++shown >= 24) { printf("    ...\n"); break; }
    }
    auto top = [](const char* label, std::map<int,int>& m, int n) {
        std::vector<std::pair<int,int>> v(m.begin(), m.end());
        std::sort(v.begin(), v.end(),
                  [](const std::pair<int,int>& a, const std::pair<int,int>& b){ return a.second > b.second; });
        printf("--- %s (top %d of %zu) ---\n", label, n, m.size());
        for (int i = 0; i < n && i < (int)v.size(); i++)
            printf("    %03x : %d\n", v[i].first, v[i].second);
    };
    printf("--- did the MCU look at the handshake bytes? ---\n");
    for (int a : {0x000,0x001,0x002,0x003,0x004,0x005,0x006,0x007})
        printf("    $6%03x reads=%-4d writes=%d\n", 0x000+a,
               mcu_reads.count(a)?mcu_reads[a]:0, mcu_writes.count(a)?mcu_writes[a]:0);
    int csr=0; for (int a=0x300;a<0x380;a++) if (mcu_reads.count(a)) csr+=mcu_reads[a];
    printf("    checksum block $6300-$637F: %d reads\n", csr);
    printf("--- read coverage by 0x40 bucket ---\n");
    for (int b=0;b<16;b++) { int t=0; for(int a=b*0x40;a<(b+1)*0x40;a++) if(mcu_reads.count(a)) t+=mcu_reads[a];
        if(t) printf("    $6%03x-$6%03x : %d\n", b*0x40, b*0x40+0x3f, t); }
    top("MCU shared-RAM READ addrs", mcu_reads, 12);
    printf("--- FULL pc histogram (sorted by pc, %zu distinct, max pc=%03x) ---\n",
           pc_hist.size(), pc_hist.empty()?0:pc_hist.rbegin()->first);
    for (auto& kv : pc_hist) printf("    pc %03x : %d\n", kv.first, kv.second);
    printf("--- illegal opcodes: %llu", (unsigned long long)n_illegal);
    if (first_illegal_pc >= 0) printf("  (first at pc=%03x)", first_illegal_pc);
    printf("\n");

    if (pctrace) fclose(pctrace);
    delete dut;
    return 0;
}
