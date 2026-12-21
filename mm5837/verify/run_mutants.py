#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/mm5837.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench. usage: python3 -B -I run_mutants.py   (OUT overridable by env MM5837_OUT). One build / sim at a time."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "mm5837.sv")
TB = os.path.join(HERE, "tb_mm5837.cpp")
OUT = os.environ.get("MM5837_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/mm5837") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("tap14_moved",       "shift[13] ^ shift[16]", "shift[12] ^ shift[16]"),
 ("tap17_moved",       "shift[13] ^ shift[16]", "shift[13] ^ shift[15]"),
 ("tap14_dropped",     "shift[13] ^ shift[16]", "shift[16]"),
 ("tap17_dropped",     "shift[13] ^ shift[16]", "shift[13]"),
 ("reset_value",       "shift <= 17'h1ffff;", "shift <= 17'h1fffe;"),
 ("out_bit",           "assign out = shift[16];", "assign out = shift[15];"),
 ("ce_ignored",        "else if (ce) shift", "else if (1'b1) shift"),
 ("rst_ignored",       "if (rst)     shift <= 17'h1ffff;\n    else if (ce) shift", "if (1'b0)     shift <= 17'h1ffff;\n    else if (ce) shift"),
 ("shift_right",       "{shift[15:0], shift[13] ^ shift[16]}", "{shift[13] ^ shift[16], shift[16:1]}"),
 ("ce_priority",       "if (rst)     shift <= 17'h1ffff;\n    else if (ce) shift <= {shift[15:0], shift[13] ^ shift[16]};", "if (ce) shift <= {shift[15:0], shift[13] ^ shift[16]};\n    else if (rst) shift <= 17'h1ffff;"),
 ("feedback_inverted", "{shift[15:0], shift[13] ^ shift[16]}", "{shift[15:0], ~(shift[13] ^ shift[16])}"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (pattern count %d)" % src.count(old)
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "mm5837.sv")
    open(f, "w").write(src.replace(old, new))
    cmd = ["verilator", "--cc", "--exe", "--build", "-j", "1", "-O1", "-Wno-fatal", "-public-flat-rw", "--top-module", "mm5837",
           "-CFLAGS", "-std=c++17 -O1 -I%s" % HERE, "-Mdir", d + "/obj", f, TB]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        return name, "BUILD-FAIL " + r.stderr[-300:]
    r = subprocess.run([d + "/obj/Vmm5837", "all", "--seeds", "1", "--cycles", "2000000"], capture_output=True, text=True)
    first = next((l for l in r.stdout.splitlines() if l.startswith("DIVERGENCE")), "")
    return name, ("CAUGHT  " + first[:110]) if r.returncode else "SURVIVED"

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    res = []
    for m in M:
        n, s = build_run(m)
        print("%-24s %s" % (n, s), flush=True)
        res.append((n, s))
    bad = sum(not s.startswith("CAUGHT") for n, s in res)
    print("%d mutants, %d caught, %d not caught" % (len(M), len(M) - bad, bad))
    sys.exit(1 if bad else 0)
