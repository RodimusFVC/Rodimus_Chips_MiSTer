#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/sega_315_5248.sv (asserted to match exactly once), built into its own
# model and run through: directed, a partial exhaustive sweep (X = 7FF0-800F, 0000-000F, FFF0-FFFF, every Y) and 2 M random
# clocks. CAUGHT = any run exits non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "sega_315_5248.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("unsigned_multiply", "assign prod = $signed(op_x) * $signed(op_y);", "assign prod = op_x * op_y;"),
 ("x_zero_extended", "assign prod = $signed(op_x) * $signed(op_y);", "assign prod = $signed({1'b0, op_x}) * $signed(op_y);"),
 ("high_word_shift_15", "2'd2:    dout = prod[31:16];", "2'd2:    dout = prod[30:15];"),
 ("low_word_shift_1", "default: dout = prod[15:0];", "default: dout = prod[16:1];"),
 ("read2_returns_low", "2'd2:    dout = prod[31:16];", "2'd2:    dout = prod[15:0];"),
 ("read1_returns_x", "2'd1:    dout = op_y;", "2'd1:    dout = op_x;"),
 ("offset2_writes_y", "if (!a[0]) begin", "if (a == 2'd0) begin"),
 ("x_upper_lane_uses_lds", "if (be[1]) op_x[15:8] <= din[15:8];", "if (be[0]) op_x[15:8] <= din[15:8];"),
 ("y_upper_lane_ignores_be", "if (be[1]) op_y[15:8] <= din[15:8];", "if (1'b1) op_y[15:8] <= din[15:8];"),
 ("x_lower_from_upper_byte", "if (be[0]) op_x[7:0]  <= din[7:0];", "if (be[0]) op_x[7:0]  <= din[15:8];"),
 ("reset_keeps_y", "op_y <= 16'h0000;", "op_y <= op_y;"),
 ("reset_ignored", "if (rst) begin", "if (1'b0) begin"),
 ("write_without_strobe", "end else if (wr) begin", "end else if (1'b1) begin"),
 ("high_word_rounds_negative", "2'd2:    dout = prod[31:16];", "2'd2:    dout = prod[31:16] + {15'd0, prod[31]};"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "sega_315_5248.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("exh-mid", ["exh", "0x7ff0", "0x8010"]),
         ("exh-low", ["exh", "0x0000", "0x0010"]),
         ("exh-high", ["exh", "0xfff0", "0x10000"]),
         ("rand", ["rand", "2000000", "71"])]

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
        r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=900)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:120]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
with cf.ThreadPoolExecutor(8) as ex:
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
