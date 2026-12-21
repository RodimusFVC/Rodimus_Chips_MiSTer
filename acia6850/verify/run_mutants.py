#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/acia6850.sv (written under OUT, never in the repo) must all be caught
by the lockstep bench. usage: python3 -B -I run_mutants.py   (OUT overridable by env ACIA_OUT). One build / sim at a time."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "acia6850.sv")
TB = os.path.join(HERE, "tb_acia6850.cpp")
OUT = os.environ.get("ACIA_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/acia6850") + "/mutants"

# (name, old, new) — each `old` must occur exactly once
M = [
 ("ovrn_read_keeps_rdrf",   "else begin n_ovrn = 1'b0; n_rdrf = 1'b0; end", "else begin n_ovrn = 1'b0; end"),
 ("ovrn_read_clears_rdrf",  "begin n_ovrn = 1'b1; n_ovrn_pend = 1'b0; end", "begin n_ovrn = 1'b1; n_ovrn_pend = 1'b0; n_rdrf = 1'b0; end"),
 ("first_mr_rts_low",       "begin rts_v = 1'b1; n_first_mr = 1'b0; end", "begin rts_v = 1'b0; n_first_mr = 1'b0; end"),
 ("first_mr_never_clears",  "begin rts_v = 1'b1; n_first_mr = 1'b0; end", "begin rts_v = 1'b1; n_first_mr = 1'b1; end"),
 ("tdre_not_masked_by_cts", "tdre & divon & ~cts_hi,", "tdre & divon,"),
 ("ds_rdrf_ignores_dcd",    "rdrf & ~dcd_hi };", "rdrf };"),
 ("rx_odd_parity_dropped",  "if (w_odd) n_rx_par = !n_rx_par;", "if (1'b0) n_rx_par = !n_rx_par;"),
 ("tx_odd_parity_dropped",  "if (w_odd) n_tx_par = !n_tx_par;", "if (1'b0) n_tx_par = !n_tx_par;"),
 ("rx_7bit_not_masked",     "n_rdr = (w_bits == 4'd7 && w_par) ? {1'b0, n_rx_shift[6:0]} : n_rx_shift;", "n_rdr = n_rx_shift;"),
 ("rx_half_bit_16",         "(s == 2'd1) ? 7'd8 :", "(s == 2'd1) ? 7'd4 :"),
 ("rx_half_bit_64",         "7'd32;\nendfunction", "7'd30;\nendfunction"),
 ("fe_inverted",            "n_fe = !rxd;", "n_fe = rxd;"),
 ("stop_8n2_one",           "n_cr[4:2] == 3'd1 || n_cr[4:2] == 3'd4) ? 4'd2", "n_cr[4:2] == 3'd1) ? 4'd2"),
 ("dcd_pend_wrong_state",   "n_dcdb = 1'b1; n_dcd_pend = DP_STATUS; end", "n_dcdb = 1'b1; n_dcd_pend = DP_DATA; end"),
 ("status_read_keeps_pend", "if (n_dcd_pend == DP_STATUS) n_dcd_pend = DP_DATA;", "if (1'b0) n_dcd_pend = DP_DATA;"),
 ("dcd_bit_ignores_pend",   "if (n_dcd_pend == DP_NONE) n_dcdb = 1'b0;", "n_dcdb = 1'b0;"),
 ("data_w_in_reset",        "end else if (n_cr[1:0] != 2'b11) begin                    // data_w (ignored while in reset)", "end else begin"),
 ("break_ignored",          "end else n_txd = ~(n_cr[6:5] == 2'b11);", "end else n_txd = 1'b1;"),
 ("txirq_ignores_cts",      "n_tdre && !cts_hi) &&", "n_tdre) &&"),
 ("rxirq_ignores_dcd_pend", "(n_rdrf || n_dcd_pend != DP_NONE));", "n_rdrf);"),
 ("txc_re_no_irq_update",   "if (txc_ce || txc_re) upd = 1'b1;", "if (txc_ce) upd = 1'b1;"),
 ("status_fe_ovrn_swapped", "{ ~irq_q, pe, ovrn, fe, cts_hi, dcdb,", "{ ~irq_q, pe, fe, ovrn, cts_hi, dcdb,"),
 ("rts_decode",             "rts_v = (din[6:5] == 2'b10);", "rts_v = (din[6:5] == 2'b11);"),
 ("reset_drops_dcd_bit",    "n_dcdb = dcd_hi;", "n_dcdb = 1'b0;"),
 ("false_start_keeps_cnt",  "end else n_rx_cnt = 7'd0;", "end else n_rx_cnt = n_rx_cnt;"),
 ("tx_stop_one_bit_short",  "if (n_tx_bits == w_stop) n_tx_state = ST_START;", "if (n_tx_bits == 4'd1) n_tx_state = ST_START;"),
 ("pe_ignores_format",      "if (w_par && n_rx_par) n_pe = 1'b1;", "if (n_rx_par) n_pe = 1'b1;"),
 ("no_overrun_pending",     "if (n_rdrf) n_ovrn_pend = 1'b1;", "if (1'b0) n_ovrn_pend = 1'b1;"),
 ("tx_ignores_cts",         "if (!n_tdre && !cts_hi) begin", "if (!n_tdre) begin"),
 ("rx_cnt_wraps",           "if (n_rx_cnt != 7'd127) n_rx_cnt", "if (1'b1) n_rx_cnt"),
 ("tx_bits_wrap",           "if (n_tx_bits != 4'd15) n_tx_bits = n_tx_bits + 4'd1;\n                if (n_tx_bits == w_stop)", "n_tx_bits = n_tx_bits + 4'd1;\n                if (n_tx_bits == w_stop)"),
 ("irq_reset_low",          "rts_q <= 1'b1; irq_q <= 1'b1;", "rts_q <= 1'b1; irq_q <= 1'b0;"),
 ("parity_bit_before_data", "end else if (n_tx_bits == w_bits && w_par) begin", "end else if (n_tx_bits == w_bits && 1'b0) begin"),
 ("rx_dcd_no_state_reset",  "n_rx_state = ST_START; n_rx_cnt = 7'd0;\n        end else begin\n            if (n_dcd_pend", "n_rx_cnt = 7'd0;\n        end else begin\n            if (n_dcd_pend"),
 ("data_read_dcd_pend",     "if (n_dcd_pend == DP_DATA) n_dcd_pend = DP_NONE;", "if (1'b0) n_dcd_pend = DP_NONE;"),
 ("tdre_not_set_on_start",  "n_tdre = 1'b1;\n                n_txd = 1'b0;", "n_txd = 1'b0;"),
]

def build_run(m):
    name, old, new = m
    src = open(RTL).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (pattern count %d)" % src.count(old)
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "acia6850.sv")
    open(f, "w").write(src.replace(old, new))
    cmd = ["verilator", "--cc", "--exe", "--build", "-j", "1", "-O1", "-Wno-fatal", "-public-flat-rw", "--top-module", "acia6850",
           "-CFLAGS", "-std=c++17 -O1 -I%s" % HERE, "-Mdir", d + "/obj", f, TB]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        return name, "BUILD-FAIL " + r.stderr[-300:]
    r = subprocess.run([d + "/obj/Vacia6850", "all", "--seeds", "1", "--cycles", "2000000"], capture_output=True, text=True)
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
