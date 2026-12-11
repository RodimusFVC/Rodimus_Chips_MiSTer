#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/upd7759sv.sv (asserted to match exactly once), built into its own model
# and run through: directed (quick sweep) and 3 random runs of 400 k steps per channel.  A mutant is CAUGHT when any of
# those exits non-zero (mismatch, lag in a no-lag segment, handshake violation or hang).  The unmodified control must pass.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "upd7759sv.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("drop_drq_20_clocks", "n_post_cl = n_cl - 18'sd21;", "n_post_cl = n_cl - 18'sd20;"),
 ("first_req_wait_45", "n_cl = 18'sd44;\n            n_state = ST_LAST_SAMPLE;", "n_cl = 18'sd45;\n            n_state = ST_LAST_SAMPLE;"),
 ("last_sample_ge", "n_state = (req > rbyte) ? ST_IDLE : ST_DUMMY1;", "n_state = (req >= rbyte) ? ST_IDLE : ST_DUMMY1;"),
 ("slave_req_0f", "n_req = mode ? fifo_in : 8'h10;", "n_req = mode ? fifo_in : 8'h0f;"),
 ("offset_shift_7759_8", "n_off = V56 ? {1'b0, rbyte, 8'd0} : {rbyte, 9'd0};", "n_off = V56 ? {1'b0, rbyte, 8'd0} : {1'b0, rbyte, 8'd0};"),
 ("dummy2_no_increment", "n_off = off + 17'd1;\n            n_fvh = 1'b0;", "n_off = off;\n            n_fvh = 1'b0;"),
 ("repeat_no_jump", "assign bh_off = (rc != 4'd0) ? rep_off : off;", "assign bh_off = off;"),
 ("silence_512_units", "n_cl = $signed({1'b0, hdr_p1, 10'd0});", "n_cl = $signed({2'b00, hdr_p1, 9'd0});"),
 ("end_ignores_first_valid", "n_state = ((rbyte == 8'd0) && fvh) ? ST_IDLE : ST_BLOCK_HEADER;", "n_state = (rbyte == 8'd0) ? ST_IDLE : ST_BLOCK_HEADER;"),
 ("silence_keeps_sample", "n_smp = 16'sd0;\n                    n_ast = 4'd0;", "n_ast = 4'd0;"),
 ("nibble_count_no_plus1", "n_nib = {1'b0, rbyte} + 9'd1;", "n_nib = {1'b0, rbyte};"),
 ("adpcm_clamp_14", "n_ast = adp_st[5] ? 4'd0 : adp_st[4] ? 4'd15 : adp_st[3:0];", "n_ast = adp_st[5] ? 4'd0 : adp_st[4] ? 4'd14 : adp_st[3:0];"),
 ("adpcm_no_sign", "assign adp_step = adp_nib[3] ? (16'd0 - {8'd0, adp_mag}) : {8'd0, adp_mag};", "assign adp_step = {8'd0, adp_mag};"),
 ("step_table_213", "7'd127: step_mag = 8'd214;", "7'd127: step_mag = 8'd213;"),
 ("lsn_uses_high_nibble", "adp_nib = adata[3:0];", "adp_nib = adata[7:4];"),
 ("first_valid_on_zero", "if (rbyte != 8'd0) n_fvh = 1'b1;", "n_fvh = 1'b1;"),
 ("timer_no_u32_wrap", "tm_cnt <= {{14{cl[17]}}, cl};", "tm_cnt <= {14'd0, cl};"),
 ("timer_stops_at_idle", "if (state != ST_IDLE || old_state != ST_IDLE) begin", "if (state != ST_IDLE) begin"),
 ("reset_keeps_drq_pin", "if (drq_i && !V56) drq_pin <= 1'b0;", "if (1'b0) drq_pin <= 1'b0;"),
 ("pool_adds_3", "pos <= pos + 12'd4;", "pos <= pos + 12'd3;"),
 ("pool_only_standalone", "pos <= pos + 12'd4;", "if (mode) pos <= pos + 12'd4;"),
 ("idle_break_keeps_count", "cl <= 18'sd0;\n                        seq <= S_IDLE;", "cl <= n_cl;\n                        seq <= S_IDLE;"),
 ("pool_compare_gt", "end else if ($signed({6'd0, pos}) >= cl) begin", "end else if ($signed({6'd0, pos}) > cl) begin"),
 ("idle_output_holds", "sample <= 16'sd0;\n                        seq <= S_IDLE;", "seq <= S_IDLE;"),
 ("start_in_slave_mode", "assign st_accept = ap_st && m_start && (state_2 == ST_IDLE) && mode_2 && reset_1;", "assign st_accept = ap_st && m_start && (state_2 == ST_IDLE) && reset_1;"),
 ("md_in_reset", "assign md_fall   = ap_md && m_md && (state == ST_IDLE) && m_reset;", "assign md_fall   = ap_md && m_md && (state == ST_IDLE);"),
 ("md_after_reset_in_write", "assign md_fall   = ap_md && m_md && (state == ST_IDLE) && m_reset;", "assign md_fall   = ap_md && m_md && (state == ST_IDLE) && reset_1;"),
 ("start_before_reset_in_write", "&& mode_2 && reset_1;", "&& mode_2 && m_reset;"),
 ("output_phase_1", "bat <= (sph == 2'd0);", "bat <= (sph == 2'd1);"),
 ("start_delay_ignored", "localparam logic [31:0] CL_START32 = 70 + START_DELAY;", "localparam logic [31:0] CL_START32 = 70;"),
 ("msn_wait_sr_x2", "n_cl = $signed({9'd0, sr, 2'b00});\n            n_nib = nib - 9'd1;\n            n_state = (nib == 9'd1) ? ST_BLOCK_HEADER : ST_NIBBLE_LSN;",
                    "n_cl = $signed({10'd0, sr, 1'b0});\n            n_nib = nib - 9'd1;\n            n_state = (nib == 9'd1) ? ST_BLOCK_HEADER : ST_NIBBLE_LSN;"),
 ("data_write_uses_old_latch", "if (ap_dw) fifo_in <= wr ? din : dval;", "if (ap_dw) fifo_in <= dval;"),
 ("start_pulse_lost_while_busy", "tog_st <= ap_st ? (start != !m_start) : (tog_st || (start != m_start));", "tog_st <= ap_st ? 1'b0 : (start != m_start);"),
 ("events_before_pending_ce", "assign ap_ev   = (seq == S_IDLE) && (cep == 16'd0) && ev_any;", "assign ap_ev   = (seq == S_IDLE) && ev_any;"),
 ("rom_ack_ignored", "        if (rom_ack) begin\n            pf_busy <= 1'b0;", "        if (1'b1) begin\n            pf_busy <= 1'b0;"),
 ("prefetch_disabled", "    pred_en = 1'b1;\n    case (pred_s)", "    pred_en = 1'b0;\n    case (pred_s)"),
 ("drq_pin_in_standalone", "if (ret_bat) begin\n                    if (n_state == ST_IDLE) begin", "if (ret_bat) begin\n                    if (n_drq != drq_i && !V56) drq_pin <= n_drq;\n                    if (n_state == ST_IDLE) begin"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "upd7759sv.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-300:].replace("\n", " ")

TESTS = [("directed", ["directed", "5", "quick"]),
         ("rand-a", ["rand", "400000", "71"]),
         ("rand-b", ["rand", "400000", "72"]),
         ("rand-c", ["rand", "400000", "73"])]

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
            r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=1800)
        except subprocess.TimeoutExpired:
            return name, "CAUGHT(%s: timeout)" % tn, ""
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l or "FAILED" in l), ls[0] if ls else "")[:130]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
jobs = int(os.environ.get("JOBS", "16"))
res = []
with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
    for r in ex.map(run_one, items):
        res.append(r)
        print("%-30s %-24s %s" % r, flush=True)
ctl = res[0]
caught = sum(1 for r in res[1:] if r[1].startswith("CAUGHT"))
print("control: %s" % ("PASS" if ctl[1] == "SURVIVED" else "FAILED " + ctl[1]))
print("mutants caught: %d / %d" % (caught, len(M)))
open(os.path.join(out, "mutants_results.txt"), "w").write(
    "\n".join("%-30s %-24s %s" % r for r in res) + "\ncontrol: %s\nmutants caught: %d / %d\n" %
    ("PASS" if ctl[1] == "SURVIVED" else "FAILED", caught, len(M)))
sys.exit(0 if ctl[1] == "SURVIVED" and caught == len(M) else 1)
