#!/usr/bin/env python3
# z80_margin.py <build dir> -- run the t80sv job (key 7) at Z80 clock-enable periods 2..6 fabric clocks for both latencies
# and print, per hookup, which periods give the identical trace.  Needs <build dir>/z1 and z2 (make z80build).
import os, re, sys, subprocess

out = sys.argv[1]
rows = {}
for s in (1, 2):
    exe = os.path.join(out, "z%d" % s, "obj", "Vtb_z80")
    for d in range(2, 7):
        r = subprocess.run([exe, "3000000", "7", "--div", str(d)], capture_output=True, text=True)
        for line in r.stdout.split("\n"):
            m = re.search(r"\), (block RAM \(latched\)|slow \(latched\)|block RAM \(live bus\)) ports, STAGES=\d: .*?(identical|DIFFERENT)", line)
            if m:
                rows.setdefault((m.group(1), s), []).append((d, m.group(2) == "identical"))
for (hook, s), v in sorted(rows.items()):
    ok = [d for d, good in v if good]
    print("%-22s STAGES=%d: identical at clock-enable period %s; smallest %s" %
          (hook, s, ", ".join(str(d) for d in ok) or "none", min(ok) if ok else "-"))
