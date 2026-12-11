#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_s1_key.sv (asserted to match exactly once), built into its own
# model and run through: every game config x 20 k accesses. CAUGHT = any run exits non-zero. The unmodified control
# must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_s1_key.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("t1_dz_quotient", "else if (a == 13'd1) dout = t1_dz ? 8'hFF : quo[15:8];", "else if (a == 13'd1) dout = t1_dz ? 8'h00 : quo[15:8];"),
 ("t1_rem_offset", "if      (a == 13'd0) dout = t1_dz ? 8'h00 : rem_q[7:0];", "if      (a == 13'd2) dout = t1_dz ? 8'h00 : rem_q[7:0];"),
 ("t1_id_offset", "else if (a == 13'd3) dout = cfg_id;\n        end\n        2'd2", "else if (a == 13'd4) dout = cfg_id;\n        end\n        2'd2"),
 ("t1_key_mirror", "2'd1: if (a < 13'd4) begin", "2'd1: if (a[1:0] < 2'd4) begin"),
 ("t1_n_from_old_key", "dv_n   <= {16'h0000, (a == 13'd1) ? din : key[1], (a == 13'd2) ? din : key[2]};", "dv_n   <= {16'h0000, key[1], key[2]};"),
 ("t1_n_byte_order", "dv_n   <= {16'h0000, (a == 13'd1) ? din : key[1], (a == 13'd2) ? din : key[2]};", "dv_n   <= {16'h0000, (a == 13'd2) ? din : key[2], (a == 13'd1) ? din : key[1]};"),
 ("t2_rem_hi_lo", "if      (a == 13'd0) dout = rem_q[15:8];", "if      (a == 13'd0) dout = rem_q[7:0];"),
 ("t2_quo_lo", "else if (a == 13'd3) dout = quo[7:0];", "else if (a == 13'd3) dout = quo[15:8];"),
 ("t2_id_offset", "else if (a == 13'd4) dout = cfg_id;", "else if (a == 13'd5) dout = cfg_id;"),
 ("t2_write_range", "2'd2: if (a < 13'd5) begin", "2'd2: if (a < 13'd4) begin"),
 ("t2_no_chain", "dv_n   <= {(rd ? 16'h0000 : high), key[2], din};", "dv_n   <= {16'h0000, key[2], din};"),
 ("t2_high_not_set", "high <= {key[2], din};", "high <= high;"),
 ("t2_read_no_clear", "if (rd && cfg_type == 2'd2) high <= 16'h0000;", ";"),
 ("t2_dz_quotient", "quo    <= 16'hFFFF;", "quo    <= 16'h0000;"),
 ("t2_d_byte_order", "dv_d   <= {key[0], key[1]};", "dv_d   <= {key[1], key[0]};"),
 ("div_quotient_window", "quo    <= {dv_n[13:0], q1, q2};", "quo    <= {dv_n[14:0], q1};"),
 ("div_compare_strict", "if (t >= {2'b00, d}) return", "if (t > {2'b00, d}) return"),
 ("div_short", "dv_cnt <= 5'd16;\n                            dv_run <= 1'b1;", "dv_cnt <= 5'd15;\n                            dv_run <= 1'b1;"),
 ("t3_priority", "else if (hit(cfg_rng, op))     dout = lfsr[7:0];", "else if (hit(cfg_top4, op))    dout = {a[3:0], karg[7:4]};\n            else if (hit(cfg_rng, op))     dout = lfsr[7:0];"),
 ("t3_swap_no_swap", "else if (hit(cfg_swap4, op))   dout = {karg[3:0], karg[7:4]};", "else if (hit(cfg_swap4, op))   dout = karg;"),
 ("t3_bottom_offset_bits", "else if (hit(cfg_bottom4, op)) dout = {a[3:0], karg[3:0]};", "else if (hit(cfg_bottom4, op)) dout = {a[7:4], karg[3:0]};"),
 ("t3_top_nibble", "else if (hit(cfg_top4, op))    dout = {a[3:0], karg[7:4]};", "else if (hit(cfg_top4, op))    dout = {a[3:0], karg[3:0]};"),
 ("t3_none_param_matches", "return p != 4'hF && p[2:0] == o;", "return p[2:0] == o;"),
 ("t3_write_op_bits", "2'd3: key[op] <= din;", "2'd3: key[a[2:0]] <= din;"),
 ("t3_arg_wrong", "wire [7:0] karg = key[cfg_swap4_arg[2:0]];", "wire [7:0] karg = key[op];"),
 ("t0_writes_keys", "                2'd3: key[op] <= din;\n                default: ;", "                2'd3: key[op] <= din;\n                default: key[op] <= din;"),
 ("reset_keeps_keys", "for (int i = 0; i < 8; i++) key[i] <= 8'h00;", ";"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_s1_key.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("all", ["all", "20000", "7"])]

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if exe is None:
        return name, "BUILD-FAILED", log
    for tn, args in TESTS:
        r = subprocess.run(["nice", "-n", "19", exe] + args, capture_output=True, text=True, timeout=900)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:120]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
for name, old, new in M:                       # assert every pattern before building anything
    assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
with cf.ThreadPoolExecutor(4) as ex:
    res = list(ex.map(run_one, items))
caught = 0
for name, st, first in res:
    print("%-28s %-20s %s" % (name, st, first))
    if name != "control_unmodified" and st.startswith("CAUGHT"):
        caught += 1
ctrl_ok = res[0][1] == "SURVIVED"
print("mutants caught: %d / %d; control %s" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-28s %-20s %s" % r for r in res) +
    "\nmutants caught: %d / %d; control %s\n" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
