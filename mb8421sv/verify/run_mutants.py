#!/usr/bin/env python3
# run_mutants.py <out dir>: single-point RTL bugs, each must FAIL 2 M clocks of lockstep (seed 1)
import os, subprocess, sys
out = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, '../rtl/mb8421sv.sv')).read()
M = [("INTR set address", "if (l_we && l_addr == A_R) nr = 1'b1;", "if (l_we && l_addr == A_L) nr = 1'b1;"),
     ("INTL clear missing", "else if (!l_we && l_addr == A_L) nl = 1'b0;", "else if (1'b0) nl = 1'b0;"),
     ("INTL set by right read", "if (r_we && r_addr == A_L) nl = 1'b1;", "if (r_addr == A_L) nl = 1'b1;"),
     ("INTR clear address", "else if (!r_we && r_addr == A_R) nr = 1'b0;", "else if (!r_we && r_addr == A_L) nr = 1'b0;"),
     ("order right before left", "        if (l_acc) begin", "        if (1'b0) begin"),
     ("reset keeps INTL", "        intl <= 1'b0;\n        intr <= 1'b0;", "        intr <= 1'b0;")]
V = '/usr/local/share/verilator/include'
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i); os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'mb8421sv.sv'); open(rtl, 'w').write(src.replace(a, b))
    ok = subprocess.run(['verilator', '--cc', '--build', '-j', '2', '-Wno-fatal', '--top-module', 'tb_top', '-Mdir', d,
                         os.path.join(here, 'tb_top.sv'), rtl], capture_output=True).returncode == 0 and \
         subprocess.run(['make', '-s', '-C', d, '-f', 'Vtb_top.mk', 'verilated.o'], capture_output=True).returncode == 0 and \
         subprocess.run(['g++', '-std=c++20', '-O2', '-I' + here, '-I' + d, '-I' + V, '-I' + V + '/vltstd', '-faligned-new',
                         '-Wno-attributes', '-o', d + '/tb', os.path.join(here, 'tb_mb8421.cpp'), d + '/Vtb_top__ALL.a',
                         d + '/verilated.o', '-lpthread'], capture_output=True).returncode == 0
    r = subprocess.run([d + '/tb', 'rand', '2000000', '1'], capture_output=True) if ok else None
    hit = ok and r.returncode != 0; caught += hit
    print('mutant %02d %-28s %s' % (i, name, 'caught' if hit else ('BUILD FAILED' if not ok else 'MISSED')))
print('run_mutants: %d / %d caught' % (caught, len(M))); sys.exit(0 if caught == len(M) else 1)
