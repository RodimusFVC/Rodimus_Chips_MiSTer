#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/x2212.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench. usage: python3 -B -I run_mutants.py   (OUT overridable by env X2212_OUT). One build / sim at a time."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "x2212.sv")
TB = os.path.join(HERE, "tb_x2212.cpp")
OUT = os.environ.get("X2212_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/x2212") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("recall_store_swapped",   "op_recall <= do_recall;", "op_recall <= do_store;"),
 ("store_level_triggered",  "wire do_store  = !store_n  &&  p_store_n  && !busy;", "wire do_store  = !store_n && !busy;"),
 ("recall_level_triggered", "wire do_recall = !recall_n &&  p_recall_n && !busy && !do_store;", "wire do_recall = !recall_n && !busy && !do_store;"),
 ("copy_one_short",         "if (rd_a == 8'd255) rd_v <= 1'b0;", "if (rd_a == 8'd254) rd_v <= 1'b0;"),
 ("write_addr_early",       "wr_a <= rd_a;", "wr_a <= rd_a + 8'd1;"),
 ("nv_write_dropped",       "if (nv_we) e2[nv_a] <= nv_din;", "if (1'b0) e2[nv_a] <= nv_din;"),
 ("bus_write_ignores_cs",   "(cs && we);", "we;"),
 ("busy_drops_write_stage", "assign busy = rd_v | wr_v;", "assign busy = rd_v;"),
 ("store_write_always",     "wire       e2b_we = busy && !op_recall && wr_v;", "wire       e2b_we = busy && wr_v;"),
 ("nv_dout_bit3_dropped",   "assign nv_dout = e2_qa;", "assign nv_dout = e2_qa & 4'h7;"),
 ("pins_not_tracked_busy",  "p_store_n <= store_n; p_recall_n <= recall_n;", "if (!busy) begin p_store_n <= store_n; p_recall_n <= recall_n; end"),
 ("sram_copy_addr_swapped", "(op_recall ? wr_a : rd_a) : a;", "(op_recall ? rd_a : wr_a) : a;"),
 ("e2_copy_addr_swapped",   "wire [7:0] e2b_a  = op_recall ? rd_a : wr_a;", "wire [7:0] e2b_a  = op_recall ? wr_a : rd_a;"),
 ("sram_power_up_zero",     "sram[i] = 4'hF; e2[i] = 4'hF;", "sram[i] = 4'h0; e2[i] = 4'hF;"),
 ("e2_power_up_zero",       "sram[i] = 4'hF; e2[i] = 4'hF;", "sram[i] = 4'hF; e2[i] = 4'h0;"),
 ("recall_data_from_sram",  "wire [3:0] sr_d  = busy ? e2_qb : din;", "wire [3:0] sr_d  = busy ? sr_q : din;"),
 ("store_data_from_e2",     "if (e2b_we) e2[e2b_a] <= sr_q;", "if (e2b_we) e2[e2b_a] <= e2_qb_r;"),
 ("bus_dout_inverted_bit0", "assign dout = sr_q;", "assign dout = {sr_q[3:1], ~sr_q[0]};"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (pattern count %d)" % src.count(old)
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "x2212.sv")
    open(f, "w").write(src.replace(old, new))
    cmd = ["verilator", "--cc", "--exe", "--build", "-j", "1", "-O1", "-Wno-fatal", "-public-flat-rw", "--top-module", "x2212",
           "-CFLAGS", "-std=c++17 -O1 -I%s" % HERE, "-Mdir", d + "/obj", f, TB]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        return name, "BUILD-FAIL " + r.stderr[-300:]
    r = subprocess.run([d + "/obj/Vx2212", "all", "--seeds", "1", "--cycles", "2000000"], capture_output=True, text=True)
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
