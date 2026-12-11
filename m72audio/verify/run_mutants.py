#!/usr/bin/env python3
# run_mutants.py <chip dir> <out dir>: single-point RTL bugs; each mutant is built on its own and must FAIL the
# 2 M-step lockstep (seed 1).
import os, subprocess, sys
chip, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(chip, 'rtl/m72audio.sv')).read()
M = [
    ("shisen shift 1 not 2",       "mode == 2'd1 ? 3'd2", "mode == 2'd1 ? 3'd1"),
    ("rtype2 shift 4 not 5",       "mode == 2'd2 ? 3'd5", "mode == 2'd2 ? 3'd4"),
    ("poundfor shift 5 not 4",     "mode == 2'd3 ? 3'd4", "mode == 2'd3 ? 3'd5"),
    ("high byte on offs bit 0",    "offs == 2'd1 ? {din, down[7:0]}", "offs[0] ? {din, down[7:0]}"),
    ("bytes swapped",              "offs == 2'd1 ? {din, down[7:0]} : {down[15:8], din}", "offs == 2'd1 ? {down[15:8], din} : {din, down[7:0]}"),
    ("upper bits kept",            "wire [AW-1:0]  up   = {{(AW-16){1'b0}}, fld} << sh;", "wire [AW-1:0]  up   = {down_w[AW-1:16], fld} << sh;"),
    ("poundfor end not ignored",   "if (addr_wr && !(mode == 2'd3 && offs[1])) addr <= up;", "if (addr_wr) addr <= up;"),
    ("sample_w no increment",      "            addr   <= addr + 1'b1;\n", ""),
    ("start ignored",              "if (start_wr) addr <= start;", "if (1'b0) addr <= start;"),
    ("DAC not latched",            "            dac    <= din;\n", ""),
    ("sample sign not flipped",    "assign sample = {~dac[7], dac[6:0], 8'h00};", "assign sample = {dac, 8'h00};"),
    ("dout from wrong port",       "assign dout   = rom_d;", "assign dout   = din;"),
    ("ready always",               "assign ready  = rom_ok;", "assign ready  = 1'b1;"),
]
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'm72audio.sv')
    open(rtl, 'w').write(src.replace(a, b))
    r = subprocess.run(['make', '-s', '-C', os.path.dirname(os.path.abspath(__file__)), 'build', 'RTL=' + rtl, 'OUT=' + d],
                       capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED' % (i, name)); continue
    r = subprocess.run([os.path.join(d, 'obj/Vm72audio'), 'rand', '2000000', '1'], capture_output=True, text=True)
    ok = r.returncode != 0
    caught += ok
    print('mutant %02d %-28s %s' % (i, name, 'caught' if ok else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(M)))
sys.exit(0 if caught == len(M) else 1)
