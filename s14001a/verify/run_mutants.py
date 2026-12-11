#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/s14001a.sv (asserted to match exactly once), built into its own model
# and run through: directed, 5 M random clocks. CAUGHT = any run exits non-zero. The unmodified control must pass.
# Equivalent mutants found and dropped (2026-12-02): keeping len[1:0] at a repeat reload (always 00 there: the carry
# just cleared them); a START level instead of edge, and START tests in IDLE / DELAY (a START edge already forces
# WORDWAIT, so those states never see START high).
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "s14001a.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("mux_little_endian", "wire [1:0] delta   = rom_q[{~dadr, 1'b1} -: 2];", "wire [1:0] delta   = rom_q[{dadr, 1'b1} -: 2];"),
 ("no_mirror_addr", "wire [1:0] dadr    = (voiced2 && mirror) ? (dar_lo2[1:0] ^ 2'b11) : dar_lo2[1:0];", "wire [1:0] dadr    = dar_lo2[1:0];"),
 ("dold_reset_1", "? 2'd2 : dold2;", "? 2'd1 : dold2;"),
 ("tab_row00", "4'b00_00, 4'b00_01: inc_tab = 2'd3;", "4'b00_00, 4'b00_01: inc_tab = 2'd1;"),
 ("tab_row11", "4'b11_00, 4'b11_01: inc_tab = 2'd1;", "4'b11_00, 4'b11_01: inc_tab = 2'd3;"),
 ("mirror_no_swap", "inc_tab(dold_in, delta) : inc_tab(delta, dold_in);", "inc_tab(delta, dold_in) : inc_tab(delta, dold_in);"),
 ("add_mirror_sense", "(dold_in < 2'd2) : (delta >= 2'd2);", "(dold_in >= 2'd2) : (delta >= 2'd2);"),
 ("no_first_mirror_zero", "wire [1:0] incr     = (voiced2 && pp_start && mirror) ? 2'd0 : inc_raw;", "wire [1:0] incr     = inc_raw;"),
 ("no_clamp", "wire [3:0] sum_c    = sum[4] ? 4'd15 : sum[3:0];", "wire [3:0] sum_c    = sum[3:0];"),
 ("silence_bit0", "(voiced2 && ppq[1])) ? 4'd7", "(voiced2 && ppq[0])) ? 4'd7"),
 ("pp_start_no_rest", "wire [3:0] lout     = (ppq == 2'd0 && pp_start) ? 4'd7 : out2;", "wire [3:0] lout     = out2;"),
 ("rep_carry_short", "cy_rep   <= (dar_lo1 == 5'h1F) && (len1[3:0] == 4'hF);", "cy_rep   <= (dar_lo1 == 5'h1F) && (len1[2:0] == 3'h7);"),
 ("len_carry_6bit", "cy_len   <= (dar_lo1 == 5'h1F) && (len1 == 7'h7F);", "cy_len   <= (dar_lo1 == 5'h1F) && (len1[5:0] == 6'h3F);"),
 ("word_shift", "dh = {5'd0, word[5:2]};", "dh = {4'd0, word[5:1]};"),
 ("cwarmsb_step2", "dl       = dar_lo1 + 5'd4;", "dl       = dar_lo1 + 5'd2;"),
 ("cwarlsb_low_nibble", "cwar1   <= cwar2 | {12'd0, rom_q[7:4]};", "cwar1   <= cwar2 | {12'd0, rom_q[3:0]};"),
 ("darmsb_no_shift", "dar_hi1 <= {rom_q, 1'b0};", "dar_hi1 <= {1'b0, rom_q};"),
 ("ctrl_voiced_bit", "voiced1  <= rom_q[6];", "voiced1  <= rom_q[5];"),
 ("ctrl_len_noshift", "len1     <= {rom_q[4:0], 2'b00};", "len1     <= {2'b00, rom_q[4:0]};"),
 ("repeat_no_reload", "ln = {ln[6:4], xrep1, ln[1:0] & 2'b00};", "ln = {ln[6:4], 2'b00, ln[1:0] & 2'b00};"),
 ("unvoiced_no_advance", "if (!voiced2 && cy_dar) dh = dh + 9'd1;", "if (!voiced2 && cy_dar) dh = dh;"),
 ("mirror_addr_from_old_len", "ra = (voiced2 && ln[0])", "ra = (voiced2 && len1[0])"),
 ("stop_ignored", "else if (stop2 && cy_len)   nx = S_DELAY;", "else if (1'b0)   nx = S_DELAY;"),
 ("darmsb_addr_dar", "radr1  <= (!start_q && !stop2 && cy_len) ? cwar1 : {4'd0, dh, ra};", "radr1  <= {4'd0, dh, ra};"),
 ("idle_busy_stays", "                        busy1 <= 1'b0;", "                        busy1 <= busy1;"),
 ("start_edge_ignored", "if (start && !start_q) state1 <= S_WORDWAIT;", "if (1'b0) state1 <= S_WORDWAIT;"),
 ("wordwait_new_start", "state1  <= start_q ? S_WORDWAIT : S_CWARMSB;", "state1  <= start ? S_WORDWAIT : S_CWARMSB;"),
 ("delay_sticks", "state1 <= start_q ? S_WORDWAIT : S_IDLE;", "state1 <= start_q ? S_WORDWAIT : S_DELAY;"),
 ("phase2_out_from_play", "                out2     <= out1;", "                out2     <= out2;"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "s14001a.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

def runs(exe):
    for args in (["directed", "1"], ["rand", "5000000", "3"]):
        if subprocess.run(["nice", "-n", "19", exe] + args, capture_output=True).returncode != 0:
            return True
    return False

def one(m):
    name, a, b = m
    assert rtl.count(a) == 1, f"{name}: pattern matches {rtl.count(a)} times"
    exe, log = build(name, rtl.replace(a, b))
    if exe is None:
        return name, "BUILD-FAIL " + log
    return name, "CAUGHT" if runs(exe) else "MISSED"

exe, log = build("control", rtl)
assert exe and not runs(exe), "control failed: " + log
with cf.ThreadPoolExecutor(4) as ex:
    res = list(ex.map(one, M))
for n, r in res:
    print(f"{r:8s} {n}")
caught = sum(r == "CAUGHT" for _, r in res)
print(f"{caught} / {len(M)} caught")
sys.exit(0 if caught == len(M) else 1)
