#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in one RTL file (asserted to match exactly once), built (one build at a time,
# reference objects shared) and run through: music, chaos, timers, ssg, edge (30 k ticks each) and quiet (150 k ticks)
# at clk / ce 8-24 with jitter. CAUGHT = any run exits 1. The unmodified control must pass the same runs.
import os, shutil, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
verify = os.path.join(chip, "verify")
# the OPN files and the shared FM engine (../fmsv/rtl); mutants in fmsv are run through this bench too
FMSV = ["fmsv_tables.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv", "fmsv_fp.sv"]
FILES = ["ym2203sv.sv", "ym2203sv_tables.sv"] + FMSV
PATH = {f: os.path.join(chip, "..", "fmsv", "rtl", f) if f in FMSV else os.path.join(chip, "rtl", f) for f in FILES}
src = {f: open(PATH[f]).read() for f in FILES}
T, E, O = "ym2203sv.sv", "fmsv_eg.sv", "fmsv_op.sv"

M = [
 (T, "prescale_2e_always", "else if (d_h == 8'h2e && psc == 2'd0)", "else if (d_h == 8'h2e)"),
 (T, "busy_one_short", "(psc == 2'd0) ? (ce ? 8'd191 : 8'd192)", "(psc == 2'd0) ? (ce ? 8'd190 : 8'd191)"),
 (T, "tick_period_11", "assign ev_tk = ce & (cecnt == 4'd11);", "assign ev_tk = ce & (cecnt == 4'd10);"),
 (T, "fm_tick_phase_p6", "2'd0:    tk_fm = (sidx == 4'd0) || (sidx == 4'd6);", "2'd0:    tk_fm = (sidx == 4'd1) || (sidx == 4'd7);"),
 (T, "fm_tick_missing_p3", "(sidx == 4'd6) || (sidx == 4'd9);", "(sidx == 4'd6);"),
 (T, "data_read_above_0f", "((addr[7:4] == 4'd0) ? sread : 8'h00)", "(sread)"),
 (T, "port_a_read_ignores_dir", "if (addr == 8'h0e && !r7p[6])", "if (addr == 8'h0e)"),
 (T, "port_a_callback_ignores_dir", "ioa_wr <= w7[0];", "ioa_wr <= 1'b1;"),
 (T, "timer_a_units", "ta_u  = 11'd1024 - {1'b0, w24, w25};", "ta_u  = 11'd1023 - {1'b0, w24, w25};"),
 (T, "timer_b_no_phase", "tb_ud = tb_u - {9'd0, tclk};", "tb_ud = tb_u;"),
 (T, "timer_mult_p3", "2'd1:    tmul = {1'b0, n, 5'd0} + {4'd0, n, 2'd0};", "2'd1:    tmul = {1'b0, n, 5'd0} + {3'd0, n, 3'd0};"),
 (T, "flag_a_without_enable", "if (n_r27[2])\n                    n_fa = 1'b1;", "if (1'b1)\n                    n_fa = 1'b1;"),
 (T, "csm_on_bit7_only", "ev_cx = (n_r27[7:6] == 2'b10);", "ev_cx = n_r27[7];"),
 (T, "reset_keeps_timer_a", "        n_ra  = 1'b0;\n        n_rb  = 1'b0;\n    end", "        n_rb  = 1'b0;\n    end"),
 (T, "keyon_bit5_map", "kon[{2'b10, bk_d[1:0]}] <= bk_d[5];", "kon[{2'b10, bk_d[1:0]}] <= bk_d[6];"),
 (T, "keyon_channel_3", "if (bk_a == 8'h28 && bk_d[1:0] != 2'd3) begin", "if (bk_a == 8'h28) begin"),
 (T, "special_freq_latch", "fq_wd = bk_a[3] ? {lb9, bk_d} : {lb8, bk_d};", "fq_wd = {lb8, bk_d};"),
 (T, "special_slot_offset6", "2'd1:    fq_ra = 3'd3;", "2'd1:    fq_ra = 3'd4;"),
 (T, "special_mode_not_csm", "if (op_ra[1:0] == 2'd2 && mode27 != 2'b00) begin", "if (op_ra[1:0] == 2'd2 && mode27 == 2'b01) begin"),
 (T, "keycode_bit0", "(fq_q[10:7] == 4'd7) || (fq_q[10:7] >= 4'd9)};", "(fq_q[10:7] == 4'd7) || (fq_q[10:7] >= 4'd8)};"),
 (T, "phase_fnum_shift", "fsh   = {7'd0, fq_q[10:0], 1'b0} << fq_q[13:11];", "fsh   = {6'd0, fq_q[10:0], 2'b00} << fq_q[13:11];"),
 (T, "detune_sign", "st1   = q30[6] ? st0 - {12'd0, dtm} : st0 + {12'd0, dtm};", "st1   = q30[6] ? st0 + {12'd0, dtm} : st0 - {12'd0, dtm};"),
 (T, "multiple_zero", "pstep = {5'd0, st1[16:1]};", "pstep = {4'd0, st1};"),
 (T, "csm_wrong_channel", ".keyin(kon[opn] | (csm_pend && ch_cur == 2'd2))", ".keyin(kon[opn] | (csm_pend && ch_cur == 2'd1))"),
 (T, "feedback_7_shift", "3'd7:    mod10 = fsum[12:3];", "3'd7:    mod10 = fsum[13:4];"),
 (T, "alg4_sum", "3'd4:    alg_ops = {3'b010, 3'd3, 3'd0, 1'b1};", "3'd4:    alg_ops = {3'b011, 3'd3, 3'd0, 1'b1};"),
 (T, "inactive_channel_output", "if (chact)\n                    acc <=", "if (1'b1)\n                    acc <="),
 (T, "feedback_in_when_inactive", "ch_wd = clr ? 28'd0 : {f1n, chact ? o1 : f1n};", "ch_wd = clr ? 28'd0 : {f1n, o1};"),
 (T, "periodic_prepare_4095", "if (modified || pcount >= 13'd4096) begin", "if (modified || pcount >= 13'd4095) begin"),
 (T, "eg_divider_4", "egcnt    <= (egcnt[1:0] == 2'd2) ? egcnt + 16'd2 : egcnt + 16'd1;", "egcnt    <= egcnt + 16'd1;"),
 (T, "csm_cleared_without_prepare", "if (prep)\n                    csm_pend <= 1'b0;", "if (1'b1)\n                    csm_pend <= 1'b0;"),
 (T, "ssg_r13_keeps_env", "if (bk_a[3:0] == 4'd13)\n                                est <= 6'd0;", "if (1'b0)\n                                est <= 6'd0;"),
 (T, "resample_43_scale", "s_sc    <= {4'd0, 2'd3 - t_step};", "s_sc    <= {4'd0, 2'd2 - t_step};"),
 (T, "resample_23_odd_scale", "s_sc    <= t_step[0] ? 6'b000010 : 6'b000110;", "s_sc    <= t_step[0] ? 6'b000001 : 6'b000110;"),
 (T, "resample_43_held_a", "ssum[0] <= mul3(lastv[0], t_step);", "ssum[0] <= {2'b00, lastv[0]};"),
 (T, "divide_by_3", "dprod  = ssum[s_ch] * 17'd43691;", "dprod  = ssum[s_ch] * 17'd43690;"),
 (T, "tone_compare_gt", "if (tc13 >= {1'b0, sb[3:0], slo}) begin", "if (tc13 > {1'b0, sb[3:0], slo}) begin"),
 (T, "noise_period0_rule", " && nc7 != 7'd1) begin", ") begin"),
 (T, "lfsr_tap", "nst  <= {nst[0] ^ nst[3], nst[16:1]};", "nst  <= {nst[0] ^ nst[2], nst[16:1]};"),
 (T, "env_compare_gt", "if (ec17 >= {1'b0, sb, slo}) begin", "if (ec17 > {1'b0, sb, slo}) begin"),
 (T, "env_hold_no_clamp", "est_o = 6'd32;", "est_o = est;"),
 (T, "env_alternate_ignored", "evol  = est[4:0] ^ ((sb[2] ^ (sb[1] & est[5])) ? 5'd0 : 5'd31);", "evol  = est[4:0] ^ (sb[2] ? 5'd0 : 5'd31);"),
 (T, "fixed_volume_odd_bit", "vol = {sb[3:0], sb[3:0] != 4'd0};", "vol = {sb[3:0], 1'b0};"),
 (T, "mixer_noise_ignored", "if (!((nmask[s_ch] | nst[0]) & (tmask[s_ch] | tst[s_ch])))", "if (!(tmask[s_ch] | tst[s_ch]))"),
 (T, "amp_table_17", "5'd17: ssg_amp = 14'd1595;", "5'd17: ssg_amp = 14'd1596;"),
 (T, "reset_keeps_noise", "                        ncnt     <= 6'd0;\n                        nst      <= 17'd1;\n                    end", "                        ncnt     <= 6'd0;\n                    end"),
 (T, "reset_keeps_ssg_regs", "                        svld     <= 16'd0;\n                        tcnt[0]  <= 12'd0;", "                        tcnt[0]  <= 12'd0;"),
 (E, "ssgeg_start_inv_without_enable", "iv  = ssg[3] & ssg[2];", "iv  = ssg[2];"),
 (E, "release_no_snap", "a  = snap;", "a  = att;"),
 (E, "hold_level_swapped", "a = iv ? 10'h200 : 10'h3ff;", "a = iv ? 10'h3ff : 10'h200;"),
 (E, "repeat_phase_reset_mode", "if (!ssg[1])\n                phz = 1'b1;", "if (ssg[1])\n                phz = 1'b1;"),
 (E, "release_max_in_decay", "if (s == EG_RL)\n            a = 10'h3ff;", "if (s == EG_DC)\n            a = 10'h3ff;"),
 (E, "ssgeg_increment_x2", "sum = {2'b00, a2} + {6'd0, inc, 2'b00};", "sum = {2'b00, a2} + {7'd0, inc, 1'b0};"),
 (E, "ssgeg_moves_above_200", "        sum = {2'b00, a2};\n    if (egclk", "        sum = {2'b00, a2} + {8'd0, inc};\n    if (egclk"),
 (E, "attack_floor", "dec  = prod[13:4] + {9'd0, (prod[3:0] != 4'd0)};", "dec  = prod[13:4];"),
 (E, "sustain_15_not_31", "sl    = (sl4 == 4'hf) ? 10'h3e0 : {1'b0, sl4, 5'd0};", "sl    = {1'b0, sl4, 5'd0};"),
 (T, "ksr_shift", "assign ksr = kc >> (q50[6:5] ^ 2'd3);", "assign ksr = kc >> q50[6:5];"),
 (E, "inversion_kept_when_off", "if (!ssg[3])\n        iv = 1'b0;", "if (1'b0)\n        iv = 1'b0;"),
 (O, "envelope_not_inverted", "ea  = inv ? (10'h200 - att) : att;", "ea  = att;"),
 (O, "quiet_threshold", "quiet_q <= (att > 10'h380);", "quiet_q <= (att >= 10'h380);"),
 (O, "quiet_threshold_300", "quiet_q <= (att > 10'h380);", "quiet_q <= (att > 10'h300);"),
 (E, "ssgeg_start_inv_mode_bit1", "iv  = ssg[3] & ssg[2];", "iv  = ssg[3] & ssg[1];"),
 (T, "csm_never_cleared", "if (prep)\n                    csm_pend <= 1'b0;", "if (1'b0)\n                    csm_pend <= 1'b0;"),
 (T, "active_without_prepare", "if (prep)\n                    active[ch_cur] <= actacc;", "if (1'b1)\n                    active[ch_cur] <= actacc;"),
 (T, "total_level_scale", "assign op_tl  = {w_tl, 3'b000};", "assign op_tl  = {1'b0, w_tl, 2'b00};"),
 (T, "mul_bit3_weight", "(q30[3] ? {1'b0, st1, 3'b000} : 21'd0)", "(q30[3] ? {2'b00, st1, 2'b00} : 21'd0)"),
]

TESTS = [(m, [m, "30000", "77", "r8-24", "j"]) for m in ("music", "chaos", "timers", "ssg", "edge")] + [("quiet", ["quiet", "150000", "78", "r8-12"])]

def build(name, f, text):
    d = os.path.join(out, "mut", name)
    rd = os.path.join(d, "rtl")
    fd = os.path.join(d, "fmsv")
    os.makedirs(rd, exist_ok=True)
    os.makedirs(fd, exist_ok=True)
    for g in FILES:
        open(os.path.join(fd if g in FMSV else rd, g), "w").write(text if g == f else src[g])
    exe = os.path.join(d, "obj", "Vtb_top")
    if os.path.exists(exe):
        os.remove(exe)
    r = subprocess.run(["make", "-C", verify, "build", "RTLDIR=" + rd, "FMSVD=" + fd, "OUT=" + d, "REFOUT=" + os.path.join(out, "ref")],
                       capture_output=True, text=True)
    return (exe if os.path.exists(exe) else None), (r.stdout + r.stderr)[-300:].replace("\n", " ")

def run_one(item):
    f, name, old, new = item
    text = None
    if old is not None:
        assert src[f].count(old) == 1, "mutant %s: pattern matches %d times" % (name, src[f].count(old))
        text = src[f].replace(old, new)
    exe, log = build(name, f, text if text is not None else src[f])
    if exe is None:
        return name, "BUILD-FAILED", log
    for tn, args in TESTS:
        r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=3600)
        if r.returncode == 1:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:140]
            return name, "CAUGHT(%s)" % tn, first
        if r.returncode != 0:
            return name, "BENCH-EXIT-%d(%s)" % (r.returncode, tn), (r.stdout + r.stderr).strip()[-140:]
    return name, "SURVIVED", ""

for it in M:
    assert src[it[0]].count(it[2]) == 1, "mutant %s: pattern matches %d times" % (it[1], src[it[0]].count(it[2]))
if "--check" in sys.argv:
    print("patterns ok: %d" % len(M)); sys.exit(0)
ONLY = os.environ.get("YM_MUT_ONLY")
items = [(T, "control_unmodified", None, None)] + [m for m in M if not ONLY or m[1] in ONLY.split(",")]
res = []
for it in items:
    res.append(run_one(it))
    print("%-32s %-18s %s" % res[-1], flush=True)
EQUIV = {"inactive_channel_output", "feedback_in_when_inactive", "csm_cleared_without_prepare",
         "ssgeg_start_inv_without_enable", "quiet_threshold"}   # proven equivalent: see REPORT.md
caught = sum(1 for n, s, f in res[1:] if s.startswith("CAUGHT"))
if ONLY:
    print("subset run: %d caught of %d" % (caught, len(res) - 1)); sys.exit(0)
equiv = sum(1 for n, s, f in res[1:] if n in EQUIV and s == "SURVIVED")
ctrl_ok = res[0][1] == "SURVIVED"
summary = "mutants caught: %d / %d (+ %d proven equivalent survivors); control %s" % (caught, len(M) - equiv, equiv, "passes" if ctrl_ok else "FAILS")
print(summary)
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-32s %-18s %s" % r for r in res) + "\n" + summary + "\n")
sys.exit(0 if (caught + equiv == len(M) and ctrl_ok) else 1)
