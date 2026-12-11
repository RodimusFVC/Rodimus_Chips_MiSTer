#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/slapstic.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench (exit 1 = DIVERGENCE). usage: python3 -B -I run_mutants.py   (OUT overridable by env SLAP_OUT)"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "slapstic.sv")
OUT = os.environ.get("SLAP_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/slapstic") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("alt1_in_range_on_all",  "wire h_alt1  = (CLS == 0) ? (cs && m_alt1) : m_alt1;", "wire h_alt1  = cs && m_alt1;"),
 ("alt3_in_range_on_all",  "wire h_alt3  = (CLS == 2) ? m_alt3 : (cs && m_alt3);", "wire h_alt3  = cs && m_alt3;"),
 ("alt2_101_in_range",     "(CLS == 0 ? (!cs && m_alt2) : (cs && m_alt2))", "(cs && m_alt2)"),
 ("altvalid_no_add",       "else if (CLS == 2 && h_add1) st <= S_ADD_LOAD;\n                    else st <= S_ACTIVE;                                 // sequence break",
                           "else st <= S_ACTIVE;                                 // sequence break"),
 ("bit_no_parity",         "wire b_clr0  = odd ? h_b3c0 : h_b3s1;", "wire b_clr0  = h_b3c0;"),
 ("bit_flip_stuck",        "wire [3:0] b_flip = odd ? S_BIT_SET_EVEN : S_BIT_SET_ODD;", "wire [3:0] b_flip = S_BIT_SET_EVEN;"),
 ("altshift_ignored",      "wire [1:0]  a_sel = (ALTSHIFT == 2'd0) ? a[1:0] :", "wire [1:0]  a_sel = 1'b1 ? a[1:0] :"),
 ("commit_breaks",         "else if (h_alt4) begin cur_bank <= loaded; st <= S_IDLE; end", "else if (h_alt4) begin cur_bank <= loaded; st <= S_IDLE; end\n                    else st <= S_ACTIVE;"),
 ("add_plus2_is_3",        "loaded <= loaded + 2'd2;", "loaded <= loaded + 2'd3;"),
 ("addload_no_break",      "else if (h_add2) begin loaded <= cur_bank; st <= S_ADD_SET; end\n                    else st <= S_ACTIVE;",
                           "else if (h_add2) begin loaded <= cur_bank; st <= S_ADD_SET; end"),
 ("101_14_address_pins",   "(CHIP == 101) ? 14'h1fff : 14'h3fff", "14'h3fff"),
 ("reset_bank_3",          "cur_bank <= BANKSTART;", "cur_bank <= 2'd3;"),
 ("bitload_keeps_loaded",  "begin loaded <= cur_bank; st <= S_BIT_SET_ODD; end", "begin st <= S_BIT_SET_ODD; end"),
 ("commit_ignores_reset",  "S_ALT_COMMIT:\n                    if      (h_reset) st <= S_ACTIVE;\n                    else if (h_alt4)", "S_ALT_COMMIT:\n                    if (h_alt4)"),
 ("reset_ignores_cs",      "wire h_reset = cs && (am == 14'd0);", "wire h_reset = (am == 14'd0);"),
 ("bank_ignores_cs",       "wire h_bk0 = cs && (am == BK0);", "wire h_bk0 = (am == BK0);"),
 ("no_access_qualifier",   "end else if (access) begin", "end else begin"),
 ("table_104_alt2",        "16'h3735", "16'h3734"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (old occurs %d times)" % src.count(old)
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "slapstic.sv"); open(f, "w").write(src.replace(old, new))
    b = subprocess.run(["make", "-s", "-C", HERE, "build", "OUT=" + d, "RTL=" + f], capture_output=True, text=True)
    if b.returncode:
        return name, "BUILD FAIL " + b.stderr[-300:]
    r = subprocess.run([os.path.join(d, "obj", "Vtb_top"), "all", "--seeds", "2", "--cycles", "500000"], capture_output=True, text=True)
    if r.returncode == 1:
        first = [l for l in r.stderr.splitlines() if l.startswith("DIVERGENCE")]
        return name, "caught: " + (first[0] if first else "?")
    return name, "SURVIVED (rc %d)" % r.returncode

with ThreadPoolExecutor(4) as ex:
    res = list(ex.map(build_run, M))
surv = 0
for name, r in res:
    print("%-22s %s" % (name, r))
    surv += not r.startswith("caught")
print("%d mutants, %d caught, %d not caught" % (len(M), len(M) - surv, surv))
sys.exit(1 if surv else 0)
