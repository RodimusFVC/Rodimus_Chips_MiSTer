#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/mc8123.sv (asserted to match exactly once), built into its own model
# for every STAGES value where the changed code is live, and run through `Vtb_top quick --first` (decode, keyaddr,
# passthru, hold, a 1-key sweep of every 7th address, bus traffic on 3 boards x 2 port models).  A build is CAUGHT
# when the run exits non-zero.  A control build (no change) must pass at both STAGES.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "mc8123.sv")).read()
verify = os.path.join(chip, "verify")
I16 = " " * 16

B = (1, 2)      # both latencies
M = [
 # key address
 ("key_a_half_polarity", B, "assign key_a = {~m1,", "assign key_a = {m1,"),
 ("key_a_a9_instead_of_a8", B, "a[10], a[8], a[6]", "a[10], a[9], a[6]"),
 ("key_a_a1_a2_swapped", B, "a[2], a[1], a[0]};", "a[1], a[2], a[0]};"),
 # key byte decode
 ("key_not_inverted", B, "key = key_i ^ 8'hff;", "key = key_i;"),
 ("key_ff_bypass_dropped", B, "if (key == 8'h00)\n" + I16 + "decrypt_internal = val;", "if (1'b0)\n" + I16 + "decrypt_internal = val;"),
 ("data_param_flip_dropped", B, "prm = prm ^ 4'h1;", "prm = prm ^ 4'h0;"),
 ("data_type_flip_dropped", B, "typ = typ ^ 3'h1;", "typ = typ ^ 3'h0;"),
 ("opcode_data_swapped", B, "if (!opcode) begin", "if (opcode) begin"),
 ("type_term_dropped", B, "typ = {key[4] ^ key[5],", "typ = {key[4],"),
 ("swap_term_changed", B, "sw  = {key[2] ^ key[3], key[0] ^ key[1]};", "sw  = {key[2] ^ key[3], key[0] ^ key[2]};"),
 ("param_term_dropped", B, "prm = {key[1] ^ key[6] ^ key[7],", "prm = {key[1] ^ key[6],"),
 ("case1_type1a", B, "3'd1: decrypt_internal = decrypt_type0(", "3'd1: decrypt_internal = decrypt_type1a("),
 ("case6_case7_swapped", B, "3'd6: decrypt_internal = decrypt_type3a(val, prm, sw);\n                    3'd7: decrypt_internal = decrypt_type3b(val, prm, sw);",
                            "3'd6: decrypt_internal = decrypt_type3b(val, prm, sw);\n                    3'd7: decrypt_internal = decrypt_type3a(val, prm, sw);"),
 # the seven functions
 ("type0_swap2_bits", B, "if (swap == 2'd2) val = {val[0], val[3], val[4], val[6], val[7], val[1], val[5], val[2]};",
                         "if (swap == 2'd2) val = {val[3], val[0], val[4], val[6], val[7], val[1], val[5], val[2]};"),
 ("type1a_param2_ignored", B, "if (param[2]) val = {val[7], val[6], val[1], val[5], val[3], val[2], val[4], val[0]};",
                              "if (1'b0) val = {val[7], val[6], val[1], val[5], val[3], val[2], val[4], val[0]};"),
 ("type1b_mask_bit", B, "if (val[3]) val = val ^ 8'hc7;", "if (val[3]) val = val ^ 8'hc6;"),
 ("type2a_or_to_and", B, "if (val[3] || (param[1] && val[2]))", "if (val[3] && (param[1] && val[2]))"),
 ("type2a_inner_else_bits", B, "val = {val[7], val[6], val[5], val[1], val[2], val[4], val[3], val[0]};",
                               "val = {val[7], val[6], val[5], val[1], val[2], val[3], val[4], val[0]};"),
 ("type2b_param2_mask", B, "if (param[2]) val = val ^ 8'hee;", "if (param[2]) val = val ^ 8'h6e;"),
 ("type3a_condition_bit", B, "if (val[3]) val = {val[5], val[6], val[7], val[4], val[3], val[2], val[1], val[0]};",
                             "if (val[4]) val = {val[5], val[6], val[7], val[4], val[3], val[2], val[1], val[0]};"),
 ("type3b_and_to_or", B, "if (val[7] && val[6])", "if (val[7] || val[6])"),
 ("type3b_param_index", B, "if (param[3]) val = {val[4], val[6], val[3], val[2], val[5], val[0], val[1], val[7]};",
                           "if (param[2]) val = {val[4], val[6], val[3], val[2], val[5], val[0], val[1], val[7]};"),
 # pipeline / contract
 ("en_ignored", B, "dout <= s_en ? dec : s_din;", "dout <= dec;"),
 ("dout_not_held", B, "        if (s_v)\n            dout <= s_en ? dec : s_din;", "        if (1'b1)\n            dout <= s_en ? dec : s_din;"),
 ("vout_not_delayed", (2,), "vout <= s_v;", "vout <= vin;"),
 ("s2_vin_unregistered", (2,), "assign s_v   = r_v;", "assign s_v   = vin;"),
 ("s2_m1_unregistered", (2,), "assign s_m1  = r_m1;", "assign s_m1  = m1;"),
 ("s2_din_unregistered", (2,), "assign s_din = r_din;", "assign s_din = din;"),
 ("s2_en_unregistered", (2,), "assign s_en  = r_en;", "assign s_en  = en;"),
 ("s2_key_unregistered", (2,), "assign s_key = r_key;", "assign s_key = key_d;"),
 ("s1_extra_register", (1,), "if (STAGES == 2) begin : g_in", "if (STAGES >= 1) begin : g_in"),
]

def build(name, text, s):
    d = os.path.join(out, name, "s%d" % s)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(out, name, "mc8123.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-s", "-C", verify, "build", "RTL=" + f, "OUT=" + os.path.join(out, name), "STAGES=%d" % s],
                       capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if r.returncode == 0 and os.path.exists(exe) else None, (r.stdout + r.stderr)[-300:].replace("\n", " ")

def run_one(item):
    name, s, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text, s)
    if exe is None:
        return name, s, "BUILD-FAILED", log[-200:]
    try:
        r = subprocess.run([exe, "quick", "--first"], capture_output=True, text=True, timeout=600)
    except subprocess.TimeoutExpired:
        return name, s, "CAUGHT(timeout)", ""
    if r.returncode != 0:
        ls = (r.stdout + r.stderr).strip().split("\n")
        first = next((l for l in ls if "MISMATCH" in l), ls[-1])[:120]
        return name, s, "CAUGHT", first
    return name, s, "SURVIVED", ""

items = [("control_unmodified", s, None, None) for s in (1, 2)]
items += [(n, s, o, w) for n, ss, o, w in M for s in ss]
os.makedirs(out, exist_ok=True)
res = []
with cf.ThreadPoolExecutor(max_workers=12) as ex:
    for name, s, st, info in ex.map(run_one, items):
        print("%-26s S%d %-13s %s" % (name, s, st, info), flush=True)
        res.append((name, s, st))
ctrl = [st for n, s, st in res if n == "control_unmodified"]
muts = [(n, s, st) for n, s, st in res if n != "control_unmodified"]
caught = sum(1 for n, s, st in muts if st.startswith("CAUGHT"))
names = sorted(set(n for n, s, st in muts))
names_caught = sum(1 for n in names if all(st.startswith("CAUGHT") for m, s, st in muts if m == n))
print("control (unmodified RTL, STAGES 1 and 2): %s" % ("PASS" if ctrl == ["SURVIVED", "SURVIVED"] else "FAILED: %s" % ctrl))
print("mutants caught: %d / %d (%d / %d builds)" % (names_caught, len(names), caught, len(muts)))
sys.exit(0 if caught == len(muts) and ctrl == ["SURVIVED", "SURVIVED"] else 1)
