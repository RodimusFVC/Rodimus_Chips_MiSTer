#!/usr/bin/env python3
# run_full.py <build dir> -- the full lockstep run, one process at a time (machine heavy-job limit), for every
# configuration (a = CH 4 / W 18, b = CH 1 / W 16, c = CH 3 / W 19): exhaustive (volume, input) pairs and random
# traffic. Prints and saves (<build dir>/full_results.txt) the totals; exit 1 if any run fails.
import os, re, subprocess, sys
out = sys.argv[1]
runs = []
for c in "abc":
    exe = os.path.join(out, "obj_" + c, "Vtb_top")
    runs += [(c, exe, ["exh", "1"])]
    runs += [(c, exe, ["rand", "20000000", str(s)]) for s in range(1, 5)]
keys = ["clocks", "samples", "pairs", "volume changes", "resets", "compares"]
tot = dict.fromkeys(keys, 0)
bad = []
for c, exe, args in runs:
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    txt = (r.stdout + r.stderr).strip()
    if r.returncode != 0 or "PASS" not in txt:
        bad.append((c, args, txt[-300:]))
        continue
    for k in keys:
        tot[k] += int(re.search(r"(?:: |, )" + k + r" (\d+)", txt).group(1))
lines = ["runs %d, failed %d" % (len(runs), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("exhaustive: every volume 0-15 x every input value of the width (2^18 / 2^16 / 2^19), on the rotating channels")
for c, a, t in bad:
    lines.append("FAILED cfg %s %s: %s" % (c, " ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if bad else 0)
