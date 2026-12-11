#!/usr/bin/env python3
# Copyright (C) 2026 Rodimus
# mkpool.py: a stand-in instruction pool for the lockstep harnesses (lockstep / mame8 / mus010 / mus020 / rerun*) when the
# SingleStepTests 680x0 suite (converted .bin, tools/conv_harte.py) is not on the machine. Those harnesses use the suite
# files only as a pool of instructions (opcode + following words, from each test's initial state); this writes files in
# the same M68T layout with one test per random instruction: a uniformly chosen mnemonic of MAME's 68000 opcode list
# (src/devices/cpu/m68000/m68000.lst: value, mask, mnemonic, operands), one of its encodings with the free bits random,
# and random extension words. Nothing else of a test is filled in (no final state, no transactions), so the files are
# NOT usable by the suite runner (harte). Numbers obtained with this pool are not comparable with the suite-pool numbers
# in REPORT.md; compare a before / after pair run on the same pool. 2026-11-26 (FD1094 events session).
#   python3 -B -I mkpool.py <m68000.lst> <out dir> [tests per mnemonic, default 512] [seed, default 1]
import os, random, struct, sys

lst, out = sys.argv[1], sys.argv[2]
per = int(sys.argv[3]) if len(sys.argv) > 3 else 512
rng = random.Random(int(sys.argv[4]) if len(sys.argv) > 4 else 1)
forms = {}
for line in open(lst):
    f = line.split()
    if len(f) < 3: continue
    forms.setdefault(f[2], []).append((int(f[0], 16), int(f[1], 16)))
os.makedirs(out, exist_ok=True)
PC = 0x1000
for mn in sorted(forms):
    name = mn.replace('.', '_')
    with open(os.path.join(out, name + '.bin'), 'wb') as fo:
        fo.write(b'M68T' + struct.pack('<I', per))
        for i in range(per):
            v, m = rng.choice(forms[mn])
            op = v | (rng.getrandbits(16) & ~m & 0xffff)
            ext = [rng.getrandbits(16) for _ in range(4)]
            nm = ('%s %d' % (mn, i)).encode()
            fo.write(struct.pack('<H', len(nm)) + nm)
            # initial state: D0-D7 A0-A6 USP SSP SR PC (19 x u32), prefetch {opcode, first word}, RAM bytes after them
            r = [0] * 19; r[17] = 0x2700; r[18] = PC
            ram = []
            for k, w in enumerate(ext[1:]):
                ram += [(PC + 4 + 2 * k, w >> 8), (PC + 5 + 2 * k, w & 0xff)]
            fo.write(struct.pack('<19I', *r) + struct.pack('<2H', op, ext[0]) + struct.pack('<I', len(ram)))
            for a, b in ram: fo.write(struct.pack('<IB', a, b))
            # final state (empty), length, transaction count 0
            fo.write(struct.pack('<19I', *([0] * 19)) + struct.pack('<2H', 0, 0) + struct.pack('<I', 0))
            fo.write(struct.pack('<II', 0, 0))
print('%d mnemonics x %d tests -> %s' % (len(forms), per, out))
