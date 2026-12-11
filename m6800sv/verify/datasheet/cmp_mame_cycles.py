#!/usr/bin/env python3
# cmp_mame_cycles.py -- compare MAME's per-opcode cycle counts (verify/cycles_<isa>.csv, from m6800_ref.h) with the
# transcribed datasheet tables (<chip>_cycles.txt).  usage: cmp_mame_cycles.py <cycles.csv> <table.txt>
import sys, csv, collections, re
MODE = {'inh': 'INH', 'imm': 'IMM', 'dir': 'DIR', 'ext': 'EXT', 'idx': 'IDX', 'rel': 'REL', 'imm16': 'IMM'}
tab = collections.defaultdict(dict)          # mode -> mnemonic -> cycles
for line in open(sys.argv[2]):
    if not line.strip() or line.startswith('#'): continue
    f = [x.strip() for x in line.split('|')]
    for mn in f[1].split():
        tab[f[0]][mn] = int(f[2])
def norm(mn):
    mn = mn.upper()
    for suf in ('A', 'B'):
        base = mn[:-1]
        if mn.endswith(suf) and base in ('ASL','ASR','CLR','COM','DEC','INC','LSR','NEG','ROL','ROR','TST','PSH','PUL',
                                          'ADC','ADD','AND','BIT','CMP','EOR','LDA','ORA','SBC','SUB','STA','LDAA'):
            return base
    return {'LDAA': 'LDA', 'LDAB': 'LDA', 'STAA': 'STA', 'STAB': 'STA', 'ORAA': 'ORA', 'ORAB': 'ORA',
            'LSL': 'ASL', 'LSLA': 'ASL', 'LSLB': 'ASL', 'LSLD': 'ASLD', 'BHS': 'BCC', 'BLO': 'BCS'}.get(mn, mn)
ok = bad = miss = 0
for r in csv.DictReader(open(sys.argv[1])):
    if r['legal'] != '1': continue
    m = MODE.get(r['mode'].lower(), r['mode'].upper()); mn = norm(r['mnemonic'])
    raw = r['mnemonic'].upper()
    alias = {'LDB': 'LDA', 'STB': 'STA', 'ORB': 'ORA', 'CMPX': 'CPX', 'LDA': 'LDA'}
    d = tab.get(m, {}).get(raw) or tab.get(m, {}).get(mn) or tab.get(m, {}).get(alias.get(raw, raw))
    if d is None and m == 'INH': d = tab['INH'].get(mn)
    if d is None:
        print(f"  no table row: {r['opcode']} {r['mnemonic']} {r['mode']} (MAME {r['mame_cycles']})"); miss += 1
    elif d != int(r['mame_cycles']):
        print(f"  DIFF {r['opcode']} {r['mnemonic']:6s} {r['mode']:4s} datasheet {d} MAME {r['mame_cycles']}"); bad += 1
    else: ok += 1
print(f"{sys.argv[1]}: {ok} agree, {bad} differ, {miss} without a table row")
