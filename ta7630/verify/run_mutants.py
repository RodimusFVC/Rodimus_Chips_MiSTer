#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/ta7630.sv (asserted to match exactly once), built (one build at a
# time) as configuration a (CH 4 / W 18) and run through: exhaustive pairs and 2 M random clocks. CAUGHT = any run exits
# non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "ta7630.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("truncate_no_round",     "assign r_c    = u_c[W:1] + {{(W-1){1'b0}}, u_c[0]};", "assign r_c    = u_c[W:1];"),
 ("unsigned_multiply",     "assign p_full = x_a * $signed({1'b0, gm_a});", "assign p_full = $signed({1'b0, x_a}) * $signed({1'b0, gm_a});"),
 ("table_mantissa_lsb",    "4'd9 : begin gm = 24'h926494;", "4'd9 : begin gm = 24'h926495;"),
 ("table_shift_off",       "4'd4 : begin gm = 24'h8ADC63; gs = 3'd3;", "4'd4 : begin gm = 24'h8ADC63; gs = 3'd2;"),
 ("table_unity_shift",     "4'd15: begin gm = 24'h800000; gs = 3'd7;", "4'd15: begin gm = 24'h800000; gs = 3'd6;"),
 ("table_vol0_low_bit",    "4'd0 : begin gm = 24'h879008;", "4'd0 : begin gm = 24'h879000;"),
 ("p_slice_off_by_one",    "        p_b  <= p_full[W+24:22];", "        p_b  <= p_full[W+23:21];"),
 ("u_slice_off_by_one",    "        u_c  <= u_full[W+7:7];", "        u_c  <= u_full[W+8:8];"),
 ("pow2_shift_plus_one",   "assign pow2   = $signed({1'b0, 8'd1 << gs_b});", "assign pow2   = $signed({1'b0, 8'd2 << gs_b});"),
 ("tag_skips_a_stage",     "        snd_out[ch_c*W +: W] <= r_c;", "        snd_out[ch_b*W +: W] <= r_c;"),
 ("gs_from_wrong_stage",   "        gs_b <= gs_a;", "        gs_b <= gs;"),
 ("vol_from_stage_a",      "    v_sel = vol[cnt*4 +: 4];", "    v_sel = vol[ch_a*4 +: 4];"),
 ("input_from_stage_a",    "    x_sel = snd_in[cnt*W +: W];", "    x_sel = snd_in[ch_a*W +: W];"),
 ("counter_wrap_late",     "        cnt  <= (cnt == CW'(CH - 1)) ? '0 : cnt + 1'b1;", "        cnt  <= (cnt == CW'(CH - 2)) ? '0 : cnt + 1'b1;"),
 ("reset_keeps_outputs",   "        snd_out <= '0;", "        snd_out <= snd_out;"),
 ("reset_keeps_counter",   "        cnt     <= '0;", "        cnt     <= cnt;"),
]

TESTS = [("exh", ["exh", "3"]), ("rand", ["rand", "2000000", "71"])]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "ta7630.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, os.path.join(d, "obj_a", "Vtb_top"), "RTL=" + f, "OUT=" + d],
                       capture_output=True, text=True)
    exe = os.path.join(d, "obj_a", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if exe is None:
        return name, "BUILD-FAILED", log
    for tn, args in TESTS:
        r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=900)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:120]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
res = [run_one(it) for it in items]
caught = 0
for name, st, first in res:
    print("%-24s %-16s %s" % (name, st, first))
    if name != "control_unmodified" and st.startswith("CAUGHT"):
        caught += 1
ctrl_ok = res[0][1] == "SURVIVED"
print("mutants caught: %d / %d; control %s" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-24s %-16s %s" % r for r in res) +
    "\nmutants caught: %d / %d; control %s\n" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
