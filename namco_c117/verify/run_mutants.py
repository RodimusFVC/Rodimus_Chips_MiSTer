#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/namco_c117.sv (asserted to match exactly once), built into its own
# model and run through: directed, raster, 2 M random clocks. CAUGHT = any run exits non-zero. The unmodified control
# must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "namco_c117.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("va_low_bits_from_bank", "assign m_va = {bank_m[m_a[15:13]], m_a[12:0]};", "assign m_va = {bank_m[m_a[15:13]][9:1], m_a[13:0]};"),
 ("sub_va_uses_main_banks", "assign s_va = {bank_s[s_a[15:13]], s_a[12:0]};", "assign s_va = {bank_m[s_a[15:13]], s_a[12:0]};"),
 ("we_includes_bank7", "assign m_we = m_wr && m_a[15:13] != 3'd7;", "assign m_we = m_wr && m_a[15:12] != 4'hF;"),
 ("sub_we_always", "assign s_we = s_wr && s_a[15:13] != 3'd7;", "assign s_we = s_wr;"),
 ("subres_polarity", "assign sub_reset  = !subres;", "assign sub_reset  = subres;"),
 ("reg_index_off_by_one", "wire [3:0] m_r = m_a[12:9];", "wire [3:0] m_r = m_a[13:10];"),
 ("even_write_3_bits", "if (!m_a[0]) bm[m_r[2:0]] = {m_din[1:0], bank_m[m_r[2:0]][7:0]};", "if (!m_a[0]) bm[m_r[2:0]] = {m_din[2:1], bank_m[m_r[2:0]][7:0]};"),
 ("odd_write_clears_high", "else         bm[m_r[2:0]] = {bank_m[m_r[2:0]][9:8], m_din};", "else         bm[m_r[2:0]] = {2'b00, m_din};"),
 ("a0_swapped_sub", "if (!s_a[0]) bs[s_r[2:0]] = {s_din[1:0], bs[s_r[2:0]][7:0]};", "if (s_a[0]) bs[s_r[2:0]] = {s_din[1:0], bs[s_r[2:0]][7:0]};"),
 ("sub_odd_uses_old_bank", "else         bs[s_r[2:0]] = {bs[s_r[2:0]][9:8], s_din};", "else         bs[s_r[2:0]] = {bank_s[s_r[2:0]][9:8], s_din};"),
 ("subres_bit1", "3'd0: sr = m_din[0];", "3'd0: sr = m_din[1];"),
 ("main_ack_wrong_reg", "3'd3: im = 1'b0;", "3'd2: im = 1'b0;"),
 ("main_firq_ack_missing", "3'd4: fm = 1'b0;", "3'd4: ;"),
 ("fa00_sets_main_firq", "3'd5: fs = 1'b1;", "3'd5: fm = 1'b1;"),
 ("fc00_no_page_bits", "3'd6: bs[7] = {2'b11, m_din};", "3'd6: bs[7] = {2'b00, m_din};"),
 ("sub_can_subres", "                3'd1: kick[1] = 1'b1;", "                3'd0: sr = s_din[0];\n                3'd1: kick[1] = 1'b1;"),
 ("sub_kick_as_main", "3'd1: kick[1] = 1'b1;", "3'd1: kick[0] = 1'b1;"),
 ("sub_ack_clears_main", "3'd3: is_ = 1'b0;", "3'd3: im = 1'b0;"),
 ("sub_firq_ack_missing", "3'd4: fs = 1'b0;", "3'd4: ;"),
 ("vblank_level_not_edge", "if (vblank && !vb_q) begin", "if (vblank) begin"),
 ("vblank_sets_main_only", "        is_ = 1'b1;\n    end", "    end"),
 ("raster_level_not_edge", "if (firq_in && !fi_q) fm = 1'b1;", "if (firq_in) fm = 1'b1;"),
 ("raster_ignored", "if (firq_in && !fi_q) fm = 1'b1;", ";"),
 ("reset_bank1_not_ram", "bank_m[i] <= (i == 0 || i == 1) ? 10'h180", "bank_m[i] <= (i == 0) ? 10'h180"),
 ("reset_sub_bank7", "bank_s[i] <= (i == 0) ? 10'h180 : (i == 7) ? 10'h3FF : 10'h000;", "bank_s[i] <= (i == 0) ? 10'h180 : (i == 7) ? 10'h3FE : 10'h000;"),
 ("reset_releases_subs", "        subres    <= 1'b0;", "        subres    <= 1'b1;"),
 ("no_reset_kick", "wdog_kick <= 2'b01;", "wdog_kick <= 2'b00;"),
 ("reset_keeps_irq", "        irq_m     <= 1'b0;\n        irq_s", "        irq_s"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "namco_c117.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("raster", ["raster", "7"]),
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
            first = next((l for l in ls if "MISMATCH" in l or "raster:" in l), ls[0])[:120]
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
