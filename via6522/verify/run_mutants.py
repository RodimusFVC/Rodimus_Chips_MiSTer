#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/via6522.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench (exit 1 = DIVERGENCE). usage: python3 -B -I run_mutants.py [--ext-only]   (OUT overridable by env
VIA_OUT). --ext-only: the bench compares only dout / pins / irq_n, not the internal state (each mutant must still be
caught through the chip's outside)."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "via6522.sv")
OUT = os.environ.get("VIA_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/via6522") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 # T1
 ("t1_start_period_n3",   "n_t1tmr  = {1'b0, din, t1ll} + 17'd2;", "n_t1tmr  = {1'b0, din, t1ll} + 17'd3;"),
 ("t1_freerun_period_n1", "if (acr[6]) n_t1tmr = {1'b0, t1lh, t1ll} + 17'd2;", "if (acr[6]) n_t1tmr = {1'b0, t1lh, t1ll} + 17'd1;"),
 ("t1_oneshot_rearms",    "if (acr[6]) n_t1tmr = {1'b0, t1lh, t1ll} + 17'd2;", "n_t1tmr = {1'b0, t1lh, t1ll} + 17'd2;"),
 ("t1_pb7_no_toggle",     "if (acr[7]) n_t1pb7 = ~t1pb7;", "if (1'b0) n_t1pb7 = ~t1pb7;"),
 ("t1ch_pb7_stays_high",  "n_t1pb7  = ~acr[7];", "n_t1pb7  = 1'b1;"),
 ("t1_anchor_ffff_kept",  "if (t1_anchor && c1[15:0] == 16'hFFFF) c1cur = 17'h1FFFF;", "if (1'b0) c1cur = 17'h1FFFF;"),
 ("t1_load_ffff_normal",  "n_c1 = (l1 == 16'hFFFF) ? 17'h1FFFF : {1'b0, l1};", "n_c1 = {1'b0, l1};"),
 ("t1_reload_old_latch",  "else if (c1cur == 17'h1FFFF) n_c1 = {1'b0, l1};", "else if (c1cur == 17'h1FFFF) n_c1 = {1'b0, t1lh, t1ll};"),
 ("t1cl_read_no_clear",   "4'd4: n_ifr[6] = 1'b0;", "4'd4: ;"),
 ("t1lh_write_no_clear",  "n_t1lh    = din;\n                        n_ifr[6]  = 1'b0;", "n_t1lh    = din;"),
 # T2
 ("t2_period_n1",         "({1'b0, din, t2ll} + 17'd2)", "({1'b0, din, t2ll} + 17'd1)"),
 ("t2_8bit_delay_n3",     "wire [16:0] t2dly8 = t2mul + {9'd0, t2ll} + 17'd2;", "wire [16:0] t2dly8 = t2mul + {9'd0, t2ll} + 17'd3;"),
 ("t2_armed_read_off1",   "wire [15:0] t2m2  = t2tmr[15:0] - 16'd2;", "wire [15:0] t2m2  = t2tmr[15:0] - 16'd1;"),
 ("t2_after_tick_fffe",   "c2now    = 16'hFFFF;", "c2now    = 16'hFFFE;"),
 ("pb6_counts_rising",    "if (in_b[6] && !pb_i[6] && n_acr[5]) begin", "if (!in_b[6] && pb_i[6] && n_acr[5]) begin"),
 ("pb6_irq_when_inactive", "if (n_pcnt == 16'd0 && n_t2act) begin", "if (n_pcnt == 16'd0) begin"),
 ("acr_to_pb6_no_minus1", "n_pcnt  = t2v - 16'd1;", "n_pcnt  = t2v;"),
 ("acr_from_pb6_n1",      "n_t2tmr = {1'b0, t2v} + 17'd2;", "n_t2tmr = {1'b0, t2v} + 17'd1;"),
 ("t2_8bit_reload_old_ll", "n_lo9 = {1'b0, n_t2ll};", "n_lo9 = {1'b0, t2ll};"),
 ("t2_8bit_no_borrow",    "n_hi8 = hi8 - 8'd1;", "n_hi8 = hi8;"),
 # shift register
 ("sr_out_lsb_first",     "n_out_cb2 = sr[7];\n                        n_sr      = {sr[6:0], sr[7]};",
                          "n_out_cb2 = sr[0];\n                        n_sr      = {sr[0], sr[7:1]};"),
 ("sr_irq_count_1",       "end else if (!so_rt(acr[4:2]) && scnt == 4'd0) begin", "end else if (!so_rt(acr[4:2]) && scnt == 4'd1) begin"),
 ("sr_mode4_interrupts",  "end else if (!so_rt(acr[4:2]) && scnt == 4'd0) begin", "end else if (scnt == 4'd0) begin"),
 ("sr_in_irq_at_once",    "n_sirq  = 1'b1;                                 // SR IRQ one cycle later", "n_ifr[2] = 1'b1;"),
 ("sr_o2_every_2",        "n_shtmr = 9'd1;", "n_shtmr = 9'd2;"),
 ("sr_read_always_restarts", "if (si_ext(acr[4:2]) || so_ext(acr[4:2]) || n_ifr[2] || (n_sdone && !sr_off(acr[4:2]))) begin", "if (1'b1) begin"),
 ("sr_write_o2_start_3",  "if (so_o2(acr[4:2]) || si_o2(acr[4:2])) begin\n                            if (n_shtmr == 9'd0) n_shtmr = 9'd2;",
                          "if (so_o2(acr[4:2]) || si_o2(acr[4:2])) begin\n                            if (n_shtmr == 9'd0) n_shtmr = 9'd3;"),
 ("acr_t2sr_first_edge_2", "n_shtmr = {1'b0, t2v[7:0]} + 9'd3;", "n_shtmr = {1'b0, t2v[7:0]} + 9'd2;"),
 ("ext_out_on_rising",    "if (!cb1_i) begin\n                    n_out_cb2 = n_sr[7];", "if (cb1_i) begin\n                    n_out_cb2 = n_sr[7];"),
 ("mode0_no_cb1_shift",   "end else if (si_ext(n_acr[4:2]) || sr_off(n_acr[4:2])) begin", "end else if (si_ext(n_acr[4:2])) begin"),
 ("ext_in_old_cb2",       "n_sr   = {n_sr[6:0], n_in_cb2};", "n_sr   = {n_sr[6:0], in_cb2};"),
 # handshake / control lines
 ("ca2_pulse_never_ends", "if (ca2p) n_out_ca2 = 1'b1;", "if (1'b0) n_out_ca2 = 1'b1;"),
 ("cb2_datasheet_pulse",  "if (n_out_cb2 && pcr[7:6] == 2'b10) n_out_cb2 = 1'b0;   // handshake and \"pulse\" (MAME)",
                          "if (n_out_cb2 && pcr[7:5] == 3'b100) n_out_cb2 = 1'b0;"),
 ("ca2_read_no_handshake", "// IRA: clear CA1 (and CA2), handshake\n                        n_ifr[1] = 1'b0;\n                        if (!(!pcr[3] && pcr[1])) n_ifr[0] = 1'b0;\n                        if (n_out_ca2 && pcr[3:2] == 2'b10) n_out_ca2 = 1'b0;",
                          "// IRA: clear CA1 (and CA2), handshake\n                        n_ifr[1] = 1'b0;\n                        if (!(!pcr[3] && pcr[1])) n_ifr[0] = 1'b0;"),
 ("ca2_edge_polarity",    "(ca2_i ? (n_pcr[3:2] == 2'b01) : (n_pcr[3:2] == 2'b00))", "(ca2_i ? (n_pcr[3:2] == 2'b00) : (n_pcr[3:2] == 2'b01))"),
 ("ca1_latch_old_pins",   "if (n_acr[0]) n_lat_a = (n_ora | ~n_ddra) & pa_i;", "if (n_acr[0]) n_lat_a = (n_ora | ~n_ddra) & in_a;"),
 ("cb1_latch_no_pb7",     "if (n_acr[7]) pb_pin[7] = n_t1pb7;", "if (1'b0) pb_pin[7] = n_t1pb7;"),
 ("acr_latch_no_capture", "if (!acr[0] && din[0]) n_lat_a = pa_in;", "if (1'b0) n_lat_a = pa_in;"),
 ("pa_read_no_wired_and", "pa_in = (ora | ~ddra) & in_a;", "pa_in = (ora & ddra) | (in_a & ~ddra);"),
 ("pa_read_live_pins",    "pa_in = (ora | ~ddra) & in_a;", "pa_in = (ora | ~ddra) & pa_i;"),
 # interrupts, reset, bus, ordering
 ("ifr7_ignores_ier",     "4'd13:   rdv = {|(ier & n_ifr), n_ifr};", "4'd13:   rdv = {|n_ifr, n_ifr};"),
 ("read_before_timers",   "4'd13:   rdv = {|(ier & n_ifr), n_ifr};", "4'd13:   rdv = {|(ier & ifr), ifr};"),
 ("irq_ignores_ier",      "assign irq_n  = ~|(ier & ifr);", "assign irq_n  = ~|ifr;"),
 ("ier_write_no_set_clr", "4'd14: n_ier = din[7] ? (ier | din[6:0]) : (ier & ~din[6:0]);", "4'd14: n_ier = din[6:0];"),
 ("res_keeps_ier",        "n_pcr = 8'h00;  n_acr = 8'h00;  n_ier = 7'h00;   n_ifr = 7'h00;", "n_pcr = 8'h00;  n_acr = 8'h00;  n_ifr = 7'h00;"),
 ("res_bus_not_ignored",  "if (cs && !res) begin", "if (cs) begin"),
 ("pb7_oe_ddr_only",      "assign pb_oe  = {ddrb[7] | acr[7], ddrb[6:0]};", "assign pb_oe  = ddrb;"),
 ("ce_ignored",           "end else if (ce) begin", "end else begin"),
 ("rst_pins_not_tracked", "in_a <= pa_i;  in_b <= pb_i;", "in_a <= 8'hFF;  in_b <= 8'hFF;"),
]

EXT = ["--ext-only"] if "--ext-only" in sys.argv else []

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (old occurs %d times)" % src.count(old)
    d = os.path.join(OUT, name); os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "via6522.sv"); open(f, "w").write(src.replace(old, new))
    b = subprocess.run(["make", "-s", "-C", HERE, "build", "OUT=" + d, "RTL=" + f], capture_output=True, text=True)
    if b.returncode:
        return name, "BUILD FAIL " + b.stderr[-300:]
    r = subprocess.run([os.path.join(d, "obj", "Vtb_top"), "all", "--seeds", "2", "--cycles", "500000"] + EXT, capture_output=True, text=True)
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
