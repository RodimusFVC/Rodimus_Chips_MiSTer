#!/usr/bin/env python3
"""run_mutants.py <chip dir> <out dir>: single-point bugs in rtl/ay8910sv.sv; every one must be caught by the lockstep.
Each mutant is one exact text replacement (it must match once). Each is built into <out>/mut/<name> and run on a dense
random run, then the directed suite (stop at the first mismatch). The unmodified RTL (control) must pass the same runs."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "ay8910sv.sv")).read()
V = os.path.join(chip, "verify")
VROOT = "/usr/local/share/verilator"

M = [
 ("tone_p0_as_2",     "dsor[c]  <= (tper[c] == 12'd0) ? 12'd1 : tper[c];", "dsor[c]  <= (tper[c] == 12'd0) ? 12'd2 : tper[c];"),
 ("tone_cmp_gt",      "dg2[c]    = dt2[c] >= {1'b0, dsor[c]};", "dg2[c]    = dt2[c] > {1'b0, dsor[c]};"),
 ("tone_parity",      "tout_n[c] = tout[c] ^ dg2[c];", "tout_n[c] = tout[c] ^ (dg2[c] | dg1[c]);"),
 ("noise_cmp_gt",     "wire         nhit   = ncnt1 >= {1'b0, r[6][4:0]};", "wire         nhit   = ncnt1 > {1'b0, r[6][4:0]};"),
 ("lfsr_tap2",        "rng <= {rng[0] ^ rng[3], rng[16:1]};", "rng <= {rng[0] ^ rng[2], rng[16:1]};"),
 ("noise_prescale",   "wire         nshift = nhit && npre;", "wire         nshift = nhit && !npre;"),
 ("noise_sample_bit", "wire         nbit_n = nshift ? rng[1] : rng[0];", "wire         nbit_n = rng[0];"),
 ("env_ay_no_x2",     "wire  [16:0] eper   = ysel ? {1'b0, r[12], r[11]} : {r[12], r[11], 1'b0};", "wire  [16:0] eper   = {1'b0, r[12], r[11]};"),
 ("env_cmp_gt",       "wire         estepd = !eholding && (ecnt1 >= {1'b0, eper});", "wire         estepd = !eholding && (ecnt1 > {1'b0, eper});"),
 ("env_shape_rstcnt", "        if (tick && !eholding) ecnt <= estepd ? 17'd0 : ecnt1[16:0];", "        if (wr_shape) ecnt <= 17'd0; else if (tick && !eholding) ecnt <= estepd ? 17'd0 : ecnt1[16:0];"),
 ("env_hold_noalt",   "            if (ealt) eatt_n = ~eatt;\n            eholding_n = 1'b1;", "            eholding_n = 1'b1;"),
 ("env_cont_noalt",   "            if (ealt) eatt_n = ~eatt;\n            estep_n    = emask;", "            estep_n    = emask;"),
 ("shape_alt_c0",     "ealt     <= din_q[3] ? din_q[1] : din_q[2];", "ealt     <= din_q[3] ? din_q[1] : 1'b0;"),
 ("shape_hold_c0",    "ehold    <= din_q[3] ? din_q[0] : 1'b1;", "ehold    <= din_q[0];"),
 ("env_rst_step0",    "        ecnt     <= 17'd0;\n        estep    <= emask;", "        ecnt     <= 17'd0;\n        estep    <= 5'd0;"),
 ("ym_env_16",        "wire [4:0] emask  = ysel ? 5'h1F : 5'h0F;", "wire [4:0] emask  = 5'h0F;"),
 ("sample_env_pre",   "        s_env  <= evol_n;", "        s_env  <= estep ^ (eatt ? emask : 5'd0);"),
 ("mask_vol_3f",      "        4'd6, 4'd8, 4'd9, 4'd10: return 8'h1F;", "        4'd6, 4'd8, 4'd9, 4'd10: return 8'h3F;"),
 ("addr_nibble_3bit", "            active <= (din_q[7:4] == 4'd0);", "            active <= (din_q[7:5] == 3'd0);"),
 ("inactive_dout_00", "    if (!active)                     dout = 8'hFF;", "    if (!active)                     dout = 8'h00;"),
 ("no_pins_store",    "        if (do_read && latch == 4'd14 && PINS_A) r[14] <= pa_q;\n", ""),
 ("dir_in_sends_reg", "            pa_out <= din_q[6] ? r[14] : 8'hFF;", "            pa_out <= r[14];"),
 ("wr_while_input",   "        if (latch == 4'd14 && r[7][6] && HAS_A) begin", "        if (latch == 4'd14 && HAS_A) begin"),
 ("rst_clears_r14",   "        for (int i = 0; i < 14; i++) r[i] <= 8'h00;", "        for (int i = 0; i < 16; i++) r[i] <= 8'h00;"),
 ("mix_noise_term",   "        ven_n[c]  = (tout_n[c] | s_mix[c]) & (s_nbit | s_mix[3 + c]);", "        ven_n[c]  = (tout_n[c] | s_mix[c]) & (s_nbit | s_mix[c]);"),
 ("bar_not_latch",    "        3'b001, 3'b100, 3'b111: op_now = 2'd1;", "        3'b001, 3'b111: op_now = 2'd1;"),
 ("ay8913_bc2",       "wire        b2 = (TYPE == 2) ? 1'b1 : bc2;", "wire        b2 = bc2;"),
 ("t3d_code16",       "code[c] = (ch_idx[c] == 5'd0 && ch_env[c]) ? 5'd16 : ch_idx[c];", "code[c] = ch_idx[c];"),
 ("tab_ch1_env",      "assign tv0[1] = ch_env[1] ? ENV_T[{2'd1, ch_idx[1], 4'd0} +: 16]", "assign tv0[1] = ch_env[1] ? ENV_T[{2'd0, ch_idx[1], 4'd0} +: 16]"),
 ("sel_ignored",      "wire tick = !rst && cen && (presc[2:0] == 3'd7) && (sel || presc[3]);", "wire tick = !rst && cen && (presc[2:0] == 3'd7);"),
 ("rst_port_strobe",  "        if (!rst_q) begin                           // reset sets both ports to input\n            ioa_wr <= HAS_A;", "        if (!rst_q) begin                           // reset sets both ports to input\n            ioa_wr <= 1'b0;"),
 # TYPE 4 (run-time AY-3-8910 / YM2149 select)
 ("t4_ym_live",       "        assign ysel = rst ? ym : ym_q;", "        assign ysel = ym;"),
 ("t4_latch_always",  "        always_ff @(posedge clk) if (rst) ym_q <= ym;", "        always_ff @(posedge clk) ym_q <= ym;"),
 ("t4_rst_uses_old",  "        assign ysel = rst ? ym : ym_q;", "        assign ysel = ym_q;"),
 ("t4_inverted",      "        assign ysel = rst ? ym : ym_q;", "        assign ysel = rst ? ym : !ym_q;"),
 ("t4_mask_never",    "wire       masked = !ysel && (TYPE == 0 || DYN);", "wire       masked = !ysel && (TYPE == 0);"),
 ("t4_mask_always",   "wire       masked = !ysel && (TYPE == 0 || DYN);", "wire       masked = (TYPE == 0 && !ysel) || DYN;"),
 ("t4_eper_fixed",    "wire  [16:0] eper   = ysel ? {1'b0, r[12], r[11]} : {r[12], r[11], 1'b0};", "wire  [16:0] eper   = IS_YM ? {1'b0, r[12], r[11]} : {r[12], r[11], 1'b0};"),
 ("t4_emask_fixed",   "wire [4:0] emask  = ysel ? 5'h1F : 5'h0F;", "wire [4:0] emask  = IS_YM ? 5'h1F : 5'h0F;"),
 ("t4_tab_ay_only",   "        assign tv = ysel ? tv1 : tv0;", "        assign tv = tv0;"),
 ("t4_tab_ym_only",   "        assign tv = ysel ? tv1 : tv0;", "        assign tv = tv1;"),
 ("t4_tab_env_ay",    "        assign tv1[0] = ch_env[0] ? YM_ENV_DEF[", "        assign tv1[0] = ch_env[0] ? AY_ENV_DEF["),
 ("t4_mix3d_ym",      "        assign mix = (DYN && ysel) ? 18'd0 : rom_q;", "        assign mix = rom_q;"),
 ("t4_mix3d_zero",    "        assign mix = (DYN && ysel) ? 18'd0 : rom_q;", "        assign mix = DYN ? 18'd0 : rom_q;"),
 ("t4_no_port_b",     "localparam bit HAS_B  = (TYPE == 0) || (TYPE == 3) || DYN;", "localparam bit HAS_B  = (TYPE == 0) || (TYPE == 3);"),
]

def build(name, src):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "ay8910sv.sv")
    open(f, "w").write(src)
    obj = os.path.join(d, "obj")
    cmd = ["verilator", "--cc", "--build", "-j", os.environ.get("VJ", "2"), "-O3", "-Wno-fatal", "-Wno-lint", "-Wno-style", "--top-module", "tb_top",
           "-Mdir", obj, os.path.join(V, "tb_top.sv"), f]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode: return None, "verilator failed: " + r.stderr[-400:]
    r = subprocess.run(["make", "-C", obj, "-f", "Vtb_top.mk", "verilated.o"], capture_output=True, text=True)
    exe = os.path.join(d, "Vtb_top")
    r = subprocess.run(["g++", "-std=c++20", "-O2", "-w", "-I" + V, "-I" + obj, "-I" + VROOT + "/include", "-I" + VROOT + "/include/vltstd",
                        "-DVM_COVERAGE=0", "-DVM_SC=0", "-DVM_TRACE=0", "-faligned-new", "-o", exe, os.path.join(V, "tb_ay.cpp"),
                        os.path.join(obj, "Vtb_top__ALL.a"), os.path.join(obj, "verilated.o"), "-lpthread"], capture_output=True, text=True)
    if r.returncode: return None, "g++ failed: " + r.stderr[-400:]
    return exe, ""

RUNS = [["rand", "3000000", "7", "8", "16", "1"], ["directed", "1"]]

def run_one(item):
    name, a, b = item
    if name == "control": src = rtl
    else:
        if rtl.count(a) != 1: return name, "BAD MUTANT (pattern matches %d times)" % rtl.count(a), False
        src = rtl.replace(a, b)
    exe, err = build(name, src)
    if not exe: return name, "BUILD FAILED " + err, False
    env = dict(os.environ, AY_FAILFAST="1")
    for args in RUNS:
        p = subprocess.run([exe] + args, capture_output=True, text=True, env=env)
        if p.returncode != 0:
            first = next((l for l in p.stdout.split("\n") if l.startswith("MISMATCH")), p.stdout.strip()[-200:])
            return name, "caught by '%s': %s" % (" ".join(args), first), True
    return name, "NOT caught", False

items = [("control", "", "")] + M
results = []
with ThreadPoolExecutor(max_workers=int(os.environ.get("JOBS", "16"))) as ex:
    for name, msg, caught in ex.map(run_one, items):
        results.append((name, msg, caught))
        print("%-18s %s" % (name, msg), flush=True)
ctrl = results[0]
mut = results[1:]
n_caught = sum(1 for r in mut if r[2])
ok = (not ctrl[2]) and ctrl[1] == "NOT caught" and n_caught == len(mut)
summary = "mutants caught %d / %d; control %s" % (n_caught, len(mut), "passes" if ctrl[1] == "NOT caught" else "FAILS: " + ctrl[1])
print(summary)
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-18s %s" % (r[0], r[1]) for r in results) + "\n" + summary + "\n")
sys.exit(0 if ok else 1)
