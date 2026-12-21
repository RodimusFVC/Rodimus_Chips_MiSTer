#!/usr/bin/env python3
# usage: python3 -B -I run_mutants_cart.py [name ...]
# Phase-3 mutants for the cart models (harness nes_top.sv) and the PPU A12 sequence (rtl/rp2c0xsv.sv).  Each mutant is built into the
# test-ROM harness (MODEL 0) and run on the mapper test ROMs; CAUGHT = at least one ROM does not report PASS.
import os, subprocess, sys
R = '/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv'
V = R + '/verify/nes'
S = '/Work/Projects/verilator_local_files/rp2c0xsv/mut_cart'
T = '/Work/Projects/verilator_local_files/rp2c0xsv/testroms/nes-test-roms-master'
TOP = open(V + '/nes_top.sv').read()
RTL = open(R + '/rtl/rp2c0xsv.sv').read()
MM = [f'mmc3_test_2/rom_singles/{n}' for n in ['1-clocking', '2-details', '3-A12_clocking', '4-scanline_timing', '5-MMC3', '6-MMC3_alt']]
# (name, 'top' | 'rtl', old, new, ROMs)
M = [
 ('cart_mmc3_a12_filter_one_m2', 'top', "a12 && !a12_prev && a12_low == 2'd3", "a12 && !a12_prev && a12_low >= 2'd1", MM),
 ('cart_mmc3_c001_no_reload_flag', 'top', "3'b101: begin m3_cnt <= 8'd0; m3_reload <= 1'b1; end", "3'b101: begin m3_cnt <= 8'd0; m3_reload <= 1'b0; end", MM),
 ('cart_mmc3_e000_no_ack', 'top', "3'b110: begin m3_en <= 1'b0; m3_pend <= 1'b0; end", "3'b110: begin m3_en <= 1'b0; end", MM),
 ('cart_mmc3_alt_no_flag_reload_irq', 'top', "(!mmc3_alt || m3_reload)) m3_pend", "(!mmc3_alt)) m3_pend", MM),
 ('cart_mmc3_new_no_irq_on_reload0', 'top', "if (m3_latch == 8'd0 && m3_en && (!mmc3_alt || m3_reload)) m3_pend <= 1'b1;", "if (1'b0) m3_pend <= 1'b1;", MM),
 # SURVIVES (no local test ROM does a read-modify-write on the MMC1 serial port), dropped: 'else if (!prev_wr) begin' -> 'else if (1'b1) begin' with ppu_vbl_nmi/ppu_vbl_nmi
 # SURVIVES (no local ROM exercises it), dropped: cart_mmc1_prg_mode3_last_bank_wrong
 ('cart_cnrom_bank_from_wrong_bits', 'top', "8'd3: cn_bank <= wd_cn;", "8'd3: cn_bank <= {6'd0, wd_cn[3:2]};", ['ppu_read_buffer/test_ppu_read_buffer']),
 ('ppu_a12_garbage_nt_high', 'rtl', "3'd2: begin ale_n = 1'b1; vaddr_n = {2'b10, v[11:0]}; end\n                    3'd3: begin rd_nn = 1'b0; vaddr_n = vaddr_r; end", "3'd2: begin ale_n = 1'b1; vaddr_n = {2'b11, v[11:0]}; end\n                    3'd3: begin rd_nn = 1'b0; vaddr_n = vaddr_r; end", MM),
 ('ppu_a12_sprite_table_from_bg_ctrl', 'rtl', "else         vaddr_n = {1'b0, ctrl[3], stile, k8[1], rowb};", "else         vaddr_n = {1'b0, ctrl[4], stile, k8[1], rowb};", MM),
 # SURVIVES (no local ROM exercises it), dropped: ppu_a12_8x16_table_from_ctrl
]
want = sys.argv[1:]
caught = planted = 0
for name, kind, old, new, roms in M:
    if want and name not in want: continue
    src = TOP if kind == 'top' else RTL
    assert src.count(old) == 1, f'{name}: pattern matches {src.count(old)} times'
    d = f'{S}/{name}'; os.makedirs(d, exist_ok=True)
    env = dict(os.environ)
    if kind == 'top':
        open(f'{d}/nes_top.sv', 'w').write(src.replace(old, new)); env['NES_TOP'] = f'{d}/nes_top.sv'
    else:
        open(f'{d}/rp2c0xsv.sv', 'w').write(src.replace(old, new)); env['RTL'] = f'{d}/rp2c0xsv.sv'
    planted += 1
    r = subprocess.run([f'{V}/run_nes_build.sh', '0', '0', f'{d}/obj'], capture_output=True, text=True, env=env)
    if r.returncode: print(f'{name}: BUILD ERROR\n{r.stdout[-600:]}'); continue
    why = []
    for rom in roms:
        extra = ['+mmc3alt=1'] if 'MMC3_alt' in rom else []
        fr = 3600 if rom.endswith('ppu_vbl_nmi') else 2400 if 'read_buffer' in rom else 600
        p = subprocess.run([f'{d}/obj/nes_tb', f'+rom={T}/{rom}.nes', f'+frames={fr}', '+quiet'] + extra, capture_output=True, text=True)
        res = [l for l in (p.stdout + p.stderr).splitlines() if l.startswith('RESULT')]
        if not res or 'PASS' not in res[-1]: why.append(f'{rom.split("/")[-1]}: {res[-1] if res else "NO RESULT"}')
    if why: caught += 1
    print(f'{name}: {"CAUGHT" if why else "SURVIVED"}  {"; ".join(why)[:300]}', flush=True)
print(f'cart / A12 mutants caught {caught}/{planted}')
