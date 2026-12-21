#!/usr/bin/env python3
# usage: python3 -B -I run_roms.py <MODEL> <PHASE> [name-substring ...]
# Runs the test-ROM list on the harness built by run_nes_build.sh (built here if missing), one ROM at a time.
# ROMs are read in place from the owner-approved test-ROM folder (never copied).  Output: one line per ROM + full logs.
import os, subprocess, sys, time
R = '/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes'
T = '/Work/Projects/verilator_local_files/rp2c0xsv/testroms/nes-test-roms-master'
S = '/Work/Projects/verilator_local_files/rp2c0xsv/nes'
model, phase = sys.argv[1], sys.argv[2]
want = sys.argv[3:]
def L(d, names, frames=1800): return [(f'{d}/{n}', frames) for n in names]
LIST = (
  L('ppu_vbl_nmi/rom_singles', ['01-vbl_basics','02-vbl_set_time','03-vbl_clear_time','04-nmi_control','05-nmi_timing','06-suppression','07-nmi_on_timing','08-nmi_off_timing','09-even_odd_frames','10-even_odd_timing']) +
  L('vbl_nmi_timing', ['1.frame_basics','2.vbl_timing','3.even_odd_frames','4.vbl_clear_timing','5.nmi_suppression','6.nmi_disable','7.nmi_timing']) +
  L('sprite_hit_tests_2005.10.05', ['01.basics','02.alignment','03.corners','04.flip','05.left_clip','06.right_edge','07.screen_bottom','08.double_height','09.timing_basics','10.timing_order','11.edge_timing']) +
  L('sprite_overflow_tests', ['1.Basics','2.Details','3.Timing','4.Obscure','5.Emulator']) +
  L('ppu_open_bus', ['ppu_open_bus']) + L('ppu_read_buffer', ['test_ppu_read_buffer'], 2400) +
  L('oam_read', ['oam_read']) + L('oam_stress', ['oam_stress'], 3600) +
  L('blargg_ppu_tests_2005.09.15b', ['palette_ram','power_up_palette','sprite_ram','vbl_clear_time','vram_access']) +
  L('nmi_sync', ['demo_ntsc'], 600) + L('scanline', ['scanline'], 600) +
  L('full_palette', ['full_palette','full_palette_smooth','flowing_palette'], 600) +
  L('sprdma_and_dmc_dma', ['sprdma_and_dmc_dma','sprdma_and_dmc_dma_512'], 1200) +
  L('cpu_interrupts_v2/rom_singles', ['1-cli_latency','2-nmi_and_brk','3-nmi_and_irq','4-irq_and_dma','5-branch_delays_irq']) +
  L('ppu_vbl_nmi', ['ppu_vbl_nmi'], 3600) +
  L('MMC1_A12', ['mmc1_a12']) +
  L('mmc3_test_2/rom_singles', ['1-clocking','2-details','3-A12_clocking','4-scanline_timing','5-MMC3','6-MMC3_alt'])
)
exe = f'{S}/m{model}p{phase}/nes_tb'
tag = os.environ.get('NES_TAG', '')
if not os.path.exists(exe):
    subprocess.run([f'{R}/run_nes_build.sh', model, phase], check=True)
os.makedirs(f'{S}/logs', exist_ok=True)
for name, frames in LIST:
    if want and not any(w in name for w in want): continue
    t0 = time.time()
    extra = ['+mmc3alt=1'] if 'MMC3_alt' in name else []      # mmc3_test_2/6: the alternate MMC3 revision (readme)
    p = subprocess.run([exe, f'+rom={T}/{name}.nes', f'+frames={frames}', '+quiet'] + extra + os.environ.get('NES_ARGS', '').split(), capture_output=True, text=True)
    out = p.stdout + p.stderr
    open(f'{S}/logs/m{model}p{phase}{tag}_{name.replace("/", "_")}.txt', 'w').write(out)
    res = [l for l in out.splitlines() if l.startswith('RESULT')]
    if res and res[0].startswith('RESULT SCREEN'):
        scr = out.split('---- screen')[-1]
        if 'PASSED' in scr: res = ['RESULT PASS (screen)']
        elif 'FAILED' in scr: res = ['RESULT FAIL (screen) ' + scr.split('FAILED')[1].split()[0] if len(scr.split('FAILED')[1].split()) else 'RESULT FAIL (screen)']
        elif 'blargg_ppu' in name and scr.split()[2:3] and scr.split()[2].startswith('$'):
            code = scr.split()[2]                       # blargg_ppu_tests readme: result code 1 = all tests passed
            res = ['RESULT PASS (code $01)' if code == '$01' else 'RESULT FAIL (code %s)' % code]
        else: res = ['RESULT SCREEN-ONLY: ' + ' '.join(scr.split()[3:9])]
    fr = [l for l in out.splitlines() if l.startswith('frames=')]
    print(f'{name:55s} {res[0] if res else "NO RESULT rc=%d" % p.returncode:34s} {fr[0].split()[0] if fr else ""} {time.time()-t0:5.0f}s', flush=True)
