#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_cus30.sv (asserted to match exactly once), built into its own
# model and run through: directed, 200 k random samples. CAUGHT = any run exits non-zero. The unmodified control must
# pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_cus30.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("step_bits_low",       "return s24 ? h[4:0] : h[5:1];", "return s24 ? h[4:0] : h[4:0];"),
 ("step_bits_k24_high",  "return s24 ? h[4:0] : h[5:1];", "return s24 ? h[5:1] : h[5:1];"),
 ("nibble_order",        "wire  [3:0] nib  = stp[0] ? wave_q[3:0] : wave_q[7:4];", "wire  [3:0] nib  = stp[0] ? wave_q[7:4] : wave_q[3:0];"),
 ("wave_bias_7",         "wire signed [4:0] w = $signed({1'b0, nib}) - 5'sd8;", "wire signed [4:0] w = $signed({1'b0, nib}) - 5'sd7;"),
 ("wave_addr_shift",     "wave_a <= {wsel[v], stp[4:1]};", "wave_a <= {wsel[v], stp[3:0]};"),
 ("noise_vol_full",      "wire signed [7:0] nl = $signed({1'b0, lv[v][3:1]}) * 8'sd7;", "wire signed [7:0] nl = $signed({1'b0, lv[v][3:0]}) * 8'sd7;"),
 ("noise_sign",          "nxl = nst[v] ? acc_l + {{5{nl[7]}}, nl} : acc_l - {{5{nl[7]}}, nl};", "nxl = nst[v] ? acc_l - {{5{nl[7]}}, nl} : acc_l + {{5{nl[7]}}, nl};"),
 ("noise_hold_9",        "hold[v] <= k24 ? 4'd4 : 4'd8;", "hold[v] <= k24 ? 4'd4 : 4'd9;"),
 ("noise_hold_k24_8",    "hold[v] <= k24 ? 4'd4 : 4'd8;", "hold[v] <= 4'd8;"),
 ("noise_freq_x8",       "wire [12:0] nsum = {1'b0, ncnt[v]} + {1'b0, freq[v][7:0], 4'b0000};", "wire [12:0] nsum = {1'b0, ncnt[v]} + {2'b00, freq[v][7:0], 3'b000};"),
 ("noise_flip_rule",     "if (seed[v][1] ^ seed[v][0]) nst[v] <= !nst[v];", "if (seed[v][1]) nst[v] <= !nst[v];"),
 ("lfsr_tap",            "^ 17'h14000) : {1'b0, seed[v][16:1]};", "^ 17'h12000) : {1'b0, seed[v][16:1]};"),
 ("noise_seed_reset",    "seed[k] <= 17'd1;", "seed[k] <= 17'd2;"),
 ("noise_runs_silent",   "                if (lon || ron) begin\n                    nxl", "                if (1'b1) begin\n                    nxl"),
 ("noise_sw_same_voice", "nsw[rch + 3'd1] <= i.din[7];", "nsw[rch] <= i.din[7];"),
 ("noise_r_in_mono",     "if (i.stereo) nxr = nst[v]", "if (1'b1) nxr = nst[v]"),
 ("mono_rv_runs",        "if (lon || (ron && i.stereo)) cnt[v] <= cnt[v] + {4'd0, freq[v]};", "if (lon || ron) cnt[v] <= cnt[v] + {4'd0, freq[v]};"),
 ("phase_always_runs",   "if (lon || (ron && i.stereo)) cnt[v] <= cnt[v] + {4'd0, freq[v]};", "cnt[v] <= cnt[v] + {4'd0, freq[v]};"),
 ("freq_hi_from_wsel",   "3'd1: begin wsel[rch] <= i.din[7:4]; freq[rch][19:16] <= i.din[3:0]; end", "3'd1: begin wsel[rch] <= i.din[7:4]; freq[rch][19:16] <= i.din[7:4]; end"),
 ("freq_bytes_swapped",  "3'd2: freq[rch][15:8] <= i.din;", "3'd3: freq[rch][15:8] <= i.din;"),
 ("rv_bits_high",        "3'd4: begin rv[rch] <= i.din[3:0];", "3'd4: begin rv[rch] <= i.din[7:4];"),
 ("pos_read_wrong_reg",  "pos_sel <= is_rg && i.addr[2:0] == 3'd5;", "pos_sel <= is_rg && i.addr[2:0] == 3'd6;"),
 ("pos_read_k24_ignored","pos_q   <= step_of(cnt[rch][23:18], i.clk24);", "pos_q   <= step_of(cnt[rch][23:18], 1'b0);"),
 ("reg_readback_ram",    "assign o.dout   = pos_sel ? {3'b000, pos_q} : rg_sel ? rg_q : ram_q;", "assign o.dout   = pos_sel ? {3'b000, pos_q} : ram_q;"),
 ("regs_not_cleared",    "        for (int k = 0; k < 64; k++) rg[k] <= 8'd0;\n", ""),
 ("wave_r_in_mono",      "if (ron && i.stereo) nxr = acc_r", "if (ron) nxr = acc_r"),
 ("acc_not_cleared",     "                acc_l    <= 13'sd0;\n", ""),
 ("last_voice_6",        "if (v == 3'd7) begin", "if (v == 3'd6) begin"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_cus30.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]), ("rand", ["rand", "200000", "71"])]

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if not exe:
        return name, "BUILD-FAIL", log
    failed = []
    for tn, args in TESTS:
        r = subprocess.run(["nice", "-n", "19", exe] + args, capture_output=True, text=True, timeout=1800)
        if r.returncode != 0:
            failed.append(tn)
    return name, ("CAUGHT by " + ",".join(failed)) if failed else "MISSED", ""

items = [("control", None, None)] + M
with cf.ThreadPoolExecutor(max_workers=4) as ex:
    res = list(ex.map(run_one, items))
ok = True
for name, verdict, log in res:
    print("%-22s %s %s" % (name, verdict, log))
    if name == "control":
        ok &= verdict == "MISSED"
    else:
        ok &= verdict.startswith("CAUGHT")
caught = sum(1 for n, v, _ in res if n != "control" and v.startswith("CAUGHT"))
print("mutants caught: %d / %d, control %s" % (caught, len(M), "passes" if res[0][1] == "MISSED" else "FAILS"))
sys.exit(0 if ok else 1)
