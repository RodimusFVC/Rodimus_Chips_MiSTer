#!/usr/bin/env python3
# usage: python3 -B -I ines_list.py <root>   lists iNES header fields only (never reads ROM contents)
import os, sys
for dp, dn, fn in sorted(os.walk(sys.argv[1])):
    for f in sorted(fn):
        if not f.endswith('.nes'): continue
        p = os.path.join(dp, f)
        with open(p, 'rb') as fh: h = fh.read(16)
        if h[:4] != b'NES\x1a': print(p, 'NOT iNES'); continue
        mapper = (h[6] >> 4) | (h[7] & 0xF0)
        print(f'{os.path.relpath(p, sys.argv[1])}: prg={h[4]*16}K chr={h[5]*8}K mapper={mapper} mir={"V" if h[6]&1 else "H"}{" 4scr" if h[6]&8 else ""}{" bat" if h[6]&2 else ""}{" trn" if h[6]&4 else ""} fl7={h[7]:02x} sz={os.path.getsize(p)}')
