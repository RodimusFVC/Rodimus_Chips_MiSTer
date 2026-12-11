//============================================================================
//  sim_cpu.cpp — boot smoke test for the HMCS40 core + ALPHA-8201 wrapper.
//
//  Loads the real alpha-8201_44801a75_2f25.bin (via tb_top.sv's
//  $readmemh) and runs it for a fixed number of clk cycles, logging:
//    - does it come out of reset and start fetching from the LFSR-reset
//      PC (0x7FF) sanely?
//    - does the PC sequence follow the documented 6-bit LFSR (matches
//      hmcs40d.cpp's own m_l2r table, independently regenerated here)?
//    - does execution ever touch the shared-RAM address/data bus
//      (dbg_mcu_rd_en / dbg_mcu_wr_en / dbg_mcu_ram_addr)?
//    - does it ever hit an illegal opcode, and at what PC?
//
//  This is a functional/behavioural smoke test, NOT a cycle-exact trace
//  comparison (no MAME trace was available to compare against — see
//  README.md "believed vs verified").
//============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <set>
#include "Vtb_top.h"
#include "verilated.h"

static Vtb_top* dut;
static vluint64_t main_time = 0;
double sc_time_stamp() { return main_time; }

static void tick()
{
    dut->clk = 0; dut->eval();
    dut->clk = 1; dut->eval();
    main_time++;
}

// Independently regenerate the HMCS40 6-bit LFSR sequence (hmcs40.cpp:632-645
// / hmcs40d.cpp:17-37) so the testbench can check the RTL's dbg_pc[5:0]
// walk against a from-scratch model, not just "did it look plausible".
static std::vector<int> build_lfsr_sequence()
{
    std::vector<int> seq;
    unsigned pc = 0x3f;
    for (int i = 0; i < 64; i++) {
        seq.push_back(pc);
        unsigned mask = 0x3f;
        unsigned low = pc & mask;
        unsigned fb = ((low << 1) & 0x20) == (low & 0x20);
        if (low == (mask >> 1)) fb = 1;
        else if (low == mask) fb = 0;
        pc = (pc & ~mask) | ((pc << 1 | fb) & mask);
    }
    return seq;
}

// Same-page instructions that do NOT do a plain LFSR step even when they
// don't cross a page: BR/CAL (arbitrary same-page-or-page-0 jump when
// taken), TBR (computed jump), RTN/RTNI (pop from stack). Bit patterns
// transcribed from hmcs40_decoder.sv / hmcs40.cpp:686-793, same as the
// RTL decoder itself uses, so this checker doesn't flag their legitimate
// non-sequential same-page jumps as "LFSR breaks".
static bool is_jump_class_opcode(int op)
{
    int top4 = op & 0x3f0;
    int top8 = op & 0x3fc;
    if (top4 == 0x1c0 || top4 == 0x1d0 || top4 == 0x1e0 || top4 == 0x1f0) return true; // BR
    if (top4 == 0x3c0 || top4 == 0x3d0 || top4 == 0x3e0 || top4 == 0x3f0) return true; // CAL
    if (top8 == 0x360 || top8 == 0x364) return true; // TBR
    if (op == 0x3a7) return true; // RTN
    if (op == 0x3a4) return true; // RTNI
    return false;
}

int main(int argc, char** argv)
{
    Verilated::commandArgs(argc, argv);
    dut = new Vtb_top;

    long run_cycles = 2000000; // ~4000 machine cycles at CEN_DIV=511 (default)
    if (argc > 1) run_cycles = atol(argv[1]);
    long trace_n = 0; // if >0, print this many (pc,op,classification) transitions to stderr
    if (argc > 2) trace_n = atol(argv[2]);
    long traced = 0;
    // argv[3]: 1 = hold bus_dir=1 (MCU owns the shared-RAM bus) for the
    // whole run. Real hardware toggles this from the Z80's mainlatch Q7
    // as part of a handshake this testbench does not otherwise model
    // (no Z80 side is instantiated here) — this is an explicit, labelled
    // experiment to see whether the MCU ever touches R0-R3/D at all when
    // it's actually allowed to, not a claim about the real protocol
    // timing.
    bool hold_bus_dir = (argc > 3) && atoi(argv[3]) != 0;

    dut->reset = 1;
    dut->mcu_start = 0;
    dut->bus_dir = hold_bus_dir ? 1 : 0;
    dut->ext_addr = 0; dut->ext_din = 0; dut->ext_we = 0;
    for (int i = 0; i < 10; i++) tick();
    dut->reset = 0;

    std::vector<int> lfsr_seq = build_lfsr_sequence();
    // map pc-low-6-bits -> index in the canonical 64-entry cycle, so we
    // can check "does successive dbg_pc[5:0] always advance to the NEXT
    // entry in the cycle" without caring which page we're on.
    int lfsr_index[64];
    for (int i = 0; i < 64; i++) lfsr_index[lfsr_seq[i]] = i;

    int last_pc = -1;
    long illegal_hits = 0;
    long ram_rd_hits = 0, ram_wr_hits = 0;
    std::set<int> illegal_pcs_seen;
    std::set<int> ram_addrs_seen;
    int lfsr_breaks = 0;
    long lfsr_checked = 0;
    long pc_changes = 0;
    long jump_class_same_page = 0;

    // fire mcu_start (INT0 rising edge) partway through the run, like the
    // Z80's mainlatch Q6 would after the MCU has had time to boot.
    long mcu_start_at = run_cycles / 4;

    printf("=== hmcs40/alpha8201 boot smoke test ===\n");
    printf("run_cycles=%ld, mcu_start asserted at cycle %ld\n", run_cycles, mcu_start_at);
    printf("initial: dbg_pc after reset release = 0x%03X (expect 0x7FF = PC_MASK, hmcs40.cpp:275)\n",
           dut->dbg_pc);

    for (long t = 0; t < run_cycles; t++) {
        if (t == mcu_start_at) dut->mcu_start = 1;

        tick();

        int pc = dut->dbg_pc;
        // dbg_op (op_cur) is committed on the SAME clk edge as dbg_pc's
        // new value, and it holds the opcode that was fetched FROM the
        // OLD pc (i.e. the instruction whose execution just produced
        // this transition) — so read it now, fresh, not a value cached
        // from the previous transition (that was an earlier bug in this
        // checker: it used last_op_cur, which is one instruction stale,
        // and produced a wall of false-positive "LFSR breaks" that were
        // actually a bug in the test harness, not the RTL).
        int cur_op_cur = dut->dbg_op;
        if (pc != last_pc) {
            pc_changes++;
            if (last_pc >= 0) {
                int last_low = last_pc & 0x3f, cur_low = pc & 0x3f;
                int last_page = last_pc >> 6, cur_page = pc >> 6;
                bool jump_class = is_jump_class_opcode(cur_op_cur);
                bool broke = false;
                if (last_page == cur_page && !jump_class) {
                    lfsr_checked++;
                    int expect_idx = (lfsr_index[last_low] + 1) % 64;
                    int expect_low = lfsr_seq[expect_idx];
                    if (expect_low != cur_low) {
                        lfsr_breaks++; broke = true;
                        if (traced < trace_n)
                            fprintf(stderr, "    DEBUG: last_low=%02X idx=%d expect_idx=%d expect_low=%02X cur_low=%02X\n",
                                    last_low, lfsr_index[last_low], expect_idx, expect_low, cur_low);
                    }
                } else if (last_page == cur_page && jump_class) {
                    jump_class_same_page++;
                }
                if (traced < trace_n) {
                    fprintf(stderr, "t=%-9ld pc %03X -> %03X  op(at old pc)=%03X  %s%s%s\n",
                            t, last_pc, pc, cur_op_cur,
                            (last_page != cur_page) ? "[page-change]" : "",
                            jump_class ? "[jump-class]" : "",
                            broke ? "[**BREAK**]" : "");
                    traced++;
                }
                // page changes are legal (BR/CAL/LPU/TBR/RTN/interrupt) and
                // not checked against the LFSR here; same-page jump-class
                // opcodes (BR/CAL/TBR/RTN/RTNI) are also excluded — they
                // legitimately don't do a plain LFSR step even without
                // changing page.
            }
            last_pc = pc;
        }

        if (dut->dbg_illegal) {
            illegal_hits++;
            illegal_pcs_seen.insert(pc);
        }
        if (dut->dbg_mcu_rd_en) { ram_rd_hits++; ram_addrs_seen.insert(dut->dbg_mcu_ram_addr); }
        if (dut->dbg_mcu_wr_en) { ram_wr_hits++; ram_addrs_seen.insert(dut->dbg_mcu_ram_addr); }
    }

    printf("\n--- results (VERIFIED: observed directly from RTL signals) ---\n");
    printf("total clk cycles run       : %ld\n", run_cycles);
    printf("pc changed %ld times\n", pc_changes);
    printf("final dbg_pc                : 0x%03X\n", dut->dbg_pc);
    printf("final dbg_op (last fetched) : 0x%03X\n", dut->dbg_op);
    printf("same-page transitions excluded as jump-class opcodes (BR/CAL/TBR/RTN/RTNI): %ld\n",
           jump_class_same_page);
    printf("same-page transitions actually checked against the LFSR cycle: %ld\n", lfsr_checked);
    printf("same-page LFSR sequence breaks (RTL pc[5:0] step didn't match the\n");
    printf("  independently-rebuilt 64-entry LFSR cycle, jump-class opcodes excluded): %d\n", lfsr_breaks);
    printf("illegal-opcode dispatches   : %ld, at %zu distinct PCs\n", illegal_hits, illegal_pcs_seen.size());
    if (!illegal_pcs_seen.empty()) {
        printf("  first few illegal PCs: ");
        int n = 0;
        for (int p : illegal_pcs_seen) { printf("0x%03X ", p); if (++n >= 10) break; }
        printf("\n");
    }
    printf("shared-RAM MCU-side reads   : %ld\n", ram_rd_hits);
    printf("shared-RAM MCU-side writes  : %ld\n", ram_wr_hits);
    printf("distinct shared-RAM addrs touched by MCU: %zu\n", ram_addrs_seen.size());
    if (!ram_addrs_seen.empty()) {
        printf("  first few addrs: ");
        int n = 0;
        for (int a : ram_addrs_seen) { printf("0x%03X ", a); if (++n >= 10) break; }
        printf("\n");
    }

    printf("\n--- verdict ---\n");
    if (dut->dbg_pc == 0 && pc_changes < 2) {
        printf("SUSPICIOUS: PC barely moved (%ld distinct transitions) — core may be stuck.\n", pc_changes);
    } else {
        printf("PC advanced %ld times over %ld cycles — core is executing instructions, not stalled.\n",
               pc_changes, run_cycles);
    }
    if (lfsr_breaks == 0) {
        printf("LFSR sequence: every observed same-page PC step matched the independently\n");
        printf("  rebuilt 64-entry LFSR cycle. Consistent with a bit-exact PC generator.\n");
    } else {
        printf("LFSR sequence: %d same-page step(s) did NOT match the expected LFSR cycle —\n", lfsr_breaks);
        printf("  needs investigation (could be a genuine bug, OR a same-cycle branch/interrupt\n");
        printf("  this checker doesn't yet account for).\n");
    }

    delete dut;
    return 0;
}
