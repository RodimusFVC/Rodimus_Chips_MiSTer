#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/fd1089.sv (written under OUT, never over the RTL) must all be caught
by the lockstep bench (exit 1 = DIVERGENCE, run with --first).  Each mutant is built and run for every STAGES variant
in which the mutated code is live (cfg).   usage: python3 -B -I run_mutants.py [--check-patterns]
OUT overridable by env FD1089_OUT (default ../build/mutants)."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "fd1089.sv")
OUT = os.environ.get("FD1089_OUT", os.path.join(HERE, "..", "build", "mutants"))

BOTH, S2 = (1, 2), (2,)
# (name, old, new, cfg) — each `old` must occur exactly once
M = [
 ("key_a_op_data_swapped",  "assign key_a = { ~op, a[22:15]", "assign key_a = { op, a[22:15]", BOTH),
 ("key_a_wrong_index_bit",  "a[8], a[4], a[2], a[0] };", "a[8], a[4], a[2], a[1] };", BOTH),
 ("key_a_high_byte_shifted", "{ ~op, a[22:15], a[8],", "{ ~op, a[21:14], a[8],", BOTH),
 ("key_a_bit8_is_bit9",     "{ ~op, a[22:15], a[8],", "{ ~op, a[22:15], a[9],", BOTH),
 ("base_table_entry",       "8'h0f: base = 8'h2f;", "8'h0f: base = 8'h2e;", BOTH),
 ("addr_param_swapped_sel", "8'h74, 3'd5, 3'd3, 3'd7", "8'h74, 3'd3, 3'd5, 3'd7", BOTH),
 ("data_param_xor_entry",   "data_param = { 8'h55,", "data_param = { 8'h54,", BOTH),
 ("addr_param_index_bits",  "addr_param(th[4:1])", "addr_param(th[3:0])", BOTH),
 ("permute_index_slice",    "i0 = s[2:0];", "i0 = s[5:3];", BOTH),
 ("rearrange_op_branch",    "if (!t[3]) t = t ^ 8'h20;", "if (t[3]) t = t ^ 8'h20;", BOTH),
 ("rearrange_data_xor_lost", "                t = t ^ 8'h10;\n                t = t ^ 8'h20;\n", "                t = t ^ 8'h10;\n", BOTH),
 ("opcode_data_swapped",    "rearrange_key(key_d, op);", "rearrange_key(key_d, ~op);", BOTH),
 ("opcode_xor_34",          "if (opcode) v = v ^ 8'h34;", "if (opcode) v = v ^ 8'h35;", BOTH),
 ("key_zero_not_bypassed",  " || (key_d == 8'h00);", " || 1'b0;", BOTH),
 ("chip3_not_bypassed",     " || (chip[1:0] == 2'd3)", " || 1'b0", BOTH),
 ("chip0_not_bypassed",     "(chip[1:0] == 2'd0) ||", "1'b0 ||", BOTH),
 ("a_b_swapped",            "s2_b ? dec_b : dec_a;", "s2_b ? dec_a : dec_b;", BOTH),
 ("merge_bits_swapped",     "dec[1], s2_din[5:4], dec[0], s2_din[2:0] }", "dec[0], s2_din[5:4], dec[1], s2_din[2:0] }", BOTH),
 ("a_family_flip",          "if (!t6 && t2) family[3] = ~family[3];", "if (t6 && t2) family[3] = ~family[3];", BOTH),
 ("a_xor_c0",               "if (v[0]) v = v ^ 8'hc0;", "if (v[0]) v = v ^ 8'h80;", BOTH),
 ("b_xor_flip",             "if (!t6 && t2) x = ~x;", "if (t6 && t2) x = ~x;", BOTH),
 ("b_swap_condition",       "if (t0 ^ t1) v = { v[7], v[6], v[5], v[4], v[0], v[1], v[3], v[2] };",
                            "if (t0 & t1) v = { v[7], v[6], v[5], v[4], v[0], v[1], v[3], v[2] };", BOTH),
 ("wrong_latency_extra_reg", "    always @(posedge clk)\n        dout <= s2_byp ? s2_din : word;",
                            "    reg [15:0] dly;\n    always @(posedge clk) begin\n        dly  <= s2_byp ? s2_din : word;\n        dout <= dly;\n    end", BOTH),
 ("stage2_op_dropped",      "r_op  <= op;", "r_op  <= 1'b0;", S2),
 ("stage2_bypass_dropped",  "r_byp <= byp_c;", "r_byp <= 1'b0;", S2),
 ("stage2_din_stale",       "r_din <= din;", "r_din <= r_din;", S2),
]


def build_run(m):
    name, old, new, cfg = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, False, "BAD-MUTANT (old occurs %d times)" % src.count(old)
    notes = []
    for st in cfg:
        d = os.path.join(OUT, name)
        os.makedirs(d, exist_ok=True)
        f = os.path.join(d, "fd1089.sv")
        open(f, "w").write(src.replace(old, new))
        b = subprocess.run(["make", "-s", "-C", HERE, "build", "OUT=" + d, "RTL=" + f, "STAGES=%d" % st],
                           capture_output=True, text=True)
        if b.returncode:
            return name, False, "BUILD FAIL " + b.stderr[-300:]
        r = subprocess.run([os.path.join(d, "s%d" % st, "obj", "Vtb_top"), "all", "--first"], capture_output=True, text=True)
        if r.returncode != 1:
            return name, False, "SURVIVED at STAGES=%d (rc %d)" % (st, r.returncode)
        first = [l for l in r.stderr.splitlines() if l.startswith("MISMATCH") or l.startswith("DIVERGENCE")]
        notes.append("S%d: %s" % (st, first[0][:60] if first else "?"))
    return name, True, "caught  " + " | ".join(notes)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--check-patterns":
        src = open(RTL).read()
        bad = [n for n, o, _, _ in M if src.count(o) != 1]
        print("%d mutants, %d patterns not found exactly once%s" % (len(M), len(bad), (": " + ", ".join(bad)) if bad else ""))
        sys.exit(1 if bad else 0)
    with ThreadPoolExecutor(4) as ex:
        res = list(ex.map(build_run, M))
    surv = 0
    for name, ok, msg in res:
        print("%-26s %s" % (name, msg))
        surv += not ok
    print("%d mutants, %d caught, %d not caught" % (len(M), len(M) - surv, surv))
    sys.exit(1 if surv else 0)
