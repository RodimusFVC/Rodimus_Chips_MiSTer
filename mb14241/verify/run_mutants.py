#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/mb14241.sv (asserted to match exactly once), built into its own model
# (one build at a time) and run through: an exhaustive slice (count 3) and 2 M random clocks. CAUGHT = any run exits
# non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "mb14241.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("data_enters_low",       "if (data_wr) win <= {din, win[14:8]};", "if (data_wr) win <= {win[6:0], din};"),
 ("data_keeps_8_bits",     "if (data_wr) win <= {din, win[14:8]};", "if (data_wr) win <= {din, win[13:7]};"),
 ("count_not_inverted",    "if (cnt_wr)  cnt <= ~din[2:0];", "if (cnt_wr)  cnt <= din[2:0];"),
 ("count_from_high_bits",  "if (cnt_wr)  cnt <= ~din[2:0];", "if (cnt_wr)  cnt <= ~din[3:1];"),
 ("count_wr_ignored",      "if (cnt_wr)  cnt <= ~din[2:0];", "if (1'b0)    cnt <= ~din[2:0];"),
 ("data_without_strobe",   "if (data_wr) win <= {din, win[14:8]};", "if (1'b1) win <= {din, win[14:8]};"),
 ("reset_keeps_count",     "cnt <= 3'd0;", "cnt <= cnt;"),
 ("reset_keeps_window",    "win <= 15'd0;", "win <= win;"),
 ("reset_count_7",         "cnt <= 3'd0;", "cnt <= 3'd7;"),
 ("shift3_off_by_one",     "3'd3:    dout = win[10:3];", "3'd3:    dout = win[11:4];"),
 ("shift0_wrong",          "3'd0:    dout = win[7:0];", "3'd0:    dout = win[8:1];"),
 ("shift7_wrong",          "default: dout = win[14:7];", "default: dout = {1'b0, win[14:8]};"),
 ("count_wins_over_data",  "if (data_wr) win <= {din, win[14:8]};", "if (data_wr && !cnt_wr) win <= {din, win[14:8]};"),
]

TESTS = [("exh-c3", ["exh", "3", "4"]), ("rand", ["rand", "2000000", "71"])]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "mb14241.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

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
res = [run_one(it) for it in items]
caught = 0
for name, st, first in res:
    print("%-24s %-16s %s" % (name, st, first))
    if name != "control_unmodified" and st.startswith("CAUGHT"):
        caught += 1
ctrl_ok = res[0][1] == "SURVIVED"
print("mutants caught: %d / %d; control %s" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-24s %-16s %s" % r for r in res) +
    "\nmutants caught: %d / %d; control %s\n" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
