#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/rp5h01.sv (asserted to match exactly once), built into its own model
# (one build at a time) and run through: the exhaustive sweep and 2 M random clocks. CAUGHT = any run exits non-zero.
# The unmodified control must pass the same runs.
import os, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "rp5h01.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("clock_counts_rising",   "if (old_clock && !clock) nxt = cnt + 7'd1;", "if (!old_clock && clock) nxt = cnt + 7'd1;"),
 ("counter_wraps_6_bits",  "nxt = cnt + 7'd1;", "nxt = {1'b0, cnt[5:0] + 6'd1};"),
 ("reset_falling_edge",    "if (!old_reset && reset) nxt = 7'd0;", "if (old_reset && !reset) nxt = 7'd0;"),
 ("reset_is_level",        "if (!old_reset && reset) nxt = 7'd0;", "if (reset) nxt = 7'd0;"),
 ("clock_beats_reset",     "if (!old_reset && reset) nxt = 7'd0;", "if (!old_reset && reset && !(old_clock && !clock)) nxt = 7'd0;"),
 ("cs_ignored",            "if (cs)                  nxt = 7'd0;", "if (1'b0)                nxt = 7'd0;"),
 ("test_ignored",          "mode7     <= test;", "mode7     <= 1'b0;"),
 ("pins_seen_disabled",    "end else if (en) begin", "end else if (1'b1) begin"),
 ("data_bit_order",        "byt[3'd7 - cnt[2:0]]", "byt[cnt[2:0]]"),
 ("byte_ignores_mode",     "{cnt[6] & mode7, cnt[5:3]}", "{cnt[6], cnt[5:3]}"),
 ("counter_out_bit_6",     "assign counter = en ? cnt[5] : 1'b1;", "assign counter = en ? cnt[6] : 1'b1;"),
 ("disabled_data_low",     "assign data    = en ? byt[3'd7 - cnt[2:0]] : 1'b1;", "assign data    = en ? byt[3'd7 - cnt[2:0]] : 1'b0;"),
 ("por_keeps_mode",        "cnt <= 7'd0; mode7 <= 1'b0;", "cnt <= 7'd0; mode7 <= mode7;"),
 ("por_keeps_old_clock",   "old_reset <= 1'b0; old_clock <= 1'b0;", "old_reset <= 1'b0; old_clock <= old_clock;"),
 ("rom_write_ignored",     "if (rom_we) rom[rom_a] <= rom_d;", "if (1'b0) rom[rom_a] <= rom_d;"),
]

TESTS = [("exh", ["exh"]), ("rand", ["rand", "2000000", "71"])]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "rp5h01.sv")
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
            first = next((l for l in ls if "MISMATCH" in l or "failed" in l), ls[0])[:120]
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
