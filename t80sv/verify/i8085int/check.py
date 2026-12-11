# 8085 interrupt bench checker: run.txt (bench output) vs expected.txt (asm85.py), per MAME i8085 behaviour
import sys
d = sys.argv[1]
exp_lines = open(d + '/expected.txt').read().split('\n')
exp = [int(x, 16) for x in exp_lines[0].split()]
after_hlt = int(exp_lines[1].split()[1], 16); after_mvi = int(exp_lines[2].split()[1], 16)
log = []; stack = []; sod = None; bad = []
for ln in open(d + '/run.txt'):
    t = ln.split()
    if not t: continue
    if t[0] == 'W':
        a, v = int(t[1], 16), int(t[2], 16)
        if 0x8000 <= a < 0x9000: log.append(v)
        elif 0xE000 <= a < 0xF000: stack.append((a, v))
        elif a != 0x9000: bad.append(ln.strip())
    elif t[0] == 'SOD': sod = int(t[1])
    else: bad.append(ln.strip())
rets = [(stack[i][1] << 8) | stack[i + 1][1] for i in range(0, len(stack) - 1, 2)]
ok = True
def chk(name, got, want):
    global ok
    r = got == want; ok &= r
    print(('PASS' if r else 'FAIL'), name, 'got', got if not isinstance(got, list) else ' '.join('%02x' % x for x in got),
          '' if r else ('want ' + (str(want) if not isinstance(want, list) else ' '.join('%02x' % x for x in want))))
chk('SOD after SIM C0', sod, 1)
chk('log (markers + RIM values)', log, exp)
chk('stack writes = PCH at EFFF then PCL at EFFE', all(stack[i][0] == 0xEFFF and stack[i+1][0] == 0xEFFE for i in range(0, len(stack), 2)), True)
chk('interrupt count', len(rets), 9)
chk('M9 HALT wake return address', '%04x' % rets[7] if len(rets) > 7 else None, '%04x' % after_hlt)
chk('M10 EI-delay return address', '%04x' % rets[8] if len(rets) > 8 else None, '%04x' % after_mvi)
chk('unexpected output', bad, [])
print('ALL PASS' if ok else 'FAILURES')
