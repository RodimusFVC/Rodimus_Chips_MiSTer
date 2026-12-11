#!/usr/bin/env python3
# run_full.py <Vtb_top> <out dir> -- the full lockstep run, one process at a time (machine heavy-job limit):
# the exhaustive state x operation sweep (one run per count value) and random traffic. Prints and saves
# (<out dir>/full_results.txt) the totals; exit 1 if any run fails.
import re, subprocess, sys
exe, out = sys.argv[1], sys.argv[2]
runs = [["exh", str(c), str(c + 1)] for c in range(8)]
runs += [["rand", "20000000", str(s)] for s in range(1, 9)]
keys = ["clocks", "data writes", "count writes", "resets", "transitions", "compares"]
tot = dict.fromkeys(keys, 0)
bad = []
for args in runs:
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    txt = (r.stdout + r.stderr).strip()
    if r.returncode != 0 or "PASS" not in txt:
        bad.append((args, txt[-300:]))
        continue
    for k in keys:
        tot[k] += int(re.search(r"(?:: |, )" + k + r" (\d+)", txt).group(1))
lines = ["runs %d, failed %d" % (len(runs), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("exhaustive: every state (window 0000-7FFF x count 0-7) x every operation (data write 00-FF, count write "
             "00-FF, both in one clock 00-FF, idle, reset) = 262,144 x 770 transitions")
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if bad else 0)
