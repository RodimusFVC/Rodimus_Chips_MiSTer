#!/usr/bin/env python3
# Copyright (C) 2026 Rodimus
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in one RTL file (asserted to match exactly once): the OPNA paths of
# ../ym2203sv/rtl/ym2203sv.sv (ym2203sv_core), the rhythm unit, the ADPCM-B unit, the top. Each is built (one build at
# a time, reference objects shared) and run through every stimulus mode (20 k ticks; quiet 100 k) at clk / ce 6-16 with
# jitter. CAUGHT = any run exits 1. The unmodified control must pass the same runs. Adapted from ym2203sv's (ours).
import os, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
verify = os.path.join(chip, "verify")
C, A, B, T = "ym2203sv.sv", "ym2608sv_adpcma.sv", "ym2608sv_adpcmb.sv", "ym2608sv.sv"
FILES = [C, A, B, T]
PATH = {C: os.path.join(chip, "..", "ym2203sv", "rtl", C), A: os.path.join(chip, "rtl", A),
        B: os.path.join(chip, "rtl", B), T: os.path.join(chip, "rtl", T)}
src = {f: open(PATH[f]).read() for f in FILES}

M = [
 # ---- ym2203sv_core, OPNA paths: bus side, status / IRQ
 (C, "no_ignored_writes", "assign ev_dv = ev_dw & ((OA == 0) | (a1_h == addr8));", "assign ev_dv = ev_dw;"),
 (C, "queue_110", "(ev_d1 & (addr > 8'h10)));", "(ev_d1 & (addr > 8'h0f)));"),
 (C, "prescale_from_port2", "if (ev_aw && !a1_h) begin", "if (ev_aw) begin"),
 (C, "fm6_kept_by_reset", "fm6_w = ev_rs ? 1'b0 : irqen[7];", "fm6_w = irqen[7];"),
 (C, "irq_mask_29_no_flag", "n_imask = d_h[4:0] & ~n_fctl;", "n_imask = d_h[4:0];"),
 (C, "irq_mask_110_no_flag", "n_imask = n_irqen[4:0] & ~d_h[4:0];", "n_imask = n_irqen[4:0];"),
 (C, "status_read_s2_unmasked", "n_s2 = x_bst[0] & ~n_fctl[2];", "n_s2 = x_bst[0];"),
 (C, "status_read_keeps_a", "n_fa = n_fa & ~n_fctl[0];", "n_fa = n_fa;"),
 (C, "reset_flag_control", "n_fctl  = 5'h1c;", "n_fctl  = 5'h0c;"),
 (C, "status_hi_eos_brdy_swap", "x_bst[1] & ~fctl[3], x_bst[0] & ~fctl[2]", "x_bst[0] & ~fctl[3], x_bst[1] & ~fctl[2]"),
 (C, "id_value", "(addr == 8'hff) ? 8'h01 : 8'h00;", "(addr == 8'hff) ? 8'h02 : 8'h00;"),
 (C, "port3_read_any_address", "default: dout_a = (addr[7:4] == 4'd0) ? x_bdo : 8'h00;", "default: dout_a = x_bdo;"),
 (C, "irq_unmasked", "~|(imask & {1'b0, s3, s2, fb, fa})", "~|({1'b0, s3, s2, fb, fa})"),
 (C, "flag_reset_without_bit7", "assign x_bfl = ev_d1 & (addr == 8'h10) & d_h[7];", "assign x_bfl = ev_d1 & (addr == 8'h10);"),
 (C, "port2_read_as_port3", "assign x_brd = ev_rd & ra1_h & ra0_h & (addr[7:4] == 4'd0);", "assign x_brd = ev_rd & ra1_h & (addr[7:4] == 4'd0);"),
 (C, "reset_irq_enable", "n_irqen = 8'h1f;", "n_irqen = irqen;"),
 (C, "upper_timer_units", "ta_x  = {ta_c, 1'b0};", "ta_x  = {1'b0, ta_c};"),
 (C, "tick_23", "localparam logic [4:0] CEM = (OA != 0) ? 5'd23 : 5'd11;", "localparam logic [4:0] CEM = (OA != 0) ? 5'd22 : 5'd11;"),
 # ---- sequencer: banks, key on, frequencies, channels
 (C, "upper_low_registers_live", "assign bk_a  = (bk_b && qhead[15:12] < 4'd3) ? 8'h21 : qhead[15:8];", "assign bk_a  = qhead[15:8];"),
 (C, "rhythm_from_upper_bank", "assign xa_w  = (OA != 0) & qhead[23] & ~qhead[25] & (qhead[15:12] == 4'd1);", "assign xa_w  = (OA != 0) & qhead[23] & (qhead[15:12] == 4'd1);"),
 (C, "channel6_special_mode", "if (op_rb)                                   // OPNA", "if (1'b0)                                   // OPNA"),
 (C, "channel_order", "ci3     = ((OA != 0) && c3[1:0] == 2'd2) ? 3'd4 : c3 + 3'd1;", "ci3     = ((OA != 0) && c3[1:0] == 2'd2) ? 3'd5 : c3 + 3'd1;"),
 (C, "keyon_upper_bank_bit5", "ko5b = {(OA != 0) & bk_d[2], 2'b10, bk_d[1:0]};", "ko5b = {1'b0, 2'b10, bk_d[1:0]};"),
 (C, "b4_pms_lost", "b4r[b0i] <= {bk_d[7:4], bk_d[2:0]};", "b4r[b0i] <= {bk_d[7:4], 3'd0};"),
 (C, "lfo_register_23", "if ((OA != 0) && bk_a == 8'h22) begin", "if ((OA != 0) && bk_a == 8'h23) begin"),
 (C, "reset_keeps_b4", "                            b4r[i] <= 7'h60;", "                            b4r[i] <= b4r[i];"),
 (C, "reset_keeps_lfo", "                        lfo_en   <= 1'b0;\n                        lfo_rt   <= 3'd0;", "                        lfo_rt   <= 3'd0;"),
 # ---- LFO, PM, AM
 (C, "pm_table_row3", "3'd3:    row = 64'h1212171772727777;", "3'd3:    row = 64'h1212171772727277;"),
 (C, "pm_x4_at_7", "pma10  = (qb4[2:0] == 3'd7) ? {pma8, 2'b00}", "pma10  = (qb4[2:0] == 3'd7) ? {1'b0, pma8, 1'b0}"),
 (C, "pm_sign", "fn12   = lpm[3] ? ({fq_q[10:0], 1'b0} - {4'd0, pmadj}) : ({fq_q[10:0], 1'b0} + {4'd0, pmadj});",
                "fn12   = lpm[3] ? ({fq_q[10:0], 1'b0} + {4'd0, pmadj}) : ({fq_q[10:0], 1'b0} - {4'd0, pmadj});"),
 (C, "pm_no_reflection", "lpv = lc1[12:10] ^ {3{lc1[13]}};", "lpv = lc1[12:10];"),
 (C, "lfo_step_101", "lc1 = {lcnt[14:8], 8'h00} + 15'h0102;", "lc1 = {lcnt[14:8], 8'h00} + 15'h0101;"),
 (C, "lfo_compare_gt", "if (lcnt[7:0] >= lfo_max(lfo_rt))", "if (lcnt[7:0] > lfo_max(lfo_rt))"),
 (C, "lfo_rate5", "3'd5:    lfo_max = 8'd45;", "3'd5:    lfo_max = 8'd46;"),
 (C, "am_not_inverted", "lam  <= lc1[13:8] ^ {6{~lc1[14]}};", "lam  <= lc1[13:8];"),
 (C, "am_off_value", "lam  <= 6'h3f;", "lam  <= 6'h00;"),
 (C, "ams1_shift", "2'd1:    am7 = {3'd0, lam[5:2]};", "2'd1:    am7 = {2'd0, lam[5:1]};"),
 (C, "am_without_enable", "op_am = ((OA != 0) && w_ame) ? {3'd0, am7} : 10'd0;", "op_am = (OA != 0) ? {3'd0, am7} : 10'd0;"),
 (C, "am_enable_bit", "w_ame   <= ra_q[3][7];", "w_ame   <= ra_q[3][6];"),
 # ---- output
 (C, "op4_not_halved", "csum_a = {{3{o4[13]}}, o4[13:1]};", "csum_a = {{2{o4[13]}}, o4};"),
 (C, "three_channel_mode_ignored", "if ((OA != 0) && !t_fm6 && ch_cur[CW-1])", "if ((OA != 0) && t_fm6 && ch_cur[CW-1])"),
 (C, "pan_left_bit", "acc   <= (chact && qb4[6])", "acc   <= (chact && qb4[5])"),
 (C, "clamp_sign", "sat_l = sum_l[20] ? 16'sh8000 : 16'sh7fff;", "sat_l = sum_l[20] ? 16'sh7fff : 16'sh8000;"),
 (C, "ssg_mix_div9", "mprod  = {tsum, 1'b0} * 19'd466034;", "mprod  = {tsum, 1'b0} * 19'd466033;"),
 # ---- rhythm unit
 (A, "start_2", "3'd2:    a_start = 14'h0440;", "3'd2:    a_start = 14'h0441;"),
 (A, "end_4", "3'd4:    a_end1 = 14'h1f80;", "3'd4:    a_end1 = 14'h1f7f;"),
 (A, "step_20", "6'd20: a_step = 11'd107;", "6'd20: a_step = 11'd108;"),
 (A, "index_inc_5", "3'd5:    idx7 = {1'b0, q_idx} + 7'd5;", "3'd5:    idx7 = {1'b0, q_idx} + 7'd4;"),
 (A, "index_max_47", "else if (idx7 > 7'd48)\n            n_idx = 6'd48;", "else if (idx7 > 7'd48)\n            n_idx = 6'd47;"),
 (A, "delta_sign", "n_acc = dat[3] ? q_acc - m15[14:3] : q_acc + m15[14:3];", "n_acc = dat[3] ? q_acc + m15[14:3] : q_acc - m15[14:3];"),
 (A, "delta_no_half_step", "+ (dat[0] ? {3'b000, stp, 1'b0} : 15'd0) + {4'd0, stp};", "+ (dat[0] ? {3'b000, stp, 1'b0} : 15'd0);"),
 (A, "ch45_every_cycle", "cmask <= (x_atk ? x_egc[2] : tk_egc[2]) ? 6'h0f : 6'h3f;", "cmask <= 6'h3f;"),
 (A, "clock_every_sample", "cken  <= x_atk ? (x_egc[1:0] == 2'd0) : (tk_egc[1:0] == 2'd0);", "cken  <= 1'b1;"),
 (A, "level_not_inverted", "vol  = {2'b00, ~plc[4:0]} + {1'b0, ~tl};", "vol  = {2'b00, plc[4:0]} + {1'b0, ~tl};"),
 (A, "silent_64", "v16  = (vol >= 7'd63) ? 16'sd0 : {p20s[15:2], 2'b00};", "v16  = (vol >= 7'd64) ? 16'sd0 : {p20s[15:2], 2'b00};"),
 (A, "no_and_3", "v16  = (vol >= 7'd63) ? 16'sd0 : {p20s[15:2], 2'b00};", "v16  = (vol >= 7'd63) ? 16'sd0 : p20s[15:0];"),
 (A, "shift_4", "p20s = p20 >>> ({1'b0, vol[5:3]} + 4'd5);", "p20s = p20 >>> ({1'b0, vol[5:3]} + 4'd4);"),
 (A, "reset_pan", "                        pl[i] <= 7'h7f;", "                        pl[i] <= 7'h3f;"),
 (A, "stopped_keeps_acc", "if (!play[c])\n            n_acc = 12'd0;", "if (1'b0)\n            n_acc = 12'd0;"),
 (A, "address_step_2", "n_cur = q_cur + 14'd1;", "n_cur = q_cur + 14'd2;"),
 (A, "rom_address_plus1", "ra_addr <= q_cur[12:0];", "ra_addr <= q_cur[12:0] + 13'd1;"),
 (A, "dump_ignored", "play <= play_b & ~kon_m;", "play <= play_b;"),
 (A, "pan_swapped", "pl[x_areg[2:0]] <= {x_adat[7:6], x_adat[4:0]};", "pl[x_areg[2:0]] <= {x_adat[6], x_adat[7], x_adat[4:0]};"),
 (A, "tl_5bit", "tl <= x_adat[5:0];", "tl <= {1'b0, x_adat[4:0]};"),
 (A, "sum_left_by_right", "if (plc[6])\n                sum_l", "if (plc[5])\n                sum_l"),
 # ---- ADPCM-B unit
 (B, "start_high_to_low", "4'h3: v_start[15:8] = edat;", "4'h3: v_start[7:0] = edat;"),
 (B, "reset_limit_0", "v_lim = 16'hffff;", "v_lim = 16'h0000;"),
 (B, "reset_flag_no_eos", "if (v_iplay)\n                        v_eos = 1'b1;", "if (1'b0)\n                        v_eos = 1'b1;"),
 (B, "exec_step_128", "v_stp  = 15'd127;", "v_stp  = 15'd128;"),
 (B, "cpu_write_brdy_ext", "if (!v_r0[6] && !v_r0[5])\n                        v_brdy = 1'b0;", "if (!v_r0[6])\n                        v_brdy = 1'b0;"),
 (B, "read_without_external", "if (ereg == 4'h8 && !v_r0[7] && !v_r0[6] && v_r0[5])", "if (ereg == 4'h8 && !v_r0[7] && !v_r0[6])"),
 (B, "flag_keeps_playing", "v_eos  = 1'b0;\n            v_play = 1'b0;", "v_eos  = 1'b0;"),
 (B, "idle_keeps_prev", "v_prev  = v_out;\n                v_pos   = 16'd0;", "v_pos   = 16'd0;"),
 (B, "position_plus1", "p17   = {1'b0, v_pos} + {1'b0, v_dn};", "p17   = {1'b0, v_pos} + {1'b0, v_dn} + 17'd1;"),
 (B, "scale_6", "3'd6:    scl = 8'd128;", "3'd6:    scl = 8'd127;"),
 (B, "step_max", "v_stp = 15'd24576;", "v_stp = 15'd24575;"),
 (B, "step_min", "if (s17 < 17'd127)\n                            v_stp = 15'd127;", "if (s17 < 17'd127)\n                            v_stp = 15'd126;"),
 (B, "acc_clamp", "v_acc = 16'sh7fff;", "v_acc = 16'sh7ffe;"),
 (B, "repeat_ignored", "if (!v_r0[4])\n                                v_iplay = 1'b0;", "if (1'b1)\n                                v_iplay = 1'b0;"),
 (B, "refill_at_2", "if (v_iplay && v_nib < 4'd3) begin", "if (v_iplay && v_nib < 4'd2) begin"),
 (B, "read_nib_no_saturation", "v_nib  = (v_nib > 4'd2) ? v_nib - 4'd2 : 4'd0;", "v_nib  = v_nib - 4'd2;"),
 (B, "memread_repeat_latch", "v_cur   = sh5 ? {3'd0, v_start, 5'd0} : {6'd0, v_start, 2'b00};", "v_cur   = lat_a;"),
 (B, "latch_ignores_external", "lat_a = !v_r0[5] ? 24'd0 : sh5 ?", "lat_a = sh5 ?"),
 (B, "unit_dram8_as_4", "sh5   = v_r1[0] | v_r1[1];", "sh5   = v_r1[0];"),
 (B, "limit_no_wrap", "\n                v_cur = 24'd0;", "\n                v_cur = v_cur + 24'd1;"),
 (B, "unit_end_any_byte", "if (sh5 ? (v_cur[4:0] == 5'h1f) : (v_cur[1:0] == 2'h3)) begin", "if (v_cur[1:0] == 2'h3) begin"),
 (B, "end_slot_2", "v_rpn = v_rpn - 4'sd3;", "v_rpn = v_rpn - 4'sd2;"),
 (B, "end_no_repeat_latch", "if (v_r0[4])\n                    v_cur = lat_a;", "if (1'b0)\n                    v_cur = lat_a;"),
 (B, "record_no_suppress", "v_sup = 1'b1;", "v_sup = 1'b0;"),
 (B, "landing_slot", "v_rpn  = {1'b0, v_nib[2:0]};", "v_rpn  = {1'b0, v_nib[2:0] + 3'd1};"),
 (B, "landing_no_cpudata", "if (rcpd)\n            v_cpd = mb_rdata;", "if (1'b0)\n            v_cpd = mb_rdata;"),
 (B, "landing_not_cancelled", "if (!rcan)\n            v_buf = v_buf | land_b;", "if (1'b1)\n            v_buf = v_buf | land_b;"),
 (B, "read_pad_nib1", "rdv = {buff[31:28], cpd[7:4]};", "rdv = buff[31:24];"),
 (B, "read_while_record", "bdo = (x_reg == 4'h8 && !r0[7] && !r0[6] && r0[5])", "bdo = (x_reg == 4'h8 && !r0[7] && r0[5])"),
 (B, "interp_from_out", "o_r  <= sn_prev + mul_p[31:16];", "o_r  <= sn_out + mul_p[31:16];"),
 (B, "level_shift_8", "f_in   = {mul_p[24:9], sn_pl, sn_pr};", "f_in   = {mul_p[23:8], sn_pl, sn_pr};"),
 (B, "pan_l_bit", "sn_pl   <= v_r1[7];", "sn_pl   <= v_r1[6];"),
 (B, "cpu_feed_always", "if (!v_brdy) begin", "if (1'b1) begin"),
 (B, "reset_brdy_0", "v_eos = 1'b0; v_brdy = 1'b1; v_play = 1'b0;", "v_eos = 1'b0; v_brdy = 1'b0; v_play = 1'b0;"),
 (B, "suppress_buffer", "            v_buf   = {8'd0, edat, 16'd0};\n            v_nib   = 4'd4;", "            v_buf   = {16'd0, edat, 8'd0};\n            v_nib   = 4'd4;"),
 # ---- top
 (T, "adpcmb_left_by_right", "assign x_l   = a_l + (f_pl ?", "assign x_l   = a_l + (f_pr ?"),
 (T, "adpcmb_fifo_not_waited", "assign x_ok  = a_done & f_ne;", "assign x_ok  = a_done;"),
]

TESTS = [(m, [m, "20000", "91", "r6-16", "j", "m8", "a4"]) for m in ("music", "chaos", "timers", "ssg", "adpcmb", "lfo")] + \
        [("rhythm", ["rhythm", "150000", "94", "r6-8", "m4", "a4"])] + \
        [("edge", ["edge", "20000", "92", "r6-12", "j", "m2", "a2"]), ("quiet", ["quiet", "100000", "93", "r6-8", "m4", "a4"])]

def build(name, f, text):
    d = os.path.join(out, "mut", name)
    rd = os.path.join(d, "rtl")
    od = os.path.join(d, "opn")
    os.makedirs(rd, exist_ok=True)
    os.makedirs(od, exist_ok=True)
    for g in FILES:
        open(os.path.join(od if g == C else rd, g), "w").write(text if g == f else src[g])
    open(os.path.join(od, "ym2203sv_tables.sv"), "w").write(open(os.path.join(chip, "..", "ym2203sv", "rtl", "ym2203sv_tables.sv")).read())
    exe = os.path.join(d, "obj", "Vtb_top")
    if os.path.exists(exe):
        os.remove(exe)
    r = subprocess.run(["make", "-C", verify, "build", "RTLDIR=" + rd, "OPND=" + od, "OUT=" + d, "REFOUT=" + os.path.join(out, "ref")],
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
        try:
            r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=900)
        except subprocess.TimeoutExpired:
            return name, "CAUGHT(%s)" % tn, "timeout (hang)"
        if r.returncode == 1:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:140]
            return name, "CAUGHT(%s)" % tn, first
        if r.returncode == 3:
            return name, "CAUGHT(%s)" % tn, (r.stdout + r.stderr).strip()[-140:]
        if r.returncode != 0:
            return name, "BENCH-EXIT-%d(%s)" % (r.returncode, tn), (r.stdout + r.stderr).strip()[-140:]
    return name, "SURVIVED", ""

for it in M:
    assert src[it[0]].count(it[2]) == 1, "mutant %s: pattern matches %d times" % (it[1], src[it[0]].count(it[2]))
if "--check" in sys.argv:
    print("patterns ok: %d" % len(M)); sys.exit(0)
ONLY = os.environ.get("YM_MUT_ONLY")
items = [(C, "control_unmodified", None, None)] + [m for m in M if not ONLY or m[1] in ONLY.split(",")]
res = []
for it in items:
    res.append(run_one(it))
    print("%-32s %-18s %s" % res[-1], flush=True)
EQUIV = {"fm6_kept_by_reset", "adpcmb_fifo_not_waited"}   # proven equivalent: see STATUS.md
caught = sum(1 for n, s, f in res[1:] if s.startswith("CAUGHT"))
if ONLY:
    print("subset run: %d caught of %d" % (caught, len(res) - 1)); sys.exit(0)
equiv = sum(1 for n, s, f in res[1:] if n in EQUIV and s == "SURVIVED")
ctrl_ok = res[0][1] == "SURVIVED"
summary = "mutants caught: %d / %d (+ %d proven equivalent survivors); control %s" % (caught, len(M) - equiv, equiv, "passes" if ctrl_ok else "FAILS")
print(summary)
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-32s %-18s %s" % r for r in res) + "\n" + summary + "\n")
sys.exit(0 if (caught + equiv == len(M) and ctrl_ok) else 1)
