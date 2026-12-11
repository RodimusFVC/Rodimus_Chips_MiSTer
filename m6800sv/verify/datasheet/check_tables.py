#!/usr/bin/env python3
# check_tables.py -- structural check of the transcribed datasheet cycle tables (*_cycles.txt):
# 8 fields per row, each group's cycle numbers run 1..N with N = its cycle count, VMA in {0,1,1/0,-}, R/W in {0,1}.
# usage: python3 -B -I check_tables.py file...
import sys, collections
bad = 0
for path in sys.argv[1:]:
    groups = collections.OrderedDict()
    for n, line in enumerate(open(path), 1):
        if not line.strip() or line.startswith('#'):
            continue
        f = [x.strip() for x in line.split('|')]
        if len(f) != 8 or f[4] not in ('0', '1', '1/0', '-') or f[6] not in ('0', '1'):
            print(f"{path}:{n}: malformed: {line.rstrip()}"); bad += 1; continue
        groups.setdefault((f[0], f[1]), []).append((int(f[2]), int(f[3])))
    for k, v in groups.items():
        N = v[0][0]
        if [c for _, c in v] != list(range(1, N + 1)) or any(t != N for t, _ in v):
            print(f"{path}: group {k}: cycles {v}"); bad += 1
    print(f"{path}: {len(groups)} groups, {sum(len(v) for v in groups.values())} rows")
print("FAIL" if bad else "OK", bad)
sys.exit(1 if bad else 0)
