#!/usr/bin/env python3
# usage: python3 -B -I run_mutants_dma.py [name ...]   plants bugs into scratch copies of rtl/rp2a03.sv, runs run_dma.sh on each
import os, subprocess, sys
R = '/Work/Projects/Rodimus_Chips_MiSTer/rp2a03'
RTL = R + '/rtl/rp2a03.sv'
S = '/Work/Projects/verilator_local_files/rp2c0xsv/dma_mut'
SRC = open(RTL).read()
M = [
 ('dma_get_put_swapped', "wire oam_get    = oam_run && !dma_fetch && !cyc_put && !oam_have;", "wire oam_get    = oam_run && !dma_fetch && cyc_put && !oam_have;"),
 ('dma_no_alignment', "wire oam_get    = oam_run && !dma_fetch && !cyc_put && !oam_have;", "wire oam_get    = oam_run && !dma_fetch && !oam_have;"),
 ('dma_halts_on_writes', "wire oam_halt   = oam_pend && t65_o.rw;", "wire oam_halt   = oam_pend;"),
 ('dma_first_page_wins', "oam_page <= t65_o.dout;           // a second", "if (!oam_pend) oam_page <= t65_o.dout;           // a second"),
 ('dma_ignores_dmc_priority', "wire oam_get    = oam_run && !dma_fetch &&", "wire oam_get    = oam_run &&"),
 ('dma_put_data_from_cpu', "assign ext_dout = oam_put ? oam_byte : t65_o.dout;", "assign ext_dout = t65_o.dout;"),
 ('dma_we_strobe_on_get', "assign oam_dma_we   = oam_put;", "assign oam_dma_we   = oam_get;"),
 # dropped (survives): the DMC fetch alignment only moves the DMC cycles by one inside 513..520 and the get/put
 # handshake (oam_have) re-synchronises; no check of the bench can distinguish it. Not a model of anything on the pins.
 # ('dma_dmc_always_aligns', "2'd1: dma_st <= ((DMC_DMA_DOC || oam_run) && cyc_put) ? 2'd3 : 2'd2;", "2'd1: dma_st <= 2'd2;"),
 # phase 3: DMC DMA inside OAM DMA must cost 2 cycles (wiki); these two move the DMC get onto the wrong cycle type / drop the OAM stall
 ('dma_dmc_fetch_on_put_when_oam', "2'd1: dma_st <= ((DMC_DMA_DOC || oam_run) && cyc_put) ? 2'd3 : 2'd2;", "2'd1: dma_st <= ((DMC_DMA_DOC || oam_run) && !cyc_put) ? 2'd3 : 2'd2;"),
 ('dma_dmc_never_aligns', "2'd1: dma_st <= ((DMC_DMA_DOC || oam_run) && cyc_put) ? 2'd3 : 2'd2;", "2'd1: dma_st <= 2'd3;"),
 # (equivalent, dropped: removing !dma_fetch from oam_put changes nothing, the DMC get is always on a get cycle while OAM DMA runs)
 ('dma_short_count', "if (oam_cnt == 8'hFF) oam_run <= 1'b0;", "if (oam_cnt == 8'hFE) oam_run <= 1'b0;"),
]
# DMC_DMA_DOC mutants (run with the doc1 bench: -GDOC=1 -GPUT=1, tb arg 'doc1'); the 4th field marks them
M += [(n, o, w, 'doc1') for n, o, w in [
 ('doc_reload_retry_only_on_put', "(cyc_put || rl_try)", "cyc_put"),
 ('doc_load_waits_swapped', "ld_wait <= cyc_put ? 3'd2 : 3'd3;", "ld_wait <= cyc_put ? 3'd3 : 3'd2;"),
 ('doc_load_attempt_like_reload', "(ld_arm ? ld_wait == 3'd0 : (cyc_put || rl_try))", "(cyc_put || rl_try)"),
 ('doc_halts_on_write_cycles', "dmc_req && t65_o.rw && (ld_arm", "dmc_req && (ld_arm"),
 ('doc_standalone_always_aligns', "((DMC_DMA_DOC || oam_run) && cyc_put)", "(oam_run && cyc_put)"),
]]
# needs PUT_INIT = 0: with PUT_INIT = 1 the reload request is always first visible on a put cycle, so "any cycle" is indistinguishable
M += [('doc_reload_halts_on_any_cycle', "(cyc_put || rl_try)", "1'b1", 'doc0')]
want = sys.argv[1:]
caught = planted = 0
for ent in M:
    name, old, new = ent[:3]; mode = ent[3] if len(ent) > 3 else ''
    if want and name not in want: continue
    assert SRC.count(old) == 1, f'{name}: pattern matches {SRC.count(old)} times'
    d = f'{S}/{name}'; os.makedirs(d, exist_ok=True)
    open(f'{d}/rp2a03.sv', 'w').write(SRC.replace(old, new))
    planted += 1
    env = dict(os.environ, EXTRA_G='-GDOC=1 -GPUT=' + mode[3]) if mode else os.environ
    r = subprocess.run([f'{R}/verify/run_dma.sh', f'{d}/rp2a03.sv', f'{d}/obj'] + ([mode] if mode else []), capture_output=True, text=True, env=env)
    out = r.stdout + r.stderr
    ok = 'BUILD' not in out and 'rror' not in out.split('rp2a03 DMA bench')[0][-300:] if 'rp2a03 DMA bench' in out else False
    fails = [l for l in out.splitlines() if 'FAIL' in l]
    status = 'CAUGHT' if (r.returncode != 0 and 'rp2a03 DMA bench' in out) else ('BUILD ERROR' if 'rp2a03 DMA bench' not in out else 'SURVIVED')
    if status == 'CAUGHT': caught += 1
    print(f'{name}: {status}  {fails[0].strip() if fails else out[-200:]}', flush=True)
print(f'dma mutants caught {caught}/{planted}')
