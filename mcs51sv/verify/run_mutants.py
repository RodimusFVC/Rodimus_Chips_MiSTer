#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/mcs51sv.sv (asserted to match exactly once), built into its own model and
# run through: directed, every opcode x 6000 random-state executions, 2 x 1.5 M random-program steps.  A mutant is CAUGHT when
# any of those exits non-zero (mismatch or hang).  A control run (no change) must pass the same set.
import os, sys, subprocess, concurrent.futures as cf, shutil

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "mcs51sv.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("addc_ignores_carry", "wire        cin     = (op[7:4] == 4'h2) ? 1'b0 : cy;", "wire        cin     = 1'b0;"),
 ("subb_ov_silicon_formula", "wire        s8_7    = s_op[7] ^ (cin & (&s_op[6:0]));", "wire        s8_7    = s_op[7];"),
 ("mul_ov_from_high_byte", "ov <= mul_r[8];", "ov <= |mul_r[15:8];"),
 ("da_final_carry_dropped", "|| da1[8];", ";"),
 ("inc_dptr_one_cycle", "cyc_left <= cyc_left + cyc;", "cyc_left <= cyc_left + ((op == 8'hA3) ? 3'd1 : cyc);"),
 ("t0_mode2_no_reload", "n_tl0 = s8_0[8] ? s8r_0 : s8_0[7:0]; end", "n_tl0 = s8_0[7:0]; end"),
 ("t0_mode0_tl_not_masked", "n_tl0 = {3'b000, s13_0[4:0]}; end", "n_tl0 = s13_0[7:0]; end"),
 ("t0_mode3_th0_frozen", "n_th0 = s8h[7:0];", "n_th0 = th0;"),
 ("irq_priority_ignored", "wire       req_prio = |hp;", "wire       req_prio = 1'b0;"),
 ("irq_order_reversed", "wire [2:0] sel_i = sel[0] ? 3'd0 : sel[1] ? 3'd1 : sel[2] ? 3'd2 : sel[3] ? 3'd3 : 3'd4;",
                        "wire [2:0] sel_i = sel[3] ? 3'd3 : sel[2] ? 3'd2 : sel[1] ? 3'd1 : sel[0] ? 3'd0 : 3'd4;"),
 ("ri_write_above_7f_hits_sfr", "w_ind = (a_wr == WR_PTR) || (a_wr == WR_SP) ||", "w_ind = (a_wr == WR_SP) ||"),
 ("ri_read_above_7f_aliases", "wire [7:0] rd_val  = ea[7] ? (ea_ind ? 8'd0 : sfr_q) : iram_q;", "wire [7:0] rd_val  = ea[7] ? (ea_ind ? iram_q : sfr_q) : iram_q;"),
 ("movx_ack_ignored", "S_MX: if (x_ack) begin", "S_MX: if (1'b1) begin"),
 ("movx_ri_high_from_p2_pins", "assign x_a  = op[1] ? {p2, ptr} : {dph, dpl};", "assign x_a  = op[1] ? {p2_i, ptr} : {dph, dpl};"),
 ("rmw_reads_pins", "wire        rwm = a_rwm;", "wire        rwm = 1'b0;"),
 ("pop_sp_not_decremented", "st <= (op == 8'hD0) ? S_POP2 : S_BURN;", "st <= S_BURN;"),
 ("jb_intx_hack_off", "if ((sel_i == 3'd0 && lastjb0) || (sel_i == 3'd2 && lastjb1)) pc <= jbfall;", "if (1'b0) pc <= jbfall;"),
 ("uart_baud_not_divided", "n_txclk = u_txclk + {4'd0, ~n_smod};", "n_txclk = u_txclk + 5'd1;"),
 ("t1_gate_ignored", "if (tmod[7] && ls_i1) d1 = 9'd0;", "if (1'b0) d1 = 9'd0;"),
 ("int0_edge_mode_clears_ie0", "else if (ev_cl[0] && !tcon[0]) tcon[1] <= 1'b0;", "else if (ev_cl[0]) tcon[1] <= 1'b0;"),
 ("t0_counts_while_stopped", "if (ev_as[2] && run0)", "if (ev_as[2])"),
 ("reti_does_not_inhibit_poll", "act <= act[1] ? {1'b0, act[0]} : 2'b00;\n                        delayed <= 5'h1f;", "act <= act[1] ? {1'b0, act[0]} : 2'b00;\n                        delayed <= 5'h00;"),
 ("ie_write_does_not_inhibit_poll", "8'hA8: begin ie <= wd; delayed <= 5'h1f; end", "8'hA8: begin ie <= wd; end"),
 ("div_by_zero_ov_clear", "if (breg == 8'd0) ov <= 1'b1;", "if (breg == 8'd0) ov <= 1'b0;"),
 ("cjne_carry_le", "cy <= (cj_l < cj_r);", "cy <= (cj_l <= cj_r);"),
 ("djnz_off_by_one", "if ((t - 8'd1) != 8'd0) pc <= rel_tgt;", "if ((t - 8'd1) != 8'd1) pc <= rel_tgt;"),
 ("clr_bit_is_setb", "8'hC2: wd <= t & ~bmask;", "8'hC2: wd <= t | bmask;"),
 ("movc_pc_off_by_one", "rom_a <= {8'd0, acc} + ((op == 8'h93) ? {dph, dpl} : pc);", "rom_a <= {8'd0, acc} + ((op == 8'h93) ? {dph, dpl} : pc - 16'd1);"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "mcs51sv.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("ops", ["ops", "0", "255", "6000", "7"]),
         ("rand-a", ["rand", "1500000", "71"]),
         ("rand-b", ["rand", "1500000", "72"])]

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if exe is None:
        return name, "BUILD-FAILED", log[-200:]
    for tn, args in TESTS:
        try:
            r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=900)
        except subprocess.TimeoutExpired:
            return name, "CAUGHT(%s: timeout)" % tn, ""
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l or "FAILED" in l or "hang" in l), ls[0])[:110]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
res = []
with cf.ThreadPoolExecutor(max_workers=8) as ex:
    for name, st, info in ex.map(run_one, items):
        print("%-34s %-22s %s" % (name, st, info), flush=True)
        res.append((name, st))
ctrl = [s for n, s in res if n == "control_unmodified"][0]
muts = [(n, s) for n, s in res if n != "control_unmodified"]
caught = sum(1 for n, s in muts if s.startswith("CAUGHT"))
print("control (unmodified RTL): %s" % ("PASS (no mismatch)" if ctrl == "SURVIVED" else "FAILED: " + ctrl))
print("mutants caught: %d / %d" % (caught, len(muts)))
sys.exit(0 if caught == len(muts) and ctrl == "SURVIVED" else 1)
