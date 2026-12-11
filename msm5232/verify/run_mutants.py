#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/msm5232.sv (asserted to match exactly once), built (one build at a
# time) for its configuration (a = 2 MHz / 1 uF; c = 2,000,003 Hz with different caps per group, for the per-voice
# constant and update-step paths) and run through: music, chaos, edge (30 k samples each) and env (500 k samples).
# CAUGHT = any run exits non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "msm5232.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("a", "attack_duty_bit1_kept", "k_sh  = ar_idx[v[2]][2] ? {ar_idx[v[2]][2], 1'b0, ar_idx[v[2]][0]} : ar_idx[v[2]];", "k_sh  = ar_idx[v[2]];"),
 ("a", "decay_r53_inverted", "k_res = dr_idx[v[2]][3] ? 2'd2 : 2'd1;", "k_res = dr_idx[v[2]][3] ? 2'd1 : 2'd2;"),
 ("a", "release_uses_r51", "        default: begin\n            k_res = 2'd1;", "        default: begin\n            k_res = 2'd0;"),
 ("a", "duty_shift_plus_one", "m_k   <= {k_base, 5'd0} >> k_sh;", "m_k   <= {k_base, 5'd0} >> (k_sh + 3'd1);"),
 ("a", "quotient_slice_off_by_one", "assign q_val       = m_p[FSH+5 +: XW];", "assign q_val       = m_p[FSH+4 +: XW];"),
 ("a", "counter_le0_as_lt0", "if (w_act && !q_minus_cnt[XW]) begin", "if (w_act && !q_minus_cnt[XW] && (q_minus_cnt != '0)) begin"),
 ("a", "division_divisor_halved", "dv_sh  <= SRSH32[XW-1:0];", "dv_sh  <= SRSH32[XW-1:0] >> 1;"),
 ("a", "attack_n_minus_one", "assign eg_up       = {1'b0, w_eg} + {{(17-NB){1'b0}}, dv_q} + 17'd1;", "assign eg_up       = {1'b0, w_eg} + {{(17-NB){1'b0}}, dv_q};"),
 ("a", "decay_n_minus_one", "assign eg_dn       = {1'b0, w_eg} - {{(17-NB){1'b0}}, dv_q} - 17'd1;", "assign eg_dn       = {1'b0, w_eg} - {{(17-NB){1'b0}}, dv_q};"),
 ("a", "counter_reload_minus_one", "if (dv_on) cnt_n <= SR32[CW-1:0] - dv_rem[CW-1:0];", "if (dv_on) cnt_n <= SR32[CW-1:0] - dv_rem[CW-1:0] - 1'b1;"),
 ("a", "attack_clamp_32767", "assign eg_att   = dv_on ? ((eg_up > 17'd32768) ? 17'd32768 : eg_up) : {1'b0, w_eg};", "assign eg_att   = dv_on ? ((eg_up > 17'd32767) ? 17'd32767 : eg_up) : {1'b0, w_eg};"),
 ("a", "vt_threshold_26213", "if (!arm[v[2]] && eg_att >= 17'd26214) sec_n <= 2'd1;", "if (!arm[v[2]] && eg_att >= 17'd26213) sec_n <= 2'd1;"),
 ("a", "vt_ignores_arm", "if (!arm[v[2]] && eg_att >= 17'd26214) sec_n <= 2'd1;", "if (eg_att >= 17'd26214) sec_n <= 2'd1;"),
 ("a", "decay_never_idle", "if (!w_act) sec_n <= 2'd3;", "if (!w_act) sec_n <= w_sec;"),
 ("a", "decay_no_zero_clamp", "else if (dv_on) eg_n <= eg_dn[16] ? 16'd0 : eg_dn[15:0];", "else if (dv_on) eg_n <= eg_dn[15:0];"),
 ("a", "keyoff_arm_swapped", "vwd[B_SEC +: 2] <= arm[v[2]] ? 2'd1 : 2'd2;   // key off", "vwd[B_SEC +: 2] <= arm[v[2]] ? 2'd2 : 2'd1;   // key off"),
 ("a", "noise_threshold_d7", "if (e_d >= 8'hD8)", "if (e_d >= 8'hD7)"),
 ("a", "noise_key_sets_pitch", "if (e_d >= 8'hD8) vwd[B_MOD] <= 1'b1;", "if (e_d >= 8'hD8) begin vwd[B_MOD] <= 1'b1; vwd[B_PIT +: 7] <= e_d[6:0]; end"),
 ("a", "rearm_from_release", "if (vr[B_SEC +: 2] == 2'd1) vwd[B_SEC +: 2] <= 2'd0;", "if (vr[B_SEC +: 2] == 2'd2) vwd[B_SEC +: 2] <= 2'd0;"),
 ("a", "rearm_only_3_voices", "if (wc_i == 2'd3) st <= S_EV;", "if (wc_i == 2'd2) st <= S_EV;"),
 ("a", "soft_reset_ignores_arm", "vwd[B_SEC +: 2] <= arm[v[2]] ? 2'd1 : 2'd2;\n            v     <= v + 3'd1;", "vwd[B_SEC +: 2] <= 2'd2;\n            v     <= v + 3'd1;"),
 ("a", "soft_reset_keeps_rng", "                noise_rng <= 17'd1;\n                noise_clk <= 4'd0;\n                ctl[0]", "                noise_clk <= 4'd0;\n                ctl[0]"),
 ("a", "tg_2ft_bit_wraps", "n2   = (n4  != 3'd0) ? n4  - 3'd1 : 3'd0;", "n2   = n4 - 3'd1;"),
 ("a", "tg_16ft_ignores_bit", "acc16 <= w_tgc[n16] ? w_tgt : 22'sd0;", "acc16 <= w_tgt;"),
 ("a", "tg_loop_lt0", "if (w_tgt <= 22'sd0) begin", "if (w_tgt < 22'sd0) begin"),
 ("a", "tg_2ft_no_final_subtract", "if (w_tgc[n2])  acc2  <= acc2  - w_tgt;", ""),
 ("a", "tg_period_not_halved", "tg_p = tg_pm[20:1];", "tg_p = tg_pm[19:0];"),
 ("a", "noise_mode_bit_order", "acc16 <= noise_clk[3] ? 22'sd65536 : 22'sd0;", "acc16 <= noise_clk[2] ? 22'sd65536 : 22'sd0;"),
 ("a", "output_shift_15", "assign om_sh    = om_p >>> 16;", "assign om_sh    = om_p >>> 15;"),
 ("a", "solo_shift_4", "assign sh16     = d16 >>> 5;", "assign sh16     = d16 >>> 4;"),
 ("a", "enable_bit_2ft_wrong", "g1_2  <= ctl[0][3] ? s2[0]  : 14'sd0;", "g1_2  <= ctl[0][2] ? s2[0]  : 14'sd0;"),
 ("a", "lfsr_tap_wrong", "(noise_rng[0] ? 17'h12000 : 17'h00000)", "(noise_rng[0] ? 17'h02000 : 17'h00000)"),
 ("a", "noise_clocks_every_step", "if (rng_n[16] != noise_rng[16]) noise_clk <= noise_clk + 4'd1;", "noise_clk <= noise_clk + 4'd1;"),
 ("a", "gate_ignores_control", "assign gate   = bus_ctl5 & bus_gf7;", "assign gate   = bus_gf7;"),
 ("a", "write_latches_first_clk", "        if (strobe) begin\n            a_l <= a;", "        if (strobe && !strobe_d) begin\n            a_l <= a;"),
 ("a", "tick_one_ce_early", "assign tick   = ce && (tick_cnt == 4'd15);", "assign tick   = ce && (tick_cnt == 4'd14);"),
 ("a", "attack_rate_wrong_group", "3'd1: ar_idx[1] <= e_d[2:0];", "3'd1: ar_idx[0] <= e_d[2:0];"),
 ("a", "decay_index_3_bits", "3'd2: dr_idx[0] <= e_d[3:0];", "3'd2: dr_idx[0] <= {1'b0, e_d[2:0]};"),
 ("a", "power_on_sect_attack", "vwd   <= {7'd0, 1'b0, 2'd2, 1'b0, 8'd0, 20'd0, 16'd0, {CW{1'b0}}};", "vwd   <= {7'd0, 1'b0, 2'd0, 1'b0, 8'd0, 20'd0, 16'd0, {CW{1'b0}}};"),
 ("c", "constants_ignore_voice", "assign kidx = {1'b0, v, 1'b0} + {2'b00, v} + {3'b000, k_res};", "assign kidx = {3'b000, k_res};"),
 ("c", "update_step_4096", "assign tg_pm    = rom_pc * US;", "assign tg_pm    = rom_pc * 4096;"),
]

TESTS = [("music", ["music", "30000", "71", "r14-30", "j"]), ("chaos", ["chaos", "30000", "72", "r14-30", "j"]),
         ("edge", ["edge", "30000", "73", "r14-20"]), ("env", ["env", "500000", "74", "r14-14"])]

def build(cfg, name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "msm5232.sv")
    open(f, "w").write(text)
    exe = os.path.join(d, "obj_" + cfg, "Vtb_top")
    r = subprocess.run(["make", "-C", verify, exe, "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-300:].replace("\n", " ")

def run_one(item):
    cfg, name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(cfg, name, text)
    if exe is None:
        return name, "BUILD-FAILED", log
    for tn, args in TESTS:
        r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=1800)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:130]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

for it in M:
    assert rtl.count(it[2]) == 1, "mutant %s: pattern matches %d times" % (it[1], rtl.count(it[2]))
items = [("a", "control_unmodified_a", None, None), ("c", "control_unmodified_c", None, None)] + M
res = []
for it in items:
    res.append(run_one(it))
    print("%-28s %-16s %s" % res[-1], flush=True)
caught = sum(1 for n, s, f in res[2:] if s.startswith("CAUGHT"))
ctrl_ok = res[0][1] == "SURVIVED" and res[1][1] == "SURVIVED"
summary = "mutants caught: %d / %d; controls %s" % (caught, len(M), "pass" if ctrl_ok else "FAIL")
print(summary)
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-28s %-16s %s" % r for r in res) + "\n" + summary + "\n")
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
