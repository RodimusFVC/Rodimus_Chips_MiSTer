#!/usr/bin/env python3
# run_mutants.py <chip dir> <out dir>: single-point RTL bugs; each mutant is built on its own and must FAIL the
# 2 M-clock MAME lockstep (seed 1). Daisy-chain-only bugs (IEI gating) are in z80pio/verify/run_mutants.py, which
# runs the PIO + CTC chains.
import os, subprocess, sys
chip, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(chip, 'rtl/z80ctc.sv')).read()
M = [
    ("in-service channel 0 still requests",  "wire       irq = (!is[0] && ip[0]) |", "wire       irq = (ip[0]) |"),
    ("IEO ignores in-service",               "assign ieo   = iei & ~(|is) & ~(inta & irq);", "assign ieo   = iei & ~(inta & irq);"),
    ("ack keeps the request pending",        "                    ipend[ack_ch] <= 1'b0;\n", ""),
    ("ack vector without channel bits",      "ack_vector <= {vector, ack_ch, 1'b0};", "ack_vector <= {vector, 2'b00, 1'b0};"),
    ("RETI clears channel 0 only",           "isvc[reti_ch] <= 1'b0;", "isvc[2'd0] <= 1'b0;"),
    ("RETI ignored",                         "            if (reti && iei && reti_hit)\n", "            if (1'b0)\n"),
    ("timer ignores interrupt enable",       "                            if (mode[i][7]) ipend[i] <= 1'b1;\n                        end else\n                            down[i] <= down[i] - 8'd1;\n                    end else",
                                             "                            ipend[i] <= 1'b1;\n                        end else\n                            down[i] <= down[i] - 8'd1;\n                    end else"),
    ("counter ignores interrupt enable",     "                                if (mode[i][7]) ipend[i] <= 1'b1;\n", "                                ipend[i] <= 1'b1;\n"),
    ("D7 = 0 keeps a pending INT",           "if (!wdata[7]) ipend[wsel] <= 1'b0;", "if (1'b0) ipend[wsel] <= 1'b0;"),
    ("vector through any channel",          "if (wsel == 2'd0) vector <= wdata[7:3];", "vector <= wdata[7:3];"),
    ("prescaler 256 as 128",                 "(mode[i][5] ? 8'd255 : 8'd15)", "(mode[i][5] ? 8'd127 : 8'd15)"),
    ("trigger edge inverted",                "if (mode[i][4] ? trg[i] : !trg[i]) begin", "if (mode[i][4] ? !trg[i] : trg[i]) begin"),
]
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, (name, src.count(a))
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'z80ctc.sv')
    open(rtl, 'w').write(src.replace(a, b))
    r = subprocess.run(['make', '-s', '-C', os.path.dirname(os.path.abspath(__file__)), 'build',
                        'RTL=' + rtl, 'OUT=' + d], capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED\n%s' % (i, name, r.stderr[-2000:])); continue
    r = subprocess.run([os.path.join(d, 'obj/Vtb_top'), 'mame', '2000000', '1'], capture_output=True, text=True)
    ok = r.returncode != 0
    caught += ok
    print('mutant %02d %-40s %s' % (i, name, 'caught' if ok else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(M)))
sys.exit(0 if caught == len(M) else 1)
