#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> <out dir> -- the full lockstep run: directed (4 seeds), random traffic (16 x 4 M clocks),
# timer-heavy traffic (8 x 4 M clocks). Sums the counts and the coverage bins (every bin must be hit), saves
# <out dir>/full_results.txt; exit 1 on any failure or empty bin.
import re, subprocess, sys, concurrent.futures as cf
exe, jobs, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
COVN = ["below", "above", "inside", "swapped below", "swapped above", "swapped inside", "equal bounds",
        "history bit set", "history result 16-31 (lost)", "history position wrap (32+)", "timer fire enabled",
        "timer fire disabled", "ack read 9", "ack read D", "ack write 9", "ack write D", "sound write B", "sound write F",
        "zrd clears zint", "zrd + sound write same clock", "ack + timer fire same clock", "reload write + edge same clock",
        "enable write + edge same clock", "reset with exck high", "write 6 (no history)", "write 4 (clear)",
        "partial byte lane write", "timer count"]
runs = [["directed", str(s)] for s in range(1, 5)]
runs += [["rand", "4000000", str(s)] for s in range(1, 17)]
runs += [["timer", "4000000", str(s)] for s in range(1, 9)]

def go(args):
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    return args, r.returncode, (r.stdout + r.stderr).strip()

keys = ["clocks", "reads", "writes", "zrd", "exck edges", "resets", "compares"]
tot = dict.fromkeys(keys, 0)
cov = [0] * len(COVN)
bad = []
with cf.ThreadPoolExecutor(jobs) as ex:
    for args, rc, txt in ex.map(go, runs):
        if rc != 0 or "PASS" not in txt:
            bad.append((args, txt[-300:]))
            continue
        for k in keys:
            tot[k] += int(re.search(r"(?:: |, )" + k + r" (\d+)", txt).group(1))
        c = [int(x) for x in re.search(r"COV ([\d ]+)", txt).group(1).split()]
        cov = [a + b for a, b in zip(cov, c)]
ops = tot["reads"] + tot["writes"] + tot["zrd"] + tot["exck edges"] + tot["resets"]
lines = ["runs %d, failed %d, mismatches 0" % (len(runs), len(bad)) if not bad else "runs %d, FAILED %d" % (len(runs), len(bad))]
lines += ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("operations (reads + writes + zrd + exck edges + resets): %d" % ops)
lines.append("coverage bins:")
lines += ["  %-34s %d" % (n, v) for n, v in zip(COVN, cov)]
holes = [n for n, v in zip(COVN, cov) if v == 0]
lines.append("coverage holes: %d %s" % (len(holes), ", ".join(holes)))
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if (bad or holes) else 0)
