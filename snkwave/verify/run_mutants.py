#!/usr/bin/env python3
# run_mutants.py <chip dir> <out dir>: single-point RTL bugs; each mutant is built on its own and must FAIL one of
# rand 2 M clocks (seed 1), rand8 20 k samples (seed 1), fff.
import os, subprocess, sys
chip, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(chip, 'rtl/snkwave.sv')).read()
M = [
    ("F1 from din[5:0]",             "3'd2:    f1 <= din[7:2];", "3'd2:    f1 <= din[5:0];"),
    ("F2 from din[7:2]",             "3'd3:    f2 <= din[5:0];", "3'd3:    f2 <= din[7:2];"),
    ("a 1 aliases F2",               "3'd3:    f2 <= din[5:0];", "3'd3, 3'd1: f2 <= din[5:0];"),
    ("W sample from din[7:5]",       "3'd4:    wv[5:0]   <= {din[6:4], din[2:0]};", "3'd4:    wv[5:0]   <= {din[7:5], din[2:0]};"),
    ("W4 lands in W5",               "3'd5:    wv[11:6]  <=", "3'd5:    wv[17:12] <="),
    ("ce ignored",                   "if (ce) begin", "if (1'b1) begin"),
    ("reload one clock early",       "if (cnt == 12'hFFF) begin", "if (cnt == 12'hFFE) begin"),
    ("reload freq + 1",              "cnt <= freq;", "cnt <= freq + 12'd1;"),
    ("steps at freq FFF",            "if (freq != 12'hFFF) step <= step + 4'd1;", "step <= step + 4'd1;"),
    ("step skips (+2)",              "step <= step + 4'd1;", "step <= step + 4'd2;"),
    ("no mirror",                    "wire [2:0] idx = step[2:0] ^ {3{step[3]}};", "wire [2:0] idx = step[2:0];"),
    ("no complement",                "smp ^ {3{step[3]}}", "smp"),
    ("bit 3 polarity",               "assign dout = {~step[3],", "assign dout = {step[3],"),
    ("even / odd samples swapped",   "idx[0] ? reg_q[2:0] : reg_q[5:3]", "idx[0] ? reg_q[5:3] : reg_q[2:0]"),
    ("register select off by one",   "wv[6 * idx[2:1] +: 6]", "wv[6 * (idx[2:1] + 2'd1) +: 6]"),
]
caught = 0
here = os.path.dirname(os.path.abspath(__file__))
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'snkwave.sv')
    open(rtl, 'w').write(src.replace(a, b))
    r = subprocess.run(['make', '-s', '-C', here, 'build', 'RTL=' + rtl, 'OUT=' + d], capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED' % (i, name)); continue
    exe = os.path.join(d, 'obj/Vsnkwave')
    fails = [m for m, args in (('rand', ['rand', '2000000', '1']), ('rand8', ['rand8', '20000', '1']), ('fff', ['fff']))
             if subprocess.run([exe] + args, capture_output=True, text=True).returncode != 0]
    ok = bool(fails)
    caught += ok
    print('mutant %02d %-30s %s' % (i, name, ('caught by ' + ' '.join(fails)) if ok else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(M)))
sys.exit(0 if caught == len(M) else 1)
