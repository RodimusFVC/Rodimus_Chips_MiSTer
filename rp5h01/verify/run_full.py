#!/usr/bin/env python3
# run_full.py <Vtb_top> <out dir> -- the full lockstep run, one process at a time (machine heavy-job limit): the
# exhaustive state x pin sweep and random traffic over 8 seeds. Prints and saves (<out dir>/full_results.txt) the
# totals; exit 1 if any run fails.
import re, subprocess, sys
exe, out = sys.argv[1], sys.argv[2]
runs = [["exh"]] + [["rand", "20000000", str(s)] for s in range(1, 9)]
keys = ["clocks", "por", "rom writes", "transitions", "compares"]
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
lines.append("exhaustive: every state (counter 0-127 x mode x old RESET x old CLOCK) x every pin combination "
             "(/CE, TEST, CLOCK, RESET, CS) = 1,024 x 32 transitions, a fresh random PROM each")
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if bad else 0)
