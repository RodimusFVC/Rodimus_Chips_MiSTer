#!/usr/bin/env python3
# run_mutants.py <z80pio dir> <z80ctc dir> <out dir>: single-point RTL bugs in the PIO, and in the CTC's daisy pins
# (only a chain can see those); each mutant is built on its own and must FAIL at least one of mame / daisyA / daisyB
# (2 M clocks, seed 1). The runs that caught it are listed.
import os, subprocess, sys
pio_dir, ctc_dir, out = sys.argv[1], sys.argv[2], sys.argv[3]
pio = open(os.path.join(pio_dir, 'rtl/z80pio.sv')).read()
ctc = open(os.path.join(ctc_dir, 'rtl/z80ctc.sv')).read()
P = [
    ("ack ignores IEI",                    "wire       ack_go  = inta & iei & int_state;", "wire       ack_go  = inta & int_state;"),
    ("INT ignores IEI",                    "assign int_n = ~(iei & int_state);", "assign int_n = ~int_state;"),
    ("IEO ignores in-service",             "assign ieo   = iei & ~any_ius & ~(inta & int_state);", "assign ieo   = iei & ~(inta & int_state);"),
    ("IEO not dropped during inta",        "assign ieo   = iei & ~any_ius & ~(inta & int_state);", "assign ieo   = iei & ~any_ius;"),
    ("ack picks IE & IP (not MAME)",       "wire       ack_p   = ~ip_r[0];", "wire       ack_p   = ~(ip_r[0] & ie_r[0]);"),
    ("RETI ignores IEI",                   "wire       reti_go = reti & iei & any_ius;", "wire       reti_go = reti & any_ius;"),
    ("port A nests over port B",           "wire       int_state = !any_ius && ((ie_r & ip_r) != 2'b00);",
                                           "wire       int_state = ((ie_r & ip_r & ~ius_r) != 2'b00);"),
    ("mode 3 match while in service",      "if (!match_r[0] && match_now[0] && !ius_eff[0]) ip_r[0] <= 1'b1;",
                                           "if (!match_r[0] && match_now[0]) ip_r[0] <= 1'b1;"),
    ("mode 3 ignores same-clock ack",      "if (!match_r[1] && match_now[1] && !ius_eff[1]) ip_r[1] <= 1'b1;",
                                           "if (!match_r[1] && match_now[1] && !ius_r[1]) ip_r[1] <= 1'b1;"),
    ("no mode-1 ASTB interrupt",           "else if (mode[0] == M_IN) ip_r[0] <= 1'b1;", "else if (1'b0) ip_r[0] <= 1'b1;"),
    ("BSTB ignores BRDY",                  "                    if (rdy_b) begin\n", "                    if (1'b1) begin\n"),
    ("mask-follows keeps IP",              "                                    ip_r[p]    <= 1'b0;\n", ""),
    ("IOR word leaves IE off",             "                        ie_r[p] <= icw[p][7];\n                    end\n                    NX_MASK",
                                           "                        ie_r[p] <= 1'b0;\n                    end\n                    NX_MASK"),
    ("OR / active-low inverted",           "2'd0:    match_now[0] = bit_a != ~mask[0];", "2'd0:    match_now[0] = bit_a == ~mask[0];"),
    ("AND / active-high as OR (port B)",   "default: match_now[1] = bit_b == ~mask[1];", "default: match_now[1] = bit_b != 8'h00;"),
    ("ack vector always port A's",         "ack_vector   <= vec[ack_p];", "ack_vector   <= vec[1'b0];"),
    ("reset clears all ICW bits",          "icw[0]  <= icw[0] & 8'h7F;   icw[1] <= icw[1] & 8'h7F;", "icw[0]  <= 8'h00;   icw[1] <= 8'h00;"),
    ("enable word leaves IE",              "                                icw[p]  <= {din[7], icw[p][6:0]};\n                                ie_r[p] <= din[7];\n",
                                           "                                icw[p]  <= {din[7], icw[p][6:0]};\n"),
    ("ack_oe stuck at 1",                  "if (inta) ack_oe <= ack_go;", "if (inta) ack_oe <= 1'b1;"),
    ("vector word ignored",                "if (!din[0]) vec[p] <= din;", "if (!din[0]) ;"),
]
C = [
    ("CTC: INT ignores IEI",               "assign int_n = ~(iei & irq);", "assign int_n = ~irq;"),
    ("CTC: ack ignores IEI",               "if (iei && irq && ack_hit) begin", "if (irq && ack_hit) begin"),
    ("CTC: ack_oe ignores IEI",            "ack_oe     <= iei & irq;", "ack_oe     <= irq;"),
    ("CTC: RETI ignores IEI",              "if (reti && iei && reti_hit)", "if (reti && reti_hit)"),
    ("CTC: IEO not dropped during inta",   "assign ieo   = iei & ~(|is) & ~(inta & irq);", "assign ieo   = iei & ~(|is);"),
    ("CTC: IEO ignores IEI",               "assign ieo   = iei & ~(|is) & ~(inta & irq);", "assign ieo   = ~(|is) & ~(inta & irq);"),
]
here = os.path.dirname(os.path.abspath(__file__))
caught = 0
allm = [('pio', m) for m in P] + [('ctc', m) for m in C]
for i, (which, (name, a, b)) in enumerate(allm):
    src = pio if which == 'pio' else ctc
    assert src.count(a) == 1, (name, src.count(a))
    d = os.path.join(out, 'mut%02d' % i)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, 'z80%s.sv' % which)
    open(f, 'w').write(src.replace(a, b))
    var = ('RTL=' if which == 'pio' else 'CTC=') + f
    r = subprocess.run(['make', '-s', '-C', here, 'build', var, 'OUT=' + d], capture_output=True, text=True)
    if r.returncode:
        print('mutant %02d %s: BUILD FAILED\n%s' % (i, name, r.stderr[-2000:])); continue
    hit = []
    for mode in ('mame', 'daisyA', 'daisyB'):
        r = subprocess.run([os.path.join(d, 'obj/Vtb_top'), mode, '2000000', '1'], capture_output=True, text=True)
        if r.returncode: hit.append(mode)
    caught += bool(hit)
    print('mutant %02d %-36s %s' % (i, name, ('caught by ' + ', '.join(hit)) if hit else 'MISSED'))
print('run_mutants: %d / %d caught' % (caught, len(allm)))
sys.exit(0 if caught == len(allm) else 1)
