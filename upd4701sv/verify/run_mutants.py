#!/usr/bin/env python3
# run_mutants.py <out dir>: single-point RTL bugs, each must FAIL 2 M clocks of lockstep (seed 1)
import os, subprocess, sys
out = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, '../rtl/upd4701sv.sv')).read()
M = [("latch on rising /CS", "if (!cs_n && cs_q) begin", "if (cs_n && !cs_q) begin"),
     ("count ignores reset", "if (x_stb && !resetx && x_d != 12'd0)", "if (x_stb && x_d != 12'd0)"),
     ("CF set with /CS low", "begin nx = x + x_d; if (cs_q) ncf = 1'b0; end", "begin nx = x + x_d; ncf = 1'b0; end"),
     ("start on falling reset", "if (resetx && !rx_q) sx <= x;", "if (!resetx && rx_q) sx <= x;"),
     ("no any-switch bit", "lsw <= {nsw != 3'd0, nsw};", "lsw <= {1'b0, nsw};"),
     ("zero delta counts", "if (y_stb && !resety && y_d != 12'd0)", "if (y_stb && !resety)"),
     ("U/L swapped", "assign d    = ul_q ? dw[15:8] : dw[7:0];", "assign d    = ul_q ? dw[7:0] : dw[15:8];"),
     ("CF kept on latch", "            ncf = 1'b1;\n", "")]
V = '/usr/local/share/verilator/include'
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i); os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'upd4701sv.sv'); open(rtl, 'w').write(src.replace(a, b))
    ok = subprocess.run(['verilator', '--cc', '--build', '-j', '2', '-Wno-fatal', '--top-module', 'upd4701sv', '-Mdir', d, rtl],
                        capture_output=True).returncode == 0 and \
         subprocess.run(['make', '-s', '-C', d, '-f', 'Vupd4701sv.mk', 'verilated.o'], capture_output=True).returncode == 0 and \
         subprocess.run(['g++', '-std=c++20', '-O2', '-I' + here, '-I' + d, '-I' + V, '-I' + V + '/vltstd', '-faligned-new',
                         '-Wno-attributes', '-o', d + '/tb', os.path.join(here, 'tb_upd4701.cpp'), d + '/Vupd4701sv__ALL.a',
                         d + '/verilated.o', '-lpthread'], capture_output=True).returncode == 0
    r = subprocess.run([d + '/tb', 'rand', '2000000', '1'], capture_output=True) if ok else None
    hit = ok and r.returncode != 0; caught += hit
    print('mutant %02d %-26s %s' % (i, name, 'caught' if hit else ('BUILD FAILED' if not ok else 'MISSED')))
print('run_mutants: %d / %d caught' % (caught, len(M))); sys.exit(0 if caught == len(M) else 1)
