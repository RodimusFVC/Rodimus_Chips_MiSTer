#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/sega_315_5250.sv (asserted to match exactly once), built into its own
# model and run through: directed, 2 M random clocks and 2 M timer-heavy clocks. CAUGHT = any run exits non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "sega_315_5250.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("compare_unsigned", "logic signed [15:0] s_b1, s_b2, s_v, s_min, s_max;", "logic        [15:0] s_b1, s_b2, s_v, s_min, s_max;"),
 ("min_picks_larger", "assign s_min     = (s_b1 < s_b2) ? s_b1 : s_b2;", "assign s_min     = (s_b1 < s_b2) ? s_b2 : s_b1;"),
 ("below_inclusive", "assign below     = (s_v < s_min);", "assign below     = (s_v <= s_min);"),
 ("flag_bits_swapped", "4'h3:    dout = {cmp_flag, 14'h0000};", "4'h3:    dout = {cmp_flag[0], cmp_flag[1], 14'h0000};"),
 ("offset6_updates_history", "assign w_hist_upd = wr && (a == 4'h2);", "assign w_hist_upd = wr && (a == 4'h2 || a == 4'h6);"),
 ("history_wraps_at_16", "if (!hbit[4] && in_rng) hist[hbit[3:0]] <= 1'b1;", "if (in_rng) hist[hbit[3:0]] <= 1'b1;"),
 ("history_pos_only_on_inside", "hbit <= hbit + 5'd1;", "hbit <= hbit + {4'd0, in_rng};"),
 ("clear_keeps_position", "            hbit <= 5'd0;", "            hbit <= hbit;"),
 ("read5_returns_value", "4'h5:    dout = bnd2;", "4'h5:    dout = val;"),
 ("read7_unclamped", "assign n_cmp_val = below ? s_min : above ? s_max : s_v;", "assign n_cmp_val = s_v;"),
 ("disabled_timer_no_fire", "assign fire = rise && (cnt == 12'hFFF);", "assign fire = rise && (cnt == 12'hFFF) && n_en;"),
 ("reload_old_value", "if (cnt == 12'hFFF) cnt <= n_reload;", "if (cnt == 12'hFFF) cnt <= reload;"),
 ("enable_old_value", "else if (n_en)      cnt <= cnt + 12'd1;", "else if (cnt_en)      cnt <= cnt + 12'd1;"),
 ("ack_beats_expiry", "irq_q  <= (irq_q && !w_ack) || fire;", "irq_q  <= (irq_q || fire) && !w_ack;"),
 ("zrd_beats_sound_write", "zint_q <= (zint_q && !zrd) || w_snd;", "zint_q <= (zint_q || w_snd) && !zrd;"),
 ("read_does_not_ack", "assign w_ack      = (wr || rd) && (a[1:0] == 2'h1) && a[3];", "assign w_ack      = wr && (a[1:0] == 2'h1) && a[3];"),
 ("ack_decode_ignores_a3", "assign w_ack      = (wr || rd) && (a[1:0] == 2'h1) && a[3];", "assign w_ack      = (wr || rd) && (a[1:0] == 2'h1);"),
 ("exck_detector_reset", "    exck_q <= exck;", "    exck_q <= exck && !rst;"),
 ("sound_byte_lane", "if (w_snd) snd <= din[7:0];", "if (w_snd) snd <= be[0] ? din[7:0] : din[15:8];"),
 ("reload_ignores_lanes", "assign n_reload   = w_reload ? {be[1] ? din[11:8] : reload[11:8], be[0] ? din[7:0] : reload[7:0]} : reload;", "assign n_reload   = w_reload ? din[11:0] : reload;"),
 ("enable_ignores_lane", "assign n_en       = (w_ctl && be[0]) ? din[0] : cnt_en;", "assign n_en       = w_ctl ? din[0] : cnt_en;"),
 ("counter_wraps_not_reload", "if (cnt == 12'hFFF) cnt <= n_reload;", "if (cnt == 12'hFFF) cnt <= 12'h000;"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "sega_315_5250.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("rand", ["rand", "2000000", "71"]),
         ("timer", ["timer", "2000000", "72"])]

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
with cf.ThreadPoolExecutor(8) as ex:
    res = list(ex.map(run_one, items))
caught = 0
for name, st, first in res:
    print("%-28s %-20s %s" % (name, st, first))
    if name != "control_unmodified" and st.startswith("CAUGHT"):
        caught += 1
ctrl_ok = res[0][1] == "SURVIVED"
print("mutants caught: %d / %d; control %s" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-28s %-20s %s" % r for r in res) +
    "\nmutants caught: %d / %d; control %s\n" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
