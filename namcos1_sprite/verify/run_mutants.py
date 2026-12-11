#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the bench must catch every one.
# Each mutant = one exact text replacement in rtl/namcos1_sprite.sv (asserted to match exactly once), built into its own
# model and run for 12 frames (ROM latency 6-60). CAUGHT = the run exits non-zero. The unmodified control must pass.
# Optional names after the two paths: run only those mutants (with the control).
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namcos1_sprite.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("size_table_swap",   "        2'd0:    size_of = 6'd16;\n        2'd1:    size_of = 6'd8;", "        2'd0:    size_of = 6'd8;\n        2'd1:    size_of = 6'd16;"),
 ("y_17",              "wire [7:0] yp    = flip ? i.ram_q + s_yo + 8'd17 : 8'd17 - i.ram_q - {2'b00, szy} - s_yo;", "wire [7:0] yp    = flip ? i.ram_q + s_yo + 8'd17 : 8'd16 - i.ram_q - {2'b00, szy} - s_yo;"),
 ("y_flip_size",       "wire [7:0] yp    = flip ? i.ram_q + s_yo + 8'd17 : 8'd17 - i.ram_q - {2'b00, szy} - s_yo;", "wire [7:0] yp    = flip ? i.ram_q + s_yo + 8'd17 - {2'b00, szy} : 8'd17 - i.ram_q - {2'b00, szy} - s_yo;"),
 ("flipy_ignored",     "wire       fy    = b14[0] ^ flip;", "wire       fy    = b14[0];"),
 ("ty_unmasked",       "wire [4:0] ty    = {b14[4:3], 3'b000} & ~(szy[4:0] - 5'd1);", "wire [4:0] ty    = {b14[4:3], 3'b000};"),
 ("tx_unmasked",       "wire [4:0] tx    = {b10[4:3], 3'b000} & ~(szx[4:0] - 5'd1);", "wire [4:0] tx    = {b10[4:3], 3'b000};"),
 ("flipx_screen",      "wire       fxe   = b10[5] ^ flip;", "wire       fxe   = b10[5];"),
 ("x8_ignored",        "wire [9:0] sx0   = {2'b00, i.ram_q} + {1'b0, b12[0], 8'd0} + {1'b0, s_xo};", "wire [9:0] sx0   = {2'b00, i.ram_q} + {1'b0, s_xo};"),
 ("xflip_no_size",     "wire [9:0] sx1   = flip ? 10'd0 - sx0 - {4'd0, szx} : sx0;", "wire [9:0] sx1   = flip ? 10'd0 - sx0 : sx0;"),
 ("xs0_flip_off1",     "    if (fxe) xs0_of = xsp + $signed({6'd0, tx}) + $signed({5'd0, szx}) - 11'sd1 - t16;", "    if (fxe) xs0_of = xsp + $signed({6'd0, tx}) + $signed({5'd0, szx}) - t16;"),
 ("right_edge_287",    "xb >= 11'sd0 && xb < 11'sd288 && nib", "xb >= 11'sd0 && xb < 11'sd287 && nib"),
 ("transparent_14",    "nib != 4'hF", "nib != 4'hE"),
 ("nibble_order",      "nib = k[0] ? byt[3:0] : byt[7:4];", "nib = k[0] ? byt[7:4] : byt[3:0];"),
 ("last_wins",         "nib != 4'hF && !old[18];", "nib != 4'hF;"),
 ("shadow_max_min",    "(old[14] && old[13:11] > h.pri) ? old[13:11] : h.pri", "(old[14] && old[13:11] < h.pri) ? old[13:11] : h.pri"),
 ("pri_lt",            "wire       spr_on = sp[18] && tpri <= sp[17:15];", "wire       spr_on = sp[18] && tpri < sp[17:15];"),
 ("tile_pri_no_opq",   "wire [2:0] tpri   = i.t_opq ? i.t_pri : 3'd0;", "wire [2:0] tpri   = i.t_pri;"),
 ("shadow_pri_ignored","wire       shd_on = sp[14] && tpri <= sp[13:11];", "wire       shd_on = sp[14];"),
 ("shadow_colour_7e",  "wire       shd_n = i.shadow_en && b12[7:1] == 7'h7F;", "wire       shd_n = i.shadow_en && b12[7:1] == 7'h7E;"),
 ("shadow_en_ignored", "wire       shd_n = i.shadow_en && b12[7:1] == 7'h7F;", "wire       shd_n = b12[7:1] == 7'h7F;"),
 ("bank_ignored",      "rom_code_q <= {b10[2:0], b11};", "rom_code_q <= {3'd0, b11};"),
 ("half_wrong",        "                rom_half_q <= h_n;", "                rom_half_q <= 1'b0;"),
 ("entry_126_skipped", "S_CX4: begin s_yo <= i.ram_q; ent <= 7'd126; st <= S_A14; end", "S_CX4: begin s_yo <= i.ram_q; ent <= 7'd125; st <= S_A14; end"),
 ("no_clear",          "            if (clr_a == 6'd35) st <= S_CX0;", "            st <= S_CX0;"),
 ("copy_offset_5",     "S_CP0: begin ram_a_q <= {cp_e, 4'b0000} + 11'd4 + {8'd0, cp_j}; st <= S_CP1; end", "S_CP0: begin ram_a_q <= {cp_e, 4'b0000} + 11'd5 + {8'd0, cp_j}; st <= S_CP1; end"),
 ("copy_always",       "            if (vb_pend && copy_req) begin", "            if (vb_pend) begin"),
 ("copy_127_skipped",  "                st   <= cp_e == 7'd127 ? S_IDLE : S_CP0;", "                st   <= cp_e == 7'd126 ? S_IDLE : S_CP0;"),
 ("flip_addr_7f7",     "if (i.cpu_we && i.cpu_a == 11'h7F6) flip <= i.cpu_d[0];", "if (i.cpu_we && i.cpu_a == 11'h7F7) flip <= i.cpu_d[0];"),
 ("xoffs_bit8",        "S_CX3: begin s_xo <= {x8, i.ram_q}; st <= S_CX4; end", "S_CX3: begin s_xo <= {1'b0, i.ram_q}; st <= S_CX4; end"),
 ("buffer_parity",     "assign lbb_a = {i.vc[0], xm[8:3]};", "assign lbb_a = {~i.vc[0], xm[8:3]};"),
 ("off_x_skip_wrong",  "    on_x = xb >= 11'sd0 && xa < 11'sd288;", "    on_x = xb >= 11'sd0 && xa < 11'sd280;"),
 ("crt_x_unmirrored",  "wire [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire [8:0] xm  = xr;"),
 ("crt_x_off_by_one",  "wire [8:0] xm  = crt_f ? 9'd287 - xr : xr;", "wire [8:0] xm  = crt_f ? 9'd286 - xr : xr;"),
 ("crt_y_unmirrored",  "wire [8:0] rl_v  = crt_f ? i.yoffs + i.yoffs + 9'd223 - rl : rl;", "wire [8:0] rl_v  = rl;"),
 ("crt_y_off_by_one",  "wire [8:0] rl_v  = crt_f ? i.yoffs + i.yoffs + 9'd223 - rl : rl;", "wire [8:0] rl_v  = crt_f ? i.yoffs + i.yoffs + 9'd224 - rl : rl;"),
 ("crt_not_latched",   "        crt_f <= i.crt_flip;\n", ""),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namcos1_sprite.sv")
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
