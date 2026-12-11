#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/fd1094.sv / rtl/fd1094_mask.sv (written under OUT, never in the repo)
must all be caught by the lockstep bench (a "DIVERGENCE" line on stderr, exit 1).
usage: python3 -B -I run_mutants.py [--check-patterns] [--x1]   (OUT overridable by env FD_OUT)
--x1: run the EXTRA_STAGE = 1 build (LAT 3) as the base instead."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTLD = os.path.join(HERE, "..", "rtl")
OUT = os.environ.get("FD_OUT", "/Work/Projects/verilator_local_files/fd1094") + "/mutants"
X = "1" if "--x1" in sys.argv else "0"

# (name, file, old, new) -- each `old` must occur exactly once in its file
M = [
 # decode bits / constants
 ("blk2_xor_const",        "fd1094.sv", "t = t ^ 16'h3523;", "t = t ^ 16'h3522;"),
 ("blk4_xor_const",        "fd1094.sv", "t = t ^ 16'h17ff;", "t = t ^ 16'h17fe;"),
 ("blk1_bitswap_pair",     "fd1094.sv", "t = {t[15], t[9], t[10], t[13], t[3], t[12], t[0], t[14], t[6], t[5], t[2], t[11], t[8], t[1], t[4], t[7]};",
                                        "t = {t[15], t[9], t[10], t[13], t[3], t[12], t[0], t[14], t[6], t[5], t[11], t[2], t[8], t[1], t[4], t[7]};"),
 ("blk3_cond_polarity",    "fd1094.sv", "if (!key_1a)       if (t[7])    t = t ^ 16'h1000;", "if (key_1a)        if (t[7])    t = t ^ 16'h1000;"),
 ("blk4_gate_bit",         "fd1094.sv", "if (|t[15:13]) begin", "if (|t[15:14]) begin"),
 ("gkey_state_bit",        "fd1094.sv", "if (s1_st[3]) begin g1 = g1 ^ 8'h20;", "if (s1_st[3]) begin g1 = g1 ^ 8'h40;"),
 ("key_bit_pick",          "fd1094.sv", "key_5b = mk[5] ^ g1[6];", "key_5b = mk[5] ^ g1[5];"),
 ("fixup2_const",          "fd1094.sv", "if (fin[15:12] == 4'hc) fin = fin ^ 16'h0080;", "if (fin[15:12] == 4'hc) fin = fin ^ 16'h0040;"),
 ("mask_value_not_ffff",   "fd1094.sv", "else if (hit)  dout <= 16'hffff;", "else if (hit)  dout <= 16'hfffe;"),
 ("key_f_bit_swapped",     "fd1094.sv", "key_f = s1_a12 ? mk[7] : mk[6];", "key_f = s1_a12 ? mk[6] : mk[7];"),
 ("mask_table_key_f_swap", "fd1094_mask.sv", "key_f ? id1 : id0;", "key_f ? id0 : id1;"),
 # key address
 ("key_alt_bit12",         "fd1094.sv", "{1'b1, addr[11:0]} : addr[12:0]", "{1'b0, addr[11:0]} : addr[12:0]"),
 ("key_alt_cond_bit11",    "fd1094.sv", "(addr[11:2] == 10'd0) && (|addr[22:12])", "(addr[10:2] == 9'd0) && (|addr[22:12])"),
 ("key_addr_ignores_ready", "fd1094.sv", "assign key_addr = ready ? acc_key_addr : {10'd0, ld};", "assign key_addr = acc_key_addr;"),
 # vector flag
 ("vector_flag_ignored",   "fd1094.sv", "if (s1_vec && s1_lo4) begin", "if (s1_lo4) begin"),
 ("vector_le2",            "fd1094.sv", "if (s1_a10 != 2'd3) g2 = 8'h00;", "if (s1_a10 == 2'd0) g2 = 8'h00;"),
 ("vector_keyf_kept",      "fd1094.sv", "begin g1 = 8'h00; key_f = 1'b0; end", "begin g1 = 8'h00; end"),
 ("vector_range_lt8",      "fd1094.sv", "s1_lo4  <= (addr[22:2] == 21'd0);", "s1_lo4  <= (addr[22:3] == 20'd0);"),
 # state machine
 ("cmp_01xx_keeps_irq",    "fd1094.sv", "2'd1: begin state_r <= cmp_imm[23:16]; irq_r <= 1'b0; end", "2'd1: begin state_r <= cmp_imm[23:16]; end"),
 ("cmp_03xx_no_leave",     "fd1094.sv", "2'd3: irq_r <= 1'b0;", "2'd3: ;"),
 ("cmp_state_bit7_lost",   "fd1094.sv", "2'd0: state_r <= cmp_imm[23:16];", "2'd0: state_r <= {1'b0, cmp_imm[22:16]};"),
 ("cmp_reg_any_low2",      "fd1094.sv", "(cmp_reg == 3'd0)", "(cmp_reg[1:0] == 2'd0)"),
 ("cmp_low_word_15bit",    "fd1094.sv", "(cmp_imm[15:0] == 16'hffff)", "(cmp_imm[14:0] == 15'h7fff)"),
 ("iack_leaves_irq",       "fd1094.sv", "irq_r <= 1'b1;                // irq_callback", "irq_r <= 1'b0;                // irq_callback"),
 ("rte_no_leave",          "fd1094.sv", "irq_r <= 1'b0;                // rte_callback", "irq_r <= irq_r;                // rte_callback"),
 ("irq_state_is_key1",     "fd1094.sv", "assign state_o = irq_r ? k0r : state_r;", "assign state_o = irq_r ? k1r : state_r;"),
 ("reset_keeps_irq",       "fd1094.sv", "state_r <= 8'h00;\n            irq_r   <= 1'b0;", "state_r <= 8'h00;"),
 ("reset_keeps_state",     "fd1094.sv", "state_r <= 8'h00;\n            irq_r   <= 1'b0;", "irq_r   <= 1'b0;"),
 ("iack_beats_cmp",        "fd1094.sv", "if (cmp_hit) begin                // change_state", "if (cmp_hit && !ev_iack) begin                // change_state"),
 ("rte_beats_iack",        "fd1094.sv", "end else if (ev_iack) begin", "end else if (ev_iack && !ev_rte) begin"),
 # key load / ready
 ("load_k3_masked",        "fd1094.sv", "if (ld == 3'd4) k3r <= key_data;", "if (ld == 3'd4) k3r <= key_data & 8'h7f;"),
 ("load_k1_wrong_step",    "fd1094.sv", "if (ld == 3'd2) k1r <= key_data;", "if (ld == 3'd3) k1r <= key_data;"),
 ("ready_one_early",       "fd1094.sv", "assign ready   = (ld == 3'd5);", "assign ready   = (ld >= 3'd4);"),
 # pass-through, latency
 ("pass_ignores_opcode",   "fd1094.sv", "s1_pass <= ~(enable & opcode);", "s1_pass <= ~enable;"),
 ("pass_ignores_enable",   "fd1094.sv", "s1_pass <= ~(enable & opcode);", "s1_pass <= ~opcode;"),
 ("latency_stage_inverted", "fd1094.sv", "if (EXTRA_STAGE != 0) begin : g_x", "if (EXTRA_STAGE == 0) begin : g_x"),
 ("state_sampled_late",    "fd1094.sv", "s1_st   <= state_o;", "s1_st   <= s1_st;"),
]
def apply(m):
    name, fn, old, new = m
    src = open(os.path.join(RTLD, fn)).read()
    return src, src.count(old)

def build_run(m):
    name, fn, old, new = m
    src, n = apply(m)
    if n != 1:
        return name, "BAD-MUTANT (old occurs %d times)" % n
    d = os.path.join(OUT + X, name); os.makedirs(d, exist_ok=True)
    files = {}
    for f in ("fd1094.sv", "fd1094_mask.sv"):
        files[f] = os.path.join(d, f)
        open(files[f], "w").write(src.replace(old, new) if f == fn else open(os.path.join(RTLD, f)).read())
    b = subprocess.run(["make", "-s", "-C", HERE, "build", "X=" + X, "OUT=" + d, "RTL=" + files["fd1094.sv"] + " " + files["fd1094_mask.sv"]],
                       capture_output=True, text=True)
    if b.returncode:
        return name, "BUILD FAIL " + b.stderr[-300:]
    r = subprocess.run([os.path.join(d, "obj" + X, "Vfd1094"), "all", "--seeds", "2", "--cycles", "300000", "--cfgs", "12",
                        "--stride", "997", "--jobs", "4", "--mut"], capture_output=True, text=True)
    if r.returncode == 1:
        first = [l for l in r.stderr.splitlines() if l.startswith("DIVERGENCE [")]
        return name, "caught: " + (first[0][:110] if first else "?")
    return name, "SURVIVED (rc %d)" % r.returncode

if __name__ == "__main__":
    if "--check-patterns" in sys.argv:
        bad = [m[0] for m in M if apply(m)[1] != 1]
        print("%d mutants, %d patterns not found exactly once%s" % (len(M), len(bad), (": " + ", ".join(bad)) if bad else ""))
        sys.exit(1 if bad else 0)
    with ThreadPoolExecutor(6) as ex:
        res = list(ex.map(build_run, M))
    surv = 0
    for name, r in res:
        print("%-24s %s" % (name, r))
        surv += not r.startswith("caught")
    print("%d mutants, %d caught, %d not caught" % (len(M), len(M) - surv, surv))
    sys.exit(1 if surv else 0)
