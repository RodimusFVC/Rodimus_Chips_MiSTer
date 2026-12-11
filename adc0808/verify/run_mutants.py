#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/adc0808.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench (exit 1 = DIVERGENCE). usage: python3 -B -I run_mutants.py   (OUT overridable by env ADC_OUT)"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "adc0808.sv")
OUT = os.environ.get("ADC_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/adc0808") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("conversion_63_clocks",  "localparam int    T64I = 64 * DIV;", "localparam int    T64I = 63 * DIV;"),
 ("ready_skipped",         "S_START: begin n_st = S_READY; n_t = T1; end",
                           "S_START: begin n_st = S_RUN; n_sar = vsel; n_eoc = 1'b0; n_t = T64; end"),
 ("eoc_low_at_start",      "S_START: begin n_st = S_READY; n_t = T1; end", "S_START: begin n_st = S_READY; n_eoc = 1'b0; n_t = T1; end"),
 ("falling_no_rearm",      "            n_t     = T1;\n            n_start = start;", "            if (start) n_t = T1;\n            n_start = start;"),
 ("rising_keeps_state",    "            if (start) n_st = S_START;\n", ""),
 ("rd_no_clear",           "if (rd) n_eff = 1'b0;", "if (1'b0) n_eff = 1'b0;"),
 ("rd_before_timer",       "if (rd) n_eff = 1'b0;", "if (rd && !(t == 16'd1 && st == S_RUN)) n_eff = 1'b0;"),
 ("end_keeps_first_sample", "default: begin n_st = S_IDLE; n_sar = vsel;", "default: begin n_st = S_IDLE;"),
 ("ff_not_set",            "n_eoc = 1'b1; n_eff = 1'b1;", "n_eoc = 1'b1;"),
 ("aos_always_rises",      "if (!n_start) n_st = S_START;", "n_st = S_START;"),
 ("aos_no_address",        "            n_adr   = addr;\n            n_t     = T1;", "            n_t     = T1;"),
 ("ale_ignored",           "if (ale) n_adr = addr;", "if (1'b0) n_adr = addr;"),
 ("sample_live_addr_pin",  "wire [7:0] vsel = vin[{adr, 3'b000} +: 8];", "wire [7:0] vsel = vin[{addr, 3'b000} +: 8];"),
 ("idle_expiry_rearms",    "S_IDLE:  n_t = 16'd0;", "S_IDLE:  n_t = T1;"),
 ("timer_fires_early",     "if (t == 16'd1) begin", "if (t == 16'd2) begin"),
 ("reset_sar_00",          "sar     <= 8'hFF;", "sar     <= 8'h00;"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (old occurs %d times)" % src.count(old)
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "adc0808.sv"); open(f, "w").write(src.replace(old, new))
    b = subprocess.run(["make", "-s", "-C", HERE, "build", "OUT=" + d, "RTL=" + f], capture_output=True, text=True)
    if b.returncode:
        return name, "BUILD FAIL " + b.stderr[-300:]
    r = subprocess.run([os.path.join(d, "obj", "Vtb_top"), "all", "--seeds", "2", "--cycles", "500000"], capture_output=True, text=True)
    if r.returncode == 1:
        first = [l for l in r.stderr.splitlines() if l.startswith("DIVERGENCE")]
        return name, "caught: " + (first[0] if first else "?")
    return name, "SURVIVED (rc %d)" % r.returncode

if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--check-patterns":     # each mutant applies exactly once (no build)
        src = open(RTL).read()
        bad = [n for n, o, _ in M if src.count(o) != 1]
        print("%d mutants, %d patterns not found exactly once%s" % (len(M), len(bad), (": " + ", ".join(bad)) if bad else ""))
        sys.exit(1 if bad else 0)
    with ThreadPoolExecutor(4) as ex:
        res = list(ex.map(build_run, M))
    surv = 0
    for name, r in res:
        print("%-24s %s" % (name, r))
        surv += not r.startswith("caught")
    print("%d mutants, %d caught, %d not caught" % (len(M), len(M) - surv, surv))
    sys.exit(1 if surv else 0)
