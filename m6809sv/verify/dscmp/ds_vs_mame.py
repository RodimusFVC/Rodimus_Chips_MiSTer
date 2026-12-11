#!/usr/bin/env python3
"""ds_vs_mame.py -- MC6809 datasheet flowchart (rtl/gen/expand_6809.py) vs MAME's per-cycle bus (mame_bus_dump).

For every documented opcode of pages 0 / $10 / $11 (verify/cycles_6809.csv), every indexed postbyte form, branch
taken / not taken, PSH / PUL / TFR / EXG postbytes, RTI with E set / clear: build a concrete case, expand the
datasheet's symbolic cycles to concrete (address, R/W) with the same setup, run MAME, compare cycle by cycle.
Run: python3 -B -I ds_vs_mame.py <mame_bus_dump binary> [--show N] [--only MNEM]
Written 2026-12-02 for m6809sv.
"""
import csv, os, subprocess, sys
from collections import defaultdict, Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'rtl', 'gen'))
import expand_6809 as ex

PC0, DP, X0, Y0, U0, S0, A0, B0 = 0x1000, 0x20, 0x4000, 0x4100, 0x4200, 0x7F00, 0x02, 0x03
DLOW, EXT, OFF8, OFF16, OFF5 = 0x30, 0x3040, 0x10, 0x0123, 0x05
IND_TARGET = 0x5060
REG = {0: X0, 1: Y0, 2: U0, 3: S0}
STYLE = sys.argv[sys.argv.index('--style') + 1] if '--style' in sys.argv else 'motorola'

def s8(v): return v - 256 if v & 0x80 else v
def s16(v): return v - 65536 if v & 0x8000 else v

def cond(mn, cc):
    c, v, z, n = cc & 1, cc >> 1 & 1, cc >> 2 & 1, cc >> 3 & 1
    m = mn[2:] if mn.startswith('LB') else mn[1:]
    return {'RA': 1, 'RN': 0, 'HI': not (c or z), 'LS': c or z, 'CC': not c, 'CS': c, 'NE': not z, 'EQ': z,
            'VC': not v, 'VS': v, 'PL': not n, 'MI': n, 'GE': n == v, 'LT': n != v, 'GT': (n == v) and not z,
            'LE': (n != v) or z}[m]

IDX_PBS = [0x84, 0x05, 0x80, 0x81, 0x82, 0x83, 0x85, 0x86, 0x88, 0x89, 0x8B, 0x8C, 0x8D, 0x9F,
           0x94, 0x91, 0x93, 0x95, 0x96, 0x98, 0x99, 0x9B, 0x9C, 0x9D]
IDX_REGS = [0xA4, 0xC4, 0xE4, 0xB8, 0xD9, 0xE3]       # ,Y ,U ,S [n8,Y] [n16,U] ,--S (LDA only)

def idx_ea(pb, O):
    """(operand bytes after the postbyte, indirect pointer or None, effective address)"""
    form, ind, n = ex.idx_form(pb)
    r = REG[pb >> 5 & 3]
    ops = []
    pcn = O + 2 + n                                   # PC after the operand
    if not pb & 0x80:
        o = pb & 0x1F; base = r + (o - 32 if o & 0x10 else o)
    else:
        m = pb & 0x0F
        if m in (0x0, 0x1, 0x4): base = r
        elif m == 0x2: base = r - 1
        elif m == 0x3: base = r - 2
        elif m == 0x5: base = r + s8(B0)
        elif m == 0x6: base = r + s8(A0)
        elif m == 0x8: ops = [OFF8]; base = r + s8(OFF8)
        elif m == 0x9: ops = [OFF16 >> 8, OFF16 & 0xFF]; base = r + s16(OFF16)
        elif m == 0xB: base = r + s16(A0 << 8 | B0)
        elif m == 0xC: ops = [OFF8]; base = pcn + s8(OFF8)
        elif m == 0xD: ops = [OFF16 >> 8, OFF16 & 0xFF]; base = pcn + s16(OFF16)
        elif m == 0xF: ops = [EXT >> 8, EXT & 0xFF]; base = EXT
    base &= 0xFFFF
    if ind:
        return ops, base, IND_TARGET
    return ops, None, base

def make_cases():
    rows = list(csv.DictReader(open(os.path.join(HERE, '..', 'cycles_6809.csv'))))
    cases, skipped = [], Counter()
    for row in rows:
        page, op, mn, mode = int(row['page'], 16), int(row['opcode'], 16), row['mnemonic'], row['mode']
        if mn.startswith('X') or mn == 'FREERUN':
            skipped['undocumented'] += 1; continue
        if mn in ('SYNC', 'CWAI'):
            skipped['SYNC/CWAI (in the INT_ cases)'] += 1; continue
        pre = [0x10 if page == 0x10 else 0x11] if page else []
        O = PC0 + len(pre)
        variants = []                                    # (tag, pb, cc, extra-mem, e_flag)
        if mode == 'idx':
            for pb in IDX_PBS + (IDX_REGS if mn == 'LDA' else []):
                variants.append(('pb%02X' % pb, pb, 0, None, False))
        elif mode in ('rel', 'lrel') and mn not in ('BRA', 'BRN', 'BSR', 'LBRA', 'LBSR', 'LBRN'):
            for cc in range(16):
                variants.append(('cc%X' % cc, None, cc, None, False))
        elif mn in ('PSHS', 'PSHU', 'PULS', 'PULU'):
            for pb in (0xFF, 0x00, 0x01, 0x80, 0x40, 0x16):
                variants.append(('pb%02X' % pb, pb, 0, None, False))
        elif mn in ('TFR', 'EXG'):
            for pb in (0x89, 0x12, 0x8B, 0x01):
                variants.append(('pb%02X' % pb, pb, 0, None, False))
        elif mn == 'RTI':
            variants += [('E0', None, 0, None, False), ('E1', None, 0, None, True)]
        else:
            variants.append(('', None, 0, None, False))
        for tag, pb, cc, _, e_flag in variants:
            cid = '%s_%02X_%s%s' % (('P%X' % page) if page else 'P0', op, mn, ('_' + tag) if tag else '')
            regs = dict(PC=PC0, A=A0, B=B0, X=X0, Y=Y0, U=U0, S=S0, DP=DP, CC=cc)
            mem = {}
            ea = ip = sub = None
            taken = False
            stack = U0 if mn in ('PSHU', 'PULU') else S0
            if mode == 'rel':
                ops = [OFF8]; taken = mn in ('BRA', 'BSR') or (mn != 'BRN' and cond(mn, cc))
                sub = (O + 2 + s8(OFF8)) & 0xFFFF
            elif mode == 'lrel':
                ops = [0x01, 0x00]; taken = mn in ('LBRA', 'LBSR') or (mn != 'LBRN' and cond(mn, cc))
                sub = (O + 3 + 0x100) & 0xFFFF
            elif mode == 'inh':
                ops = [pb] if pb is not None else []
                if mn == 'RTS':
                    mem[S0] = [0x18, 0x00]
                elif mn == 'RTI':
                    mem[S0] = ([0x80, 1, 2, 3, 0x44, 0x44, 0x45, 0x45, 0x46, 0x46, 0x18, 0x00] if e_flag
                               else [0x00, 0x18, 0x00])
                elif mn in ('PULS', 'PULU'):
                    mem[stack] = [0x00, 1, 2, 3, 0x44, 0x44, 0x45, 0x45, 0x46, 0x46, 0x18, 0x00]
                elif mn in ('SWI', 'SWI2', 'SWI3'):
                    v = ex.VECTORS[mn]; mem[v] = [0x19, 0x00]
            elif mode == 'imm':
                ops = [0x12, 0x34] if mn in ex.IMM16 else [0x42]
            elif mode == 'dir':
                ops = [DLOW]; ea = DP << 8 | DLOW
            elif mode == 'ext':
                ops = [EXT >> 8, EXT & 0xFF]; ea = EXT
            elif mode == 'idx':
                o2, ip, ea = idx_ea(pb, O); ops = [pb] + o2
                if ip is not None:
                    mem[ip] = [IND_TARGET >> 8, IND_TARGET & 0xFF]
            if mn == 'JSR':
                sub = ea
            code = pre + [op] + ops
            assert len(ops) == ex.operand_len(page, mn, mode, pb), (cid, ops)
            mem[PC0] = code
            # expected, concrete
            sym = ex.expand(page, mn, mode, pb, taken, e_flag, STYLE)
            exp, sp = [], stack
            for a, rw, what, seg, si in sym:
                if a.startswith('O'):
                    v = O + int(a[1:])
                elif a == 'FFFF': v = 0xFFFF
                elif a == 'EA': v = ea
                elif a == 'EA+1': v = ea + 1
                elif a == 'SUB': v = sub
                elif a == 'IP': v = ip
                elif a == 'IP+1': v = ip + 1
                elif a == 'VEC': v = ex.VECTORS[mn]
                elif a == 'VEC+1': v = ex.VECTORS[mn] + 1
                elif a == 'S-': sp = (sp - 1) & 0xFFFF; v = sp
                elif a == 'S+': v = sp; sp = (sp + 1) & 0xFFFF
                elif a == 'S': v = sp
                else: raise ValueError(a)
                exp.append((v & 0xFFFF, rw, a, what, seg, si, O, sp))
            line = '%s %s %s' % (cid, ' '.join('%s=%X' % kv for kv in regs.items()),
                                 ' '.join('MEM=%04X:%s' % (a, ''.join('%02X' % b for b in bs)) for a, bs in mem.items()))
            cases.append((cid, line, exp, int(row['mame_cycles']) if cc == 0 else None))
    return cases, skipped

def int_cases():
    """Hardware interrupt entries (Figures 9 / 10), SYNC (Figure 17), CWAI: whole multi-step cases; only the bus
    accesses are compared (tri-state SYNC cycles and the CWAI wait cycles make no access in MAME's log)."""
    V = 'MEM=FFF6:2000 MEM=FFF8:2100 MEM=FFFC:2200 MEM=FFFE:1000'
    T = {'motorola': ex.SEG, 'hitachi': ex.SEG_HITACHI, 'flowchart': ex.SEG_FLOWCHART}[STYLE]
    def entry(seg, pc, vec, s=S0):
        out, sp = [], s
        for a, rw, w in T[seg]:
            if a == 'PC': v = pc
            elif a == 'FFFF': v = 0xFFFF
            elif a == 'S-': sp -= 1; v = sp
            elif a == 'VEC': v = vec
            elif a == 'VEC+1': v = vec + 1
            else: raise ValueError(a)
            out.append((v, rw, a, w, seg, 0, PC0, sp))
        return out
    def pre(rows):
        return [(PC0 + int(a[1:]), rw, a, w, 'X', 0, PC0, 0) for a, rw, w in rows]
    R = ex.R
    cwai = pre([('O+0', R, 'Opcode'), ('O+1', R, 'CC Mask'), ('O+2', R, 'DC')]) + entry('IRQ_NMI', 0, 0xFFF8)[2:15] \
        + entry('IRQ_NMI', 0, 0xFFF8)[15:]
    R_ = ex.R
    return [
        ('INT_IRQ', 'INT_IRQ PC=1000 CC=0 S=7F00 %s MEM=1000:12 LINE=1:IRQ:1' % V, entry('IRQ_NMI', PC0, 0xFFF8)),
        ('INT_FIRQ', 'INT_FIRQ PC=1000 CC=0 S=7F00 %s MEM=1000:12 LINE=1:FIRQ:1' % V, entry('FIRQ', PC0, 0xFFF6)),
        ('INT_NMI', 'INT_NMI PC=1000 CC=50 S=7F00 %s MEM=1000:12 LINE=1:NMI:1 LDS=1' % V, entry('IRQ_NMI', PC0, 0xFFFC)),
        ('INT_SYNC_IRQ', 'INT_SYNC_IRQ PC=1000 CC=0 S=7F00 %s MEM=1000:1312 LINE=3:IRQ:1 STEPS=4' % V,
         pre([('O+0', R_, 'Opcode'), ('O+1', R_, 'DC')]) + entry('IRQ_NMI', PC0 + 1, 0xFFF8)),
        ('INT_SYNC_FIRQ', 'INT_SYNC_FIRQ PC=1000 CC=0 S=7F00 %s MEM=1000:1312 LINE=3:FIRQ:1 STEPS=4' % V,
         pre([('O+0', R_, 'Opcode'), ('O+1', R_, 'DC')]) + entry('FIRQ', PC0 + 1, 0xFFF6)),
        ('INT_SYNC_MASKED', 'INT_SYNC_MASKED PC=1000 CC=50 S=7F00 %s MEM=1000:1312 LINE=3:IRQ:1 STEPS=4' % V,
         pre([('O+0', R_, 'Opcode'), ('O+1', R_, 'DC'), ('O+1', R_, 'Opcode (PC+1, Note 1)'), ('O+2', R_, 'DC')])),
        ('INT_CWAI', 'INT_CWAI PC=1000 CC=0 S=7F00 %s MEM=1000:3CEF12 LINE=4:IRQ:1 STEPS=4' % V, cwai),
    ]

def run_mame(binary, lines):
    out = subprocess.run([binary], input='\n'.join(lines) + '\n', capture_output=True, text=True, check=True).stdout
    log, end = defaultdict(list), {}
    for l in out.splitlines():
        f = l.split()
        if f[2] == 'END':
            end[f[0]] = (int(f[3]), int(f[4], 16))
        else:
            log[f[0]].append((int(f[2]), int(f[3], 16), f[4], int(f[5]), f[6]))
    return log, end

# MAME's 6809 vs BOTH manufacturers' charts (Motorola MC6809 / MC6809E and Hitachi HD6309 agree on these steps):
# (segment, index in segment, datasheet symbol) -> what MAME does instead.  PCd = dummy read of the instruction stream
# (dummy_read_opcode_arg), FFd = dummy read of $FFFF (dummy_vma), STK = a real read at the stack pointer.
KNOWN_ALL = {
    ('RMW', 1, 'FFFF'): ('PCd', 'K1 RMW middle dead cycle'),
    ('ARITH16', 2, 'FFFF'): ('PCd', 'K2 16-bit arithmetic last dead cycle'),
    ('IDX_8', 1, 'FFFF'): ('PCd', 'K3 8-bit offset,R dead cycle'),
    ('JSR', 0, 'SUB'): ('PCd', 'K4 JSR "DC @ EA" cycle'),
    ('RTS', 3, 'FFFF'): ('STK', 'K5 RTS last dead cycle'),
    ('INH2', 0, 'O+1'): ('FFd', 'K6 TSTA / TSTB execute cycle'),     # only TSTA / TSTB (checked below)
}
# where the two charts differ, MAME follows Hitachi; vs the Motorola chart these are MAME differences:
KNOWN_MOT = {
    ('BSR_TAIL', 0, 'SUB'): ('FFd', 'M1 BSR / LBSR "DC @ Sub. Dest. Addr." (Hitachi: FFFF)'),
    ('IDX_16', 2, 'O+4'): ('FFd', 'F1 flowchart "DC @ NNNN+4(5)" of 16-bit / D / PC16 / [ext] (Fig. 12, Hitachi: FFFF)'),
    ('IDX_D', 2, 'O+4'): ('FFd', 'F1 flowchart "DC @ NNNN+4(5)" of 16-bit / D / PC16 / [ext] (Fig. 12, Hitachi: FFFF)'),
    ('IDX_PC16', 2, 'O+4'): ('FFd', 'F1 flowchart "DC @ NNNN+4(5)" of 16-bit / D / PC16 / [ext] (Fig. 12, Hitachi: FFFF)'),
    ('IDX_EXTIND', 2, 'O+4'): ('FFd', 'F1 flowchart "DC @ NNNN+4(5)" of 16-bit / D / PC16 / [ext] (Fig. 12, Hitachi: FFFF)'),
}

def known(cid, e, g):
    """e = expected row, g = MAME access; returns the known-difference label or None."""
    _, rw, sym, _, seg, si, O, sp = e
    table = {**KNOWN_ALL, **({k: v for k, v in KNOWN_MOT.items() if k[0] == 'BSR_TAIL'} if STYLE == 'motorola' else
                             KNOWN_MOT if STYLE == 'flowchart' else {})}
    k = table.get((seg, si, sym))
    if k is None or g[2] != 'R' or rw != 'R':
        return None
    if seg == 'INH2' and '_TST' not in cid:
        return None
    form, label = k
    if form == 'PCd' and g[3] and O <= g[1] <= O + 5:
        return label
    if form == 'FFd' and g[3] and g[1] == 0xFFFF:
        return label
    if form == 'STK' and not g[3] and g[1] == sp:
        return label
    return None

def main():
    binary = sys.argv[1]
    show = int(sys.argv[sys.argv.index('--show') + 1]) if '--show' in sys.argv else 20
    only = sys.argv[sys.argv.index('--only') + 1] if '--only' in sys.argv else None
    cases, skipped = make_cases()
    if only:
        cases = [c for c in cases if ('_' + only) in c[0]]
    ic = [] if only else int_cases()
    log, end = run_mame(binary, [c[1] for c in cases] + [c[1] for c in ic])
    nok, bad, kn, ncyc = 0, [], Counter(), 0
    iok = 0
    for cid, line, exp in ic:
        got = log[cid]
        if [(g[1], g[2]) for g in got] == [(e[0], e[1]) for e in exp]:
            iok += 1
        else:
            bad.append((cid, exp, got, True))
    print('interrupt / SYNC / CWAI cases %d, match %d' % (len(ic), iok))
    for cid, line, exp, _ in cases:
        got = log[cid]
        stamps_ok = [g[0] for g in got] == list(range(1, len(got) + 1)) and end[cid][0] == len(got)
        ncyc += len(exp)
        fail = not stamps_ok or len(got) != len(exp)
        labels = []
        if not fail:
            for e, g in zip(exp, got):
                if (e[0], e[1]) == (g[1], g[2]):
                    continue
                k = known(cid, e, g)
                if k is None:
                    fail = True; break
                labels.append(k)
        if fail:
            bad.append((cid, exp, got, stamps_ok))
        else:
            nok += 1
            for k in labels:
                kn[k] += 1
    print('style %s: cases %d, match %d (with known MAME differences), FAIL %d (all cases); datasheet cycles compared %d; skipped %s'
          % (STYLE, len(cases), nok, len(bad), ncyc, dict(skipped)))
    for k, v in sorted(kn.items()):
        print('  known  %-80s %5d cycles' % (k, v))
    for cid, exp, got, so in bad[:show]:
        print('-- FAIL', cid, '' if so else '(MAME stamps not 1..n!)')
        for k in range(max(len(exp), len(got))):
            e = exp[k] if k < len(exp) else None
            g = got[k] if k < len(got) else None
            es = '%04X %s %-6s %-18s %s' % (e[0], e[1], e[2], e[3], e[4]) if e else '-'
            gs = '%04X %s%s %s' % (g[1], g[2], 'd' if g[3] else ' ', g[4]) if g else '-'
            print('   %2d %s %-52s | %s' % (k + 1, '  ' if (e and g and (e[0], e[1]) == (g[1], g[2])) else '!!', es, gs))
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())
