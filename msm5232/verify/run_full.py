#!/usr/bin/env python3
# run_full.py <build dir> -- the full lockstep campaign, one process at a time (machine heavy-job limit): every
# stimulus mode on the three board configurations at clk / ce 14 (the contract minimum), 24 (Taito: 48 MHz / 2 MHz) and
# 14-30 with jitter. Sums the PASS lines, unions the coverage bins (a bin never hit by any run = a hole), saves
# <build dir>/full_results.txt; exit 1 if any run fails or a bin is a hole.
import os, re, subprocess, sys
out = sys.argv[1]
RAT = [["r14-14"], ["r24-24"], ["r14-30", "j"]]
plan = []
for cfg, scale in (("a", 1.0), ("b", 0.5), ("c", 0.5)):
    seed = {"a": 100, "b": 200, "c": 300}[cfg]
    for i, r in enumerate(RAT):
        for mode, n in (("music", 2000000), ("chaos", 2000000), ("edge", 1000000)):
            plan.append((cfg, [mode, str(int(n * scale)), str(seed + i)] + r))
    for i, r in enumerate((RAT[0], RAT[2])):
        plan.append((cfg, ["env", str(int(4000000 * scale)), str(seed + 10 + i)] + r))
keys = ["samples", "clocks", "writes", "soft resets", "divisions", "compares"]
tot = dict.fromkeys(keys, 0)
cov = {}
bad = []
busy = 0
for cfg, args in plan:
    exe = os.path.join(out, "obj_" + cfg, "Vtb_top")
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    txt = (r.stdout + r.stderr).strip()
    if r.returncode != 0 or "PASS" not in txt:
        bad.append((cfg, args, txt[-400:]))
        print("FAILED", cfg, " ".join(args), txt[-400:], flush=True)
        continue
    for k in keys:
        tot[k] += int(re.search(r"(?:: |, )" + k + r" (\d+)", txt).group(1))
    busy = max(busy, int(re.search(r"max busy (\d+)", txt).group(1)))
    for name, val in re.findall(r" (\w+)=(\d+)", txt.split("COV", 1)[1]):
        cov[name] = cov.get(name, 0) + int(val)
    print("ok", cfg, " ".join(args), flush=True)
holes = sorted(k for k, v in cov.items() if v == 0)
lines = ["runs %d, failed %d" % (len(plan), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("max computation (tick to sample_ce): %d clk" % busy)
lines.append("coverage bins %d, hit %d, holes %d %s" % (len(cov), len(cov) - len(holes), len(holes), " ".join(holes)))
lines.append("bins: " + " ".join("%s=%d" % kv for kv in sorted(cov.items())))
for c, a, t in bad:
    lines.append("FAILED cfg %s %s: %s" % (c, " ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines[:-1]))
sys.exit(1 if bad or holes else 0)
