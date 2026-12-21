#!/usr/bin/env python3
# usage: python3 -B -I run_mutants.py [name ...]
# Plants bugs into a scratch copy of rtl/rp2c0xsv.sv, rebuilds the bench (one build at a time) and runs
# `timing` (full, MODEL 0/1 only) + `directed`. A mutant is CAUGHT if any mismatch/fail is reported or the bench exits non-zero.
import os, re, subprocess, sys
V = '/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify'
RTL = '/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/rtl/rp2c0xsv.sv'
S = '/Work/Projects/verilator_local_files/rp2c0xsv/mut'
SRC = open(RTL).read()
# (name, model, old, new)
M = [
 ('vbl_set_dot_late', 0, "if (line_n == vbl9 && dot_n == 9'd1) begin\n                if (!supp)", "if (line_n == vbl9 && dot_n == 9'd2) begin\n                if (!supp)"),
 ('vbl_clear_dot_late', 0, "if (line_n == pre9 && dot_n == 9'd1) begin\n                vbl_n = 1'b0;", "if (line_n == pre9 && dot_n == 9'd2) begin\n                vbl_n = 1'b0;"),
 ('coarse_x_dot_328_to_329', 0, "dot_n == 9'd328 || dot_n == 9'd336", "dot_n == 9'd329 || dot_n == 9'd336"),
 ('y_inc_dot_255', 0, "if (dot_n == 9'd256) begin\n                    if (v_n[14:12] != 3'd7)", "if (dot_n == 9'd255) begin\n                    if (v_n[14:12] != 3'd7)"),
 ('hori_copy_drops_nt_bit', 0, "v_n[10] = t[10]; v_n[4:0] = t[4:0];\n                    vevt_n[2]", "v_n[4:0] = t[4:0];\n                    vevt_n[2]"),
 ('vert_copy_ends_303', 0, "dot_n >= 9'd280 && dot_n <= 9'd304", "dot_n >= 9'd280 && dot_n <= 9'd303"),
 ('sprite0_hit_at_x255', 0, "x_pix != 8'd255 &&\n", "1'b1 &&\n"),
 ('overflow_bug_fixed', 0, "oam_addr_n = {oam_addr[7:2] + 6'd1, oam_addr[1:0] + 2'd1};\n                                    if (wrap_f) begin ev_mode_n = M_DONE", "oam_addr_n = {oam_addr[7:2] + 6'd1, oam_addr[1:0]};\n                                    if (wrap_f) begin ev_mode_n = M_DONE"),
 ('bg_left_clip_ignored', 0, "(x_pix >= 8'd8 || mask[1])) begin", "(x_pix >= 8'd8 || 1'b1)) begin"),
 ('odd_skip_on_rgb', 1, "model_e == 3'd0 && odd_r && rend", "odd_r && rend"),
 ('c05_reg_swap_inverted', 3, "a[0] ^ ~(a[1] | a[2])", "a[0] ^ (a[1] | a[2])"),
 ('palette_read_greyscale_mask', 0, "pal[pidx] & (mask[0] ? 6'h30 : 6'h3F)", "pal[pidx]"),
 ('nmi_delay_two', 0, "NMI_DELAY      = 0,", "NMI_DELAY      = 2,"),
 ('oamaddr_not_zeroed_257_320', 0, "if (dot_n >= 9'd257 && dot_n <= 9'd320) begin\n                    oam_addr_n = 8'd0;", "if (dot_n >= 9'd257 && dot_n <= 9'd320) begin\n                    oam_addr_n = oam_addr;"),
 ('sprite16_range_as_8x16_wrong', 0, "ctrl[5] ? (diff9[7:4] == 4'd0)", "ctrl[5] ? (diff9[7:3] == 5'd0)"),
 ('sprite_priority_inverted', 0, "else if (!sel_prio)", "else if (sel_prio)"),
 ('warmup_off', 0, "WARMUP         = 1,", "WARMUP         = 0,"),
 # ---- phase 2: A12 sequence, read race, CPU access instant
 ('a12_sprite_table_from_bg', 0, "else         vaddr_n = {1'b0, ctrl[3], stile, k8[1], rowb};", "else         vaddr_n = {1'b0, ctrl[4], stile, k8[1], rowb};"),
 ('a12_bg_table_from_sprite', 0, "ale_n = 1'b1; vaddr_n = {1'b0, ctrl[4], nt_byte_n, 1'b0, v[14:12]};\n                        if", "ale_n = 1'b1; vaddr_n = {1'b0, ctrl[3], nt_byte_n, 1'b0, v[14:12]};\n                        if"),
 ('a12_dummy_nt_fetch_table', 0, "vaddr_n = {1'b0, ctrl[4], nt_byte_n, 1'b0, v[14:12]};     // 'BG lsbit", "vaddr_n = {1'b0, ctrl[3], nt_byte_n, 1'b0, v[14:12]};     // 'BG lsbit"),
 ('a12_8x16_table_from_ctrl', 0, "vaddr_n = {1'b0, stile[0], stile[7:1], half, k8[1], rowb};", "vaddr_n = {1'b0, ctrl[3], stile[7:1], half, k8[1], rowb};"),
 ('race_window_dot1', 0, "if (line_r == vbl9 && dot_r == 9'd0) supp_n = 1'b1;", "if (line_r == vbl9 && dot_r == 9'd1) supp_n = 1'b1;"),
 ('read_data_not_held', 0, "(EXEC_HIGH != 0 && acc_cnt > EXEC_HIGH[2:0]) ? rd_hold : rd_v", "(1'b0 && acc_cnt > EXEC_HIGH[2:0]) ? rd_hold : rd_v"),
 ('exec_one_tick_late', 0, "EXEC_HIGH      = 1,", "EXEC_HIGH      = 2,"),
 ('bg_select_off_by_one', 0, "bsel = 4'd15 - {1'b0, fx};", "bsel = 4'd14 - {1'b0, fx};"),
 ('bg_attr_one_tile_ahead', 0, "bgpal = {at_hi[bsel], at_lo[bsel]};", "bgpal = {at_hi[bsel - 4'd1], at_lo[bsel - 4'd1]};"),
 ('mask_delay_three', 0, "MASK_DELAY     = 1,", "MASK_DELAY     = 3,"),
 # ---- 2026-12-19: CHR look-ahead (la_addr / la_valid / la_cpu / cpu_rd)
 ('la_bg_lo_announced_as_hi', 0, "la_addr_n = {1'b0, ctrl[4], nt_byte_n, 1'b0, v[14:12]}; ann_lo_n", "la_addr_n = {1'b0, ctrl[4], nt_byte_n, 1'b1, v[14:12]}; ann_lo_n"),
 ('la_sprite_hi_announced_as_lo', 0, "{1'b0, ctrl[3], stile, 1'b1, rowb};\n                        ann_hi_n", "{1'b0, ctrl[3], stile, 1'b0, rowb};\n                        ann_hi_n"),
 ('la_no_late_reannounce', 0, "if (vaddr_n != ann_lo) begin la_valid_n = 1'b1;", "if (1'b0) begin la_valid_n = 1'b1;"),
 ('la_cpu_rd_never', 0, "begin rd_nn = 1'b0; cpu_rd_n = 1'b1; end", "begin rd_nn = 1'b0; cpu_rd_n = 1'b0; end"),
 ('la_v_change_not_announced', 0, "if (!nfetch && !la_valid_n && v_n[13:0] != la_vlast) begin", "if (1'b0) begin"),
]
ROMS = '/Work/Projects/verilator_local_files/rp2c0xsv/testroms/nes-test-roms-master'
NES_CHECK = {'mask_delay_three': ('-GMASK_DELAY=3', 'ppu_vbl_nmi/rom_singles/10-even_odd_timing')}
want = sys.argv[1:]
env = dict(os.environ, RP2_VERIFY_DIR=V)
caught = planted = 0
for name, model, old, new in M:
    if want and name not in want: continue
    n = SRC.count(old)
    assert n == 1, f'{name}: pattern matches {n} times'
    d = f'{S}/{name}'
    os.makedirs(d, exist_ok=True)
    open(f'{d}/rp2c0xsv.sv', 'w').write(SRC.replace(old, new))
    planted += 1
    r = subprocess.run([f'{V}/run_build.sh', str(model), f'{d}/obj', d], capture_output=True, text=True)
    if r.returncode:
        print(f'{name}: BUILD ERROR\n{r.stdout[-500:]}{r.stderr[-500:]}'); continue
    exe = f'{d}/obj/tb_{model}'
    why = []
    runs = (['timing'] if model <= 1 else None), ['directed']      # full timing suite (16 scenarios): quick misses rare modes
    for args in runs:
        if not args: continue
        p = subprocess.run([exe] + args, capture_output=True, text=True, env=env)
        out = p.stdout + p.stderr
        mm = re.findall(r'(\d+) mismatches', out); ff = re.findall(r'(\d+) fail', out)
        if any(int(x) for x in mm): why.append(f'{args[0]}: {mm[-1]} mismatches')
        if any(int(x) for x in ff): why.append(f'{args[0]}: {ff[-1]} fail')
        if p.returncode and not why: why.append(f'{args[0]}: rc={p.returncode}')
    # phase-2: mutants the doc bench cannot see are caught by a test ROM instead (nes harness, parameter override)
    if not why and name in NES_CHECK:
        gflag, rom = NES_CHECK[name]
        od = f'{S}/{name}/nes'
        env2 = dict(os.environ, EXTRA_G=gflag)
        r = subprocess.run([f'{V}/nes/run_nes_build.sh', '0', '0', od], capture_output=True, text=True, env=env2)
        if r.returncode: print(f'{name}: NES BUILD ERROR\n{r.stdout[-500:]}'); continue
        p = subprocess.run([f'{od}/nes_tb', f'+rom={ROMS}/{rom}.nes', '+frames=400', '+quiet'], capture_output=True, text=True)
        res = [l for l in (p.stdout + p.stderr).splitlines() if l.startswith('RESULT')]
        if res and 'PASS' not in res[-1]: why.append(f'test ROM {rom}: {res[-1]}')
    if why: caught += 1
    print(f'{name} (MODEL {model}): {"CAUGHT" if why else "SURVIVED"}  {"; ".join(why)}', flush=True)
print(f'mutants caught {caught}/{planted}')
