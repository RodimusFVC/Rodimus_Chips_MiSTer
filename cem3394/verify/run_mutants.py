#!/usr/bin/env python3
"""Mutation controls: single-bug copies of rtl/cem3394.sv / rtl/cem3394_gen.sv (written under OUT, never in the repo)
must all be caught by the lockstep bench. One Verilator build + run at a time.
usage: python3 -B -I run_mutants.py [name ...]    (OUT overridable by env CEM_OUT)"""
import os, subprocess, sys, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
RTLD = os.path.join(HERE, "..", "rtl")
TB = os.path.join(HERE, "tb_cem3394.cpp")
OUT = os.environ.get("CEM_OUT", "/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/cem3394") + "/mutants"

TOP, GEN = "cem3394.sv", "cem3394_gen.sv"
# (name, file, old, new) -- each `old` must occur exactly once in its file
M = [
 ("alu_sel_polarity",   TOP, "alu = opC[35] ? opA : opB;", "alu = opC[35] ? opB : opA;"),
 ("alu_clt_unsigned",   TOP, "wire        a_lt_b = $signed(opA) < $signed(opB);", "wire        a_lt_b = opA < opB;"),
 ("alu_abs_polarity",   TOP, "alu = opA[35] ? neg_a : opA;", "alu = opA[35] ? opA : neg_a;"),
 ("alu_w32_dropped",    TOP, "4'd3:    alu = w32_3 ? {4'd0, sum_ab[31:0]} : sum_ab;", "4'd3:    alu = sum_ab;"),
 ("alu_asr_none",       TOP, "{opA[35], opA[35:1]} : opA;", "opA : opA;"),
 ("mac_bmask_off",      TOP, "wire        b_mask_en = (op2 == 4'd2) && (bm2 != 6'd0);", "wire        b_mask_en = 1'b0 && (bm2 != 6'd0) && (op2 == 4'd2);"),
 ("mac_no_accumulate",  TOP, "((op4 == 4'd2) ? c4 : 36'd0)", "36'd0"),
 ("mul_unsigned",       TOP, "prod <= 68'($signed(opA) * $signed(opB));", "prod <= 68'(opA * opB);"),
 ("tabd_not_selected",  TOP, "(op4 == 4'd12 || op4 == 4'd13) ? trq", "(op4 == 4'd12) ? trq"),
 ("noise_slice_shift",  TOP, "{ld_v[2:0], 3'd0}", "{ld_v[2:0], 3'd1}"),
 ("noise_no_signext",   TOP, "{{25{nse11[10]}}, nse11}", "{25'd0, nse11}"),
 ("xorshift_const",     TOP, "xs ^ (xs << 13)", "xs ^ (xs << 12)"),
 ("ext_scale",          TOP, "{{5{ext_l[15]}}, ext_l, 15'd0}", "{{4{ext_l[15]}}, ext_l, 16'd0}"),
 ("fifo_field_order",   TOP, "job_r <= fhead_w[14:12];", "job_r <= fhead_w[13:11];"),
 ("fifo_full_pop_push", TOP, "!(fcnt == 6'd32 && !pop)", "!(fcnt == 6'd32)"),
 ("ovf_ignores_pop",    TOP, "(fcnt == 6'd32) && !pop) ovf <= 1'b1;", "(fcnt == 6'd32)) ovf <= 1'b1;"),
 ("init_code",          TOP, "job_r <= init_n[2:0]; job_code <= 12'd2048;", "job_r <= init_n[2:0]; job_code <= 12'd2047;"),
 ("cal_ignores_fifo",   TOP, "cal_pend && fifo_empty_pre && !init_active;", "cal_pend && !init_active;"),
 ("cal_restart_wins",   TOP, "else if (cal_restart) cal_pend <= 1'b1;", "if (cal_restart) cal_pend <= 1'b1;"),
 ("cal_active_always",  TOP, "cal_active <= (cal_max != 36'd0);", "cal_active <= 1'b1;"),
 ("nco_tick_unreg",     TOP, "cal_tick <= nco_sum[NCO_BITS];", "cal_tick <= nco_sum[NCO_BITS-1];"),
 ("mono_sat_dropped",   TOP, "(msh > 40'sd32767) ? 16'h7FFF", "(msh > 40'sd32767) ? msh[15:0]"),
 ("voice_out_shift",    TOP, "rA40 >>> 15", "rA40 >>> 14"),
 ("drain_short",        TOP, "st <= ST_DRAIN; dr <= 3'd5;", "st <= ST_DRAIN; dr <= 3'd4;"),
 ("slot_count",         TOP, "localparam P = 6;", "localparam P = 5;"),
 ("ctrl_always",        TOP, "if (!in_ctrl && job_valid) begin", "if (!in_ctrl) begin"),
 ("out_wait_skipped",   TOP, "if (oc == 5'(2 * VOICES - 1)) st <= ST_WAIT;", "if (oc == 5'(2 * VOICES - 1)) st <= ST_COMMIT;"),
 ("out_reg_swap",       TOP, "(oc[0] ? 7'd41 : 7'd12)", "(oc[0] ? 7'd12 : 7'd41)"),
 ("clear_value",        TOP, "we = 1'b1; wa = cyc[9:0]; wd = 36'd0;", "we = 1'b1; wa = cyc[9:0]; wd = 36'd1;"),
 ("load_code_missing",  TOP, ": {24'd0, job_code};", ": 36'd2048;"),
 ("pop_before_init",    TOP, "wire        pop        = t_start && !init_active && !fifo_empty_pre;", "wire        pop        = t_start && !fifo_empty_pre;"),
 ("gen_tab_no_clamp",   GEN, "else if (qs[39])         idx = 0;", "else if (qs[39])         idx = nm1;"),
 ("gen_tab_bias",       GEN, "{6'd0, tb, 30'd0}", "{6'd0, 4'd0, 30'd0}"),
 ("gen_shift_mux",      GEN, "3'd2: shq = prod[58:23];", "3'd2: shq = prod[57:22];"),
 ("gen_const_bit",      GEN, "7'd1: kconst = 36'h040000000;", "7'd1: kconst = 36'h040000001;"),
 ("gen_rom_bit",        GEN, "tmem[100] = 36'h", "tmem[100] = 36'h000000001 ^ 36'h"),
 ("gen_entry",          GEN, "3'd4: entry_pc = 8'd161;", "3'd4: entry_pc = 8'd162;"),
]

def build_run(m):
    name, fn, old, new = m
    src = open(os.path.join(RTLD, fn)).read()
    if src.count(old) != 1:
        return name, "BAD-MUTANT (pattern count %d)" % src.count(old)
    d = os.path.join(OUT, name)
    os.makedirs(d, exist_ok=True)
    files = []
    for f in (TOP, GEN):
        t = open(os.path.join(RTLD, f)).read()
        if f == fn:
            t = t.replace(old, new)
        p = os.path.join(d, f)
        open(p, "w").write(t)
        files.append(p)
    cmd = ["verilator", "--cc", "--exe", "--build", "-j", "1", "-O1", "-Wno-fatal", "-public-flat-rw", "--top-module", "cem3394",
           "-GVOICES=6", "-CFLAGS", "-std=c++17 -O1 -I%s -DVOICES=6" % HERE, "-Mdir", d + "/obj"] + files + [TB]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        return name, "BUILD-FAIL " + r.stderr[-300:]
    r = subprocess.run([d + "/obj/Vcem3394", "all", "--seeds", "1", "--clocks", "3000000"], capture_output=True, text=True, timeout=900)
    first = next((l for l in r.stdout.splitlines() if l.startswith("DIVERGENCE")), "")
    shutil.rmtree(d + "/obj", ignore_errors=True)
    return name, ("CAUGHT  " + first[:110]) if r.returncode else "SURVIVED"

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    sel = sys.argv[1:]
    todo = [m for m in M if not sel or m[0] in sel]
    bad = 0
    for m in todo:
        name, res = build_run(m)
        print("%-20s %s" % (name, res), flush=True)
        if not res.startswith("CAUGHT"):
            bad += 1
    print("%d mutants, %d caught, %d NOT caught" % (len(todo), len(todo) - bad, bad))
    sys.exit(1 if bad else 0)
