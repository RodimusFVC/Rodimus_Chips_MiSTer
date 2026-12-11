#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> <out dir> -- the full lockstep run: directed, the exhaustive 2^32 operand-pair sweep (X split
# into chunks), random traffic. Prints and saves (<out dir>/full_results.txt) the totals; exit 1 if any run fails.
import re, subprocess, sys, concurrent.futures as cf
exe, jobs, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
runs = [["directed", "1"], ["directed", "2"]]
step = 65536 // 64
runs += [["exh", hex(x), hex(x + step)] for x in range(0, 65536, step)]
runs += [["rand", "4000000", str(s)] for s in range(1, 17)]

def go(args):
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    return args, r.returncode, (r.stdout + r.stderr).strip()

tot = {"clocks": 0, "writes": 0, "resets": 0, "operand pairs": 0, "reads compared": 0}
bad = []
with cf.ThreadPoolExecutor(jobs) as ex:
    for args, rc, txt in ex.map(go, runs):
        if rc != 0 or "PASS" not in txt:
            bad.append((args, txt[-300:]))
            continue
        for k in tot:
            m = re.search(r"(?:: |, )" + k + r" (\d+)", txt)
            tot[k] += int(m.group(1))
lines = ["runs %d, failed %d" % (len(runs), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("exhaustive: every X in 0000-FFFF x every Y in 0000-FFFF (4,294,967,296 pairs, offsets 2 and 3 compared each)")
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if bad else 0)
