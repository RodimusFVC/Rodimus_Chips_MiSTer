#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_c123.sv (asserted to match exactly once), built into its own
# model and run for 12 frames (ROM latency 6-60). CAUGHT = the run exits non-zero. The unmodified control must pass.
# Optional names after the two paths: run only those mutants (with the control).
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_c123.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("adj_layer0",        "3'd0: return 9'd48;", "3'd0: return 9'd47;"),
 ("adj_layer3",        "default: return 9'd44;", "default: return 9'd45;"),
 ("y_offset_23", "wire  [8:0] ty0 = i.flip ? ~(syw[8:0] + rl_line + 9'd24) : syw[8:0] + rl_line + 9'd24;", "wire  [8:0] ty0 = i.flip ? ~(syw[8:0] + rl_line + 9'd23) : syw[8:0] + rl_line + 9'd23;"),
 ("scroll_x_lowbyte",  "wire [15:0] sxw = {ctrl[{1'b0, rl[1:0], 2'b00}], ctrl[{1'b0, rl[1:0], 2'b01}]};", "wire [15:0] sxw = {ctrl[{1'b0, rl[1:0], 2'b01}], ctrl[{1'b0, rl[1:0], 2'b00}]};"),
 ("half3_ignored",     "wire        half_l3 = i.half3 && rl == 3'd3;", "wire        half_l3 = 1'b0;"),
 ("fixed_base_swap",   "wire [15:0] fbase = rl == 3'd4 ? (i.half3 ? 16'h3808 : 16'h4008) : (i.half3 ? 16'h3C08 : 16'h4408);", "wire [15:0] fbase = rl == 3'd5 ? (i.half3 ? 16'h3808 : 16'h4008) : (i.half3 ? 16'h3C08 : 16'h4408);"),
 ("fixed_stride_35",   "wire [15:0] fword = fbase + {6'd0, frow, 5'd0} + {9'd0, frow, 2'd0};", "wire [15:0] fword = fbase + {6'd0, frow, 5'd0} + {10'd0, frow, 1'd0} + {11'd0, frow};"),
 ("layer_base_x2",     "wire [15:0] sword = {2'b00, rl[1:0], 12'd0} + {4'd0, trow, 6'd0};", "wire [15:0] sword = {1'b0, rl[1:0], 13'd0} + {4'd0, trow, 6'd0};"),
 ("col_no_wrap", 'wire [5:0] col    = fl ? c0 - tk : c0 + tk;', 'wire [5:0] col    = fl ? c0 - tk : tk;'),
 ("disable_ignored",   "wire       lay_on  = !ctrl[5'h10 + {2'b00, rl}][3] &&", "wire       lay_on  = 1'b1 &&"),
 ("pri_order_desc",    "ctrl[5'h10 + {2'b00, rl}][2:0] == rp[2:0];", "ctrl[5'h10 + {2'b00, rl}][2:0] == 3'd7 - rp[2:0];"),
 ("bank_from_pri_reg", "q_in.bank      <= ctrl[5'h18 + {2'b00, rl}][2:0];", "q_in.bank      <= ctrl[5'h10 + {2'b00, rl}][2:0];"),
 ("vram_byte_order",   "            vram_a_q <= {word_a[14:0], 1'b0};", "            vram_a_q <= {word_a[14:0], 1'b1};"),
 ("mask_bit_order", "h.mrow[3'd7 - tp]", 'h.mrow[tp]'),
 ("mask_row_wrong",    "q[q_rp].mrow <= i.rom_q[{h.fine, 3'b000} +: 8];", "q[q_rp].mrow <= i.rom_q[7:0];"),
 ("pixel_byte_order", "i.rom_q[{tp, 3'b000} +: 8]", "i.rom_q[{3'd7 - tp, 3'b000} +: 8]"),
 ("xs_no_fine", "                             : $signed({1'b0, tk, 3'b000}) - $signed({7'd0, fx});", "                             : $signed({1'b0, tk, 3'b000});"),
 ("right_edge_287",    "x < 10'sd288 && h.mrow", "x < 10'sd287 && h.mrow"),
 ("tile_count_36",     "                ntile <= 6'd37;", "                ntile <= 6'd36;"),
 ("cache_tag_ignored", "if (mc_q[80] && mc_q[79:64] == code && mc_q[{1'b0, fine, 3'b000} +: 8] == 8'd0) begin", "if (mc_q[80] && mc_q[{1'b0, fine, 3'b000} +: 8] == 8'd0) begin"),
 ("cache_not_cleared", "            if (clr_a == 8'hFF) st <= S_IDLE;", "            st <= S_IDLE;"),
 ("tag_line_ignored",  "pix_opq <= lb_q[so_b][22] == frame && lb_q[so_b][21:14] == so_l[7:0];", "pix_opq <= lb_q[so_b][22] == frame;"),
 ("render_one_ahead",  "localparam logic [8:0] NL9 = NL[8:0];", "localparam logic [8:0] NL9 = 9'd1;"),
 ("fine_from_wrong_y", "                fine  <= ty0[2:0];", "                fine  <= rl_line[2:0];"),
 ("flip_x_ignored",    "wire  [8:0] tx0 = i.flip ? ~(sxw[8:0] + adj_of(rl)) : sxw[8:0] + adj_of(rl);", "wire  [8:0] tx0 = sxw[8:0] + adj_of(rl);"),
 ("flip_y_off_by_one", "wire  [8:0] ty0 = i.flip ? ~(syw[8:0] + rl_line + 9'd24) : syw[8:0] + rl_line + 9'd24;", "wire  [8:0] ty0 = i.flip ? 9'd510 - (syw[8:0] + rl_line + 9'd24) : syw[8:0] + rl_line + 9'd24;"),
 ("flip_pixels_unmirrored", "                tp = h.fl ? 3'd7 - kp : kp;", "                tp = kp;"),
 ("flip_col_ascending", "wire [5:0] col    = fl ? c0 - tk : c0 + tk;", "wire [5:0] col    = c0 + tk;"),
 ("flip_fixed_fx_0",   "                fx    <= i.flip ? 3'd7 : 3'd0;", "                fx    <= 3'd0;"),
 ("flip_fixed_line",   "wire  [7:0] fline = i.flip ? 8'd223 - rl_line[7:0] : rl_line[7:0];", "wire  [7:0] fline = rl_line[7:0];"),
 ("flip_fixed_cols",   "(fl ? {10'd0, 6'd35 - tk} : {10'd0, tk})", "{10'd0, tk}"),
 ("crt_x_unmirrored",  "wire  [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire  [8:0] xm  = xr;"),
 ("crt_x_off_by_one",  "wire  [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire  [8:0] xm  = crt_f ? 9'd288 - xr : xr;"),
 ("crt_y_unmirrored",  "wire [8:0] rl_line = crt_f ? 9'd223 - rline : rline;", "wire [8:0] rl_line = rline;"),
 ("crt_y_off_by_one",  "wire [8:0] rl_line = crt_f ? 9'd223 - rline : rline;", "wire [8:0] rl_line = crt_f ? 9'd222 - rline : rline;"),
 ("crt_not_latched",   "        crt_f <= i.crt_flip;\n", ""),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_c123.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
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

only = set(sys.argv[3:])
if only: M = [m for m in M if m[0] in only]
items = [("control", None, None)] + M
with cf.ThreadPoolExecutor(max_workers=3) as ex:
    res = list(ex.map(run_one, items))
ok = True
for name, verdict, log in res:
    print("%-20s %s %s" % (name, verdict, log))
    ok &= (verdict == "MISSED") if name == "control" else (verdict == "CAUGHT")
caught = sum(1 for n, v, _ in res if n != "control" and v == "CAUGHT")
print("mutants caught: %d / %d, control %s" % (caught, len(M), "passes" if res[0][1] == "MISSED" else "FAILS"))
sys.exit(0 if ok else 1)
