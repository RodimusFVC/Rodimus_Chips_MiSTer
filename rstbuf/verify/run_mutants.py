#!/usr/bin/env python3
# run_mutants.py <chip dir> <out dir>: single-point RTL bugs; each mutant is built on its own and must FAIL the
# 2 M-step lockstep (seed 1).
import os, subprocess, sys
chip, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(chip, 'rtl/rstbuf.sv')).read()
M = [
    ("no latch (combinational)",   "always_ff @(posedge clk) buf_q <= rst ? 3'd0 : in;", "always_comb buf_q = in;"),
    ("line 0 and 1 swapped",       "buf_q <= rst ? 3'd0 : in;", "buf_q <= rst ? 3'd0 : {in[2], in[0], in[1]};"),
    ("int ignores line 2",         "assign int_o  = buf_q != 3'd0;", "assign int_o  = buf_q[1:0] != 2'd0;"),
    ("negative vec OR",         "(8'hFF ^ {2'b00, buf_q, 3'b000})", "(8'hFF | {2'b00, buf_q, 3'b000})"),
    ("positive base C0",           "(8'hC7 | {2'b00, buf_q, 3'b000})", "(8'hC0 | {2'b00, buf_q, 3'b000})"),
    ("bits one place low",         "(8'hFF ^ {2'b00, buf_q, 3'b000})", "(8'hFF ^ {3'b000, buf_q, 2'b00})"),
    ("pos select inverted",        "assign vec    = pos ?", "assign vec    = !pos ?"),
]
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'rstbuf.sv')
    open(rtl, 'w').write(src.replace(a, b))
    r = subprocess.run(['make', '-s', '-C', os.path.dirname(os.path.abspath(__file__)), 'build', 'RTL=' + rtl, 'OUT=' + d],
                       capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED' % (i, name)); continue
    r = subprocess.run([os.path.join(d, 'obj/Vrstbuf'), 'rand', '2000000', '1'], capture_output=True, text=True)
    ok = r.returncode != 0
    caught += ok
    print('mutant %02d %-30s %s' % (i, name, 'caught' if ok else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(M)))
sys.exit(0 if caught == len(M) else 1)
