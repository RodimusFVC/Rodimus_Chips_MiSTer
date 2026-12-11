#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> [names...] -- single-point RTL bugs; the bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_cus4xtmap.sv (asserted to match exactly once), built into its own
# model and run for 12 frames, seed 71 (baraduke, then namcos86 tilegen 0: flipped X offset differs between them).
# CAUGHT = the run exits non-zero. The unmodified control must pass. Optional names: run only those (with the control).
# MUT_JOBS = parallel builds / runs (default 1: other windows share the machine, <= 4 heavy jobs in total).
# Left out (no real board can show them): sy_f vs sy_n swapped (25 on all three boards); line-tag checks at scanout
# (every pixel of a rendered line is written, so a stale entry only shows on a late line, which the bench fails anyway).
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_cus4xtmap.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("reg_layer1_low",     "            2'd1:    xl[i.addr[2]] <= i.din;", "            2'd1:    xl[1'b0] <= i.din;"),
 ("reg3_is_yscroll",    "            2'd2:    yr[i.addr[2]] <= i.din;", "            2'd2, 2'd3: yr[i.addr[2]] <= i.din;"),
 ("layer1_adj_1",       "- (rl ? 9'd2 : 9'd0);", "- (rl ? 9'd1 : 9'd0);"),
 ("flip_x_offset_same", "(i.flip ? i.sx_f : i.sx_n)", "i.sx_n"),
 ("scroll_bit8",        "wire  [8:0] xsum = sxw[8:0] + xadd;", "wire  [8:0] xsum = {1'b0, sxw[7:0]} + xadd;"),
 ("tx_flip_ignored",    "wire  [8:0] tx0  = i.flip ? ~xsum : xsum;", "wire  [8:0] tx0  = xsum;"),
 ("ty_flip_ignored",    "wire  [7:0] ty0  = i.flip ? ~ysum : ysum;", "wire  [7:0] ty0  = ysum;"),
 ("y_off_by_one",       "wire  [7:0] ysum = yr[rl] + rl_line[7:0] +", "wire  [7:0] ysum = yr[rl] + rl_line[7:0] + 8'd1 +"),
 ("pri_bits",           "lpri <= xh[rl][3:1];", "lpri <= xh[rl][2:0];"),
 ("code_high_bits",     "rom_code_q  <= {attr[1:0], lo};", "rom_code_q  <= {2'b00, lo};"),
 ("byte_order",         "vram_a_q <= {rl, trow, col, 1'b0};", "vram_a_q <= {rl, trow, col, 1'b1};"),
 ("layer_vram_base",    "vram_a_q <= {rl, trow, col, 1'b1};", "vram_a_q <= {1'b0, trow, col, 1'b1};"),
 ("col_flip_dir",       "wire [5:0] col = fl ? c0 - tk : c0 + tk;", "wire [5:0] col = c0 + tk;"),
 ("xs_flip_off1",       "+ $signed({7'd0, fx}) - 10'sd7", "+ $signed({7'd0, fx}) - 10'sd6"),
 ("xs_noflip_sign",     ": $signed({1'b0, tk, 3'b000}) - $signed({7'd0, fx});", ": $signed({1'b0, tk, 3'b000}) + $signed({7'd0, fx});"),
 ("pixel_order",        "tp = h.fl ? 3'd7 - kp : kp;", "tp = kp;"),
 ("right_edge_287",     "x < 10'sd288 && h.frm", "x < 10'sd287 && h.frm"),
 ("ntile_36",           "if (tk == 6'd36) begin", "if (tk == 6'd35) begin"),
 ("layer_buffer",       "lb_we0[b] <= we && !h.layer;", "lb_we0[b] <= we;"),
 ("colour_from_code",   "q_in.col   <= attr;", "q_in.col   <= lo;"),
 ("pen_select",         "        3'd0:    return r[2:0];", "        3'd0:    return r[5:3];"),
 ("crt_x_unmirrored",   "wire  [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire  [8:0] xm  = xr;"),
 ("crt_x_off_by_one",   "wire  [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire  [8:0] xm  = crt_f ? 9'd286 - xr : xr;"),
 ("crt_y_unmirrored",   "wire [8:0] rl_line = crt_f ? 9'd223 - rline : rline;", "wire [8:0] rl_line = rline;"),
 ("crt_y_off_by_one",   "wire [8:0] rl_line = crt_f ? 9'd223 - rline : rline;", "wire [8:0] rl_line = crt_f ? 9'd224 - rline : rline;"),
 ("crt_not_latched",    "        crt_f <= i.crt_flip;\n", ""),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_cus4xtmap.sv")
    open(f, "w").write(text)
    r = subprocess.run(["nice", "-n", "19", "make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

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
    r = subprocess.run(["nice", "-n", "19", exe, "frames", "12", "71"], capture_output=True, text=True, timeout=3600)
    return name, "CAUGHT" if r.returncode != 0 else "MISSED", ""

for name, old, new in M:                        # every pattern must match exactly once before anything is built
    assert rtl.count(old) == 1, (name, rtl.count(old))
only = set(sys.argv[3:])
if only: M = [m for m in M if m[0] in only]
items = [("control", None, None)] + M
with cf.ThreadPoolExecutor(max_workers=int(os.environ.get("MUT_JOBS", "1"))) as ex:
    res = list(ex.map(run_one, items))
ok = True
for name, verdict, log in res:
    print("%-20s %s %s" % (name, verdict, log))
    ok &= (verdict == "MISSED") if name == "control" else (verdict == "CAUGHT")
caught = sum(1 for n, v, _ in res if n != "control" and v == "CAUGHT")
print("mutants caught: %d / %d, control %s" % (caught, len(M), "passes" if res[0][1] == "MISSED" else "FAILS"))
sys.exit(0 if ok else 1)
