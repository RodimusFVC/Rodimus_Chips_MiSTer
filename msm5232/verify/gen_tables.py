#!/usr/bin/env python3
# gen_tables.py -- the RTL's constants from MAME's own MSM5232 code (gen_tables.cpp on ref_msm5232.h).
#   gen_tables.py <verify dir> <build dir> write  <rtl>      write the default parameters (2 MHz, 1 uF x 8) and the pitch
#                                                            ROM between the GENERATED markers of rtl/msm5232.sv
#   gen_tables.py <verify dir> <build dir> check  <rtl>      exit 1 if the RTL's blocks differ from MAME's
#   gen_tables.py <verify dir> <build dir> params <clock> <cap1> ... <cap8>   instance override  #( .SR(...), ... )
#   gen_tables.py <verify dir> <build dir> vflags <clock> <cap1> ... <cap8>   the same as Verilator -G flags
import os, re, subprocess, sys
vdir, out, mode = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(out, exist_ok=True)
exe = os.path.join(out, 'gen_tables')
src = os.path.join(vdir, 'gen_tables.cpp')
if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
    subprocess.run(['g++', '-std=c++20', '-O2', '-include', os.path.join(vdir, 'shim', 'msm_access.h'),
                    '-I' + os.path.join(vdir, 'shim'), '-I' + os.path.join(vdir, 'mame'), '-I' + vdir, '-o', exe, src],
                   check=True)
run = lambda *a: subprocess.run([exe] + list(a), check=True, capture_output=True, text=True).stdout

DEFAULT = ['2000000'] + ['1e-6'] * 8
PB, PE = '    // BEGIN GENERATED PARAMS by verify/gen_tables.py\n', '    // END GENERATED PARAMS\n'
RB, RE = '    // BEGIN GENERATED ROM by verify/gen_tables.py\n', '    // END GENERATED ROM\n'

def splice(t, b, e, body):
    i, j = t.index(b) + len(b), t.index(e)
    return t[:i] + body + t[j:], t[i:j] == body

def parse(params_txt):
    vals = {}
    for m in re.finditer(r'parameter int (\w+)\s*=\s*(\d+),', params_txt):
        vals[m.group(1)] = int(m.group(2))
    kw = vals['KW']
    ks = re.findall(r"%d'h([0-9A-F]+)" % kw, params_txt)
    assert len(ks) == 24
    ktab = 0
    for k in ks:                      # printed MSB entry first
        ktab = (ktab << kw) | int(k, 16)
    return vals, ktab

if mode in ('write', 'check'):
    rtl = sys.argv[4]
    t = open(rtl).read()
    t, ok1 = splice(t, PB, PE, run(*DEFAULT))
    t, ok2 = splice(t, RB, RE, run('rom'))
    if mode == 'check':
        print('gen_tables check: params %s, ROM %s' % ('== MAME' if ok1 else 'DIFFER', '== MAME' if ok2 else 'DIFFERS'))
        sys.exit(0 if ok1 and ok2 else 1)
    open(rtl, 'w').write(t)
    print('gen_tables: parameters + ROM written into %s' % rtl)
elif mode in ('params', 'vflags'):
    txt = run(*sys.argv[4:13])
    vals, ktab = parse(txt)
    kw = vals['KW']
    if mode == 'params':
        print(txt.split('\n')[0])
        print('msm5232 #(.SR(%d), .US(%d), .NSTEP(%d), .NB(%d), .KW(%d), .FSH(%d),' % tuple(vals[k] for k in ('SR', 'US', 'NSTEP', 'NB', 'KW', 'FSH')))
        print("          .KTAB(%d'h%X))" % (24 * kw, ktab))
    else:
        print(' '.join('-G%s=%d' % (k, vals[k]) for k in ('SR', 'US', 'NSTEP', 'NB', 'KW', 'FSH')) + " -GKTAB=%d\\'h%X" % (24 * kw, ktab))
else:
    sys.exit('unknown mode ' + mode)
