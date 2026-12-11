#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_c116.sv (asserted to match exactly once), built into its own
# model and run through: directed, 2 M window clocks, 2 M random clocks. CAUGHT = any run exits non-zero. The unmodified control
# must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_c116.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("reg_region_wrong", "wire        is_reg = (a[12:11] == 2'd3);", "wire        is_reg = (a[12:11] == 2'd2);"),
 ("reg_index_shift", "wire  [2:0] reg_n  = a[3:1];", "wire  [2:0] reg_n  = a[2:0];"),
 ("ram_addr_drops_a13", "assign cpu_ram_a  = {a[14:13], a[10:0]};", "assign cpu_ram_a  = {a[14], 1'b0, a[10:0]};"),
 ("we_without_strobe", "assign cpu_ram_we = (wr && !is_reg) ? (3'b001 << a[12:11]) : 3'b000;", "assign cpu_ram_we = (!is_reg) ? (3'b001 << a[12:11]) : 3'b000;"),
 ("we_color_swap", "assign cpu_ram_we = (wr && !is_reg) ? (3'b001 << a[12:11]) : 3'b000;", "assign cpu_ram_we = (wr && !is_reg) ? (3'b100 >> a[12:11]) : 3'b000;"),
 ("dout_g_from_b", "        2'd1: dout = cpu_ram_q_g;", "        2'd1: dout = cpu_ram_q_b;"),
 ("dout_reg_endian", "default: dout = a[0] ? regs[reg_n][7:0] : regs[reg_n][15:8];", "default: dout = a[0] ? regs[reg_n][15:8] : regs[reg_n][7:0];"),
 ("irq_line_reg4", "assign irq_line  = regs[5][7:0];", "assign irq_line  = regs[4][7:0];"),
 ("left_off_by_one", "wire signed [17:0] wl = {2'b00, regs[0]} - 18'sd1;", "wire signed [17:0] wl = {2'b00, regs[0]} - 18'sd2;"),
 ("right_off_by_one", "wire signed [17:0] wrt = {2'b00, regs[1]} - 18'sd2;", "wire signed [17:0] wrt = {2'b00, regs[1]} - 18'sd1;"),
 ("top_off_by_one", "wire signed [17:0] wt = {2'b00, regs[2]} - 18'sd17;", "wire signed [17:0] wt = {2'b00, regs[2]} - 18'sd16;"),
 ("bottom_off_by_one", "wire signed [17:0] wb = {2'b00, regs[3]} - 18'sd18;", "wire signed [17:0] wb = {2'b00, regs[3]} - 18'sd17;"),
 ("window_unsigned_wrap", "wire signed [17:0] wl = {2'b00, regs[0]} - 18'sd1;", "wire signed [17:0] wl = {2'b00, regs[0] - 16'd1};"),
 ("right_exclusive", "(sx <= wrt)", "(sx < wrt)"),
 ("x_y_swapped_bottom", "(sy <= wb)", "(sx <= wb)"),
 ("window_not_delayed", "    r <= in_win_q ? pix_q_r : 8'h00;", "    r <= in_win ? pix_q_r : 8'h00;"),
 ("g_from_r", "    g <= in_win_q ? pix_q_g : 8'h00;", "    g <= in_win_q ? pix_q_r : 8'h00;"),
 ("b_not_clipped", "    b <= in_win_q ? pix_q_b : 8'h00;", "    b <= pix_q_b;"),
 ("pix_addr_wrong", "assign pix_ram_a = pix_a;", "assign pix_ram_a = {pix_a[12:1], 1'b0};"),
 ("reset_keeps_regs", "        for (int i = 0; i < 8; i++) regs[i] <= 16'h0000;", "        ;"),
 ("lo_write_hits_hi", "        if (a[0]) regs[reg_n][7:0]  <= din;", "        if (a[0]) regs[reg_n][15:8]  <= din;"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_c116.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("window", ["window", "2000000", "72"]),
         ("rand", ["rand", "2000000", "71"])]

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
        r = subprocess.run(["nice", "-n", "19", exe] + args, capture_output=True, text=True, timeout=900)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:120]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
for name, old, new in M:                       # assert every pattern before building anything
    assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
with cf.ThreadPoolExecutor(4) as ex:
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
