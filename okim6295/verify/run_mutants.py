#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/okim6295.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench (exit 1 = DIVERGENCE). usage: python3 -B -I run_mutants.py   (OUT overridable by env OKI_OUT)"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "okim6295.sv")
OUT = os.environ.get("OKI_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/okim6295") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("signal_clamp_high",   "n_sum > 14'sd2047 ? 12'sd2047", "n_sum > 14'sd2046 ? 12'sd2046"),
 ("signal_clamp_low",    "n_sum < -14'sd2048 ? -12'sd2048", "n_sum < -14'sd2047 ? -12'sd2047"),
 ("step_clamp_47",       "n_stps > 7'sd48 ? 6'd48", "n_stps > 7'sd47 ? 6'd47"),
 ("shift_6_is_5",        "3'd6:    shiftval = 5'sd6;", "3'd6:    shiftval = 5'sd5;"),
 ("step_table_20",       "6'd20: stepval = 11'd107;", "6'd20: stepval = 11'd108;"),
 ("low_nibble_first",    "nib    <= v_idx[v][0] ? rom_data[3:0] : rom_data[7:4];",
                         "nib    <= v_idx[v][0] ? rom_data[7:4] : rom_data[3:0];"),
 ("volume_3_is_12",      "4'd3:    volstep = 6'd11;", "4'd3:    volstep = 6'd12;"),
 ("volume_9_audible",    "default: volstep = 6'd0;", "default: volstep = 6'd1;"),
 ("count_odd",           "v_cnt[v]   <= {1'b0, lstop - lstart, 1'b0} + 20'd2;", "v_cnt[v]   <= {1'b0, lstop - lstart, 1'b0} + 20'd1;"),
 ("start_equal_stop_ok", "lok    <= p_start < p_stop;", "lok    <= p_start <= p_stop;"),
 ("restart_busy_voice",  "smask    <= ev[7:4] & ~playing;", "smask    <= ev[7:4];"),
 ("stop_mask_bits_7_4",  "playing  <= playing & ~ev[6:3];", "playing  <= playing & ~ev[7:4];"),
 ("status_high_nibble_0", "assign dout = {4'hF, playing};", "assign dout = {4'h0, playing};"),
 ("tick_every_133",      "wire  [7:0] div_end = pin7 ? 8'd131 : 8'd164;", "wire  [7:0] div_end = pin7 ? 8'd132 : 8'd164;"),
 ("pin7_inverted",       "wire  [7:0] div_end = pin7 ? 8'd131 : 8'd164;", "wire  [7:0] div_end = pin7 ? 8'd164 : 8'd131;"),
 ("tick_before_write",   "wire  [9:0] q_ev0  = vrst ? 10'h200 : wr ? q_wrd : 10'h100;       // first event\nwire  [9:0] q_ev1  = vrst && wr ? q_wrd : 10'h100;",
                         "wire  [9:0] q_ev0  = vrst ? 10'h200 : (wr && !tick) ? q_wrd : 10'h100;       // first event\nwire  [9:0] q_ev1  = wr ? q_wrd : 10'h100;"),
 ("adpcm_signal_kept",   "                    v_sig[v]   <= 12'sd0;\n", ""),
 ("rom_ok_ignored",      "            S_VW:\n                if (rom_ok) begin", "            S_VW:\n                if (1'b1) begin"),
 ("end_one_late",        "if (n_idx >= v_cnt[v]) playing[v] <= 1'b0;", "if (n_idx > v_cnt[v]) playing[v] <= 1'b0;"),
 ("reset_keeps_command", "        cmd_pend <= 1'b0;\n        rom_rd   <= 1'b0;", "        rom_rd   <= 1'b0;"),
 ("bit7_restarts_command", "                else if (cmd_pend) begin", "                else if (cmd_pend && !ev[7]) begin"),
 ("address_quarter",     "rom_addr <= v_base[v] + v_idx[v][18:1];", "rom_addr <= v_base[v] + {1'b0, v_idx[v][18:2]};"),
 ("vrst_clears_command", "// voice reset (device_reset): voices off\n                    playing <= 4'd0;",
                         "// voice reset (device_reset): voices off\n                    playing <= 4'd0; cmd_pend <= 1'b0;"),
 ("vrst_ignored",        "// voice reset (device_reset): voices off\n                    playing <= 4'd0;",
                         "// voice reset (device_reset): voices off\n                    playing <= playing;"),
 ("vrst_after_write",    "wire  [9:0] q_ev0  = vrst ? 10'h200 : wr ? q_wrd : 10'h100;       // first event\nwire  [9:0] q_ev1  = vrst && wr ? q_wrd : 10'h100;",
                         "wire  [9:0] q_ev0  = wr ? q_wrd : vrst ? 10'h200 : 10'h100;       // first event\nwire  [9:0] q_ev1  = vrst && wr ? 10'h200 : 10'h100;"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (old occurs %d times)" % src.count(old)
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "okim6295.sv"); open(f, "w").write(src.replace(old, new))
    b = subprocess.run(["make", "-s", "-C", HERE, "build", "OUT=" + d, "RTL=" + f], capture_output=True, text=True)
    if b.returncode:
        return name, "BUILD FAIL " + b.stderr[-300:]
    r = subprocess.run([os.path.join(d, "obj", "Vtb_top"), "all", "--seeds", "2", "--cycles", "1000000"], capture_output=True, text=True)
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
