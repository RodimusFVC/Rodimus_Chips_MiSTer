#!/usr/bin/env python3
# run_mutants.py <chip dir> <out dir>: single-point RTL bugs; each mutant is built on its own and must FAIL the
# 2 M-clock lockstep (seed 1).
import os, shutil, subprocess, sys
chip, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(chip, 'rtl/pic8259sv.sv')).read()
M = [
    ("tick: skip in-service stop",      "if ((isr & mk) != 0 && !(cas_m && nested && (slave_m & mk) != 0)) stop = 1'b1;", "if (1'b0) stop = 1'b1;"),
    ("tick: ignore IMR",                "(irr & mk) != 0 && (imr & mk) == 0", "(irr & mk) != 0"),
    ("IR falling edge keeps IRR",       "wire [7:0] irr1 = (irr | rise) & ~fall;", "wire [7:0] irr1 = (irr | rise);"),
    ("x86 vector without base",         "inta_d    = {5'd0, c_lvl} + base;", "inta_d    = {5'd0, c_lvl};"),
    ("spurious vector base+6",          "wire [7:0] spur = base + 8'd7;", "wire [7:0] spur = base + 8'd6;"),
    ("auto EOI ignored (x86)",          "                        if (!aeoi) n_isr = n_isr | c_mk;\n                        n_pend = 1'b1;\n                    end\n                end", "                        n_isr = n_isr | c_mk;\n                        n_pend = 1'b1;\n                    end\n                end"),
    ("OCW2 rotate missing",             "3'd4: prio <= prio + 3'd1;", "3'd4: ;"),
    ("OCW2 specific EOI wrong level",   "3'd3: if ((n_isr & mk) != 0) n_isr = n_isr & ~mk;", "3'd3: if ((n_isr & mk) != 0) n_isr = n_isr & ~(mk << 1);"),
    ("OCW3 poll bit not cleared",       "ocw3 <= ocw3 & 8'hFB;", "ocw3 <= ocw3;"),
    ("ICW1 level mode not latched",     "ltim <= din[3];", "ltim <= 1'b0;"),
    ("ICW2 skips ICW3 always",          "st <= cascade ? S_ICW3 : (icw4_need ? S_ICW4 : S_READY);", "st <= icw4_need ? S_ICW4 : S_READY;"),
    ("8080 vector interval fixed 8",    "<< (2'd3 - {1'b0, vsize})", "<< 2'd3"),
    ("IR change during 8080 INTA schedules tick", "n_pend = ir_ev && iseq == 2'd0;", "n_pend = ir_ev;"),
    ("read IRR before IR change",       "else              dout = irr1;", "else              dout = irr;"),
    ("cascade slave ack not routed",    "wire       ack_to_slave = cascade && master && c_ok && slave_m[c_lvl];", "wire       ack_to_slave = 1'b0;"),
]
caught = 0
for i, (name, a, b) in enumerate(M):
    assert src.count(a) == 1, name
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    rtl = os.path.join(d, 'pic8259sv.sv')
    open(rtl, 'w').write(src.replace(a, b))
    r = subprocess.run(['make', '-s', '-C', os.path.dirname(os.path.abspath(__file__)), 'build',
                        'RTL=' + rtl, 'OUT=' + d], capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED' % (i, name)); continue
    r = subprocess.run([os.path.join(d, 'obj/Vtb_top'), 'rand', '2000000', '1'], capture_output=True, text=True)
    ok = r.returncode != 0
    caught += ok
    print('mutant %02d %-45s %s' % (i, name, 'caught' if ok else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(M)))
sys.exit(0 if caught == len(M) else 1)
