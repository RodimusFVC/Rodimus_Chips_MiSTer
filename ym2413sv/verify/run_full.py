#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> <out dir> [scale] -- full lockstep campaign: directed runs + random runs over several
# clock ratios, in parallel. Sums the bench's RESULT / COV lines, lists coverage holes, writes
# <out dir>/full_results.txt. Exit 0 = every run passed with 0 mismatches.
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

exe, jobs, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
scale = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0
M = 1000000
RUNS = [["directed", str(s)] for s in range(1, 5)]
RUNS += [["rand", str(int(4 * M * scale)), str(1000 + k)] for k in range(16)]                 # clock ratio picked per segment
RUNS += [["rand", str(int(5 * M * scale)), str(2000 + k), "2"] for k in range(8)]             # clk = 2 x ce (the minimum)
RUNS += [["rand", str(int(1 * M * scale)), str(3000 + k), "14"] for k in range(8)]            # 50 MHz / 3.58 MHz
RUNS += [["rand", str(int(1 * M * scale)), str(4000 + k), "10", "3"] for k in range(4)]       # 48 MHz / 5 MHz, jittered

def go(args):
    r = subprocess.run([exe] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return args, r.returncode, r.stdout

with ThreadPoolExecutor(max_workers=jobs) as ex:
    res = list(ex.map(go, RUNS))

tot = {"samples": 0, "clks": 0, "mismatches": 0}
cov = {}
mx = {}
rng = {}
lines = []
failed = 0
for args, rc, txt in res:
    m = re.search(r"RESULT samples=(\d+) clks=(\d+) mismatches=(\d+)", txt)
    if rc != 0 or not m:
        failed += 1
        bad = [l for l in txt.splitlines() if l.startswith(("MISMATCH", "BENCH"))][:5]
        lines.append("FAIL %s rc=%d %s" % (" ".join(args), rc, " | ".join(bad)))
        if not m:
            continue
    tot["samples"] += int(m.group(1)); tot["clks"] += int(m.group(2)); tot["mismatches"] += int(m.group(3))
    lines.append("%-28s samples=%s mismatches=%s" % (" ".join(args), m.group(1), m.group(3)))
    for l in txt.splitlines():
        if not l.startswith("COV "):
            continue
        parts = l.split()
        grp = parts[1]
        for kv in parts[2:]:
            k, v = kv.split("=", 1)
            key = grp + "." + k
            if ".." in v:
                a, b = v.split("..")
                lo, hi = rng.get(key, (0, 0))
                rng[key] = (min(lo, int(a)), max(hi, int(b)))
            elif k.startswith("max_"):
                mx[key] = max(mx.get(key, 0), int(v))
            else:
                cov[key] = cov.get(key, 0) + int(v)

# bins that must be non-zero (reachable by construction; see README / REPORT)
need = ["egst.%s" % s for s in ("DP", "AT", "DC", "SU", "RL")]
need += ["trans." + t for t in ("DP>DP", "DP>AT", "DP>RL", "AT>AT", "AT>DC", "AT>SU", "AT>RL", "DC>DC", "DC>SU", "DC>RL",
                                "SU>SU", "SU>RL", "RL>DP", "RL>AT", "RL>DC", "RL>SU", "RL>RL")]
need += ["rate_DP.48"]
for st in ("AT", "DC", "SU", "RL"):
    need += ["rate_%s.%d" % (st, r) for r in [0] + list(range(4, 64))]
need += ["rate_RL.20", "rate_RL.28"]
need += ["inst.%d" % k for k in range(19)] + ["fb.%d" % k for k in range(8)]
for g in ("ws", "am", "pm", "ksr"):
    need += ["%s.%s" % (g, k) for k in ("m0", "m1", "c0", "c1")]
need += ["ksl.%s%d" % (o, k) for o in "mc" for k in range(4)]
need += ["egt.0", "egt.1", "sus.0", "sus.1"]
for g in ("mult", "ar", "dr", "sl", "rr", "vol"):
    need += ["%s.%d" % (g, k) for k in range(16)]
need += ["blk.%d" % k for k in range(8)]
need += ["rhythm." + k for k in ("samples", "BD", "SD", "TOM", "TC", "HH", "act6", "act7", "act8", "clamp")]
need += ["events." + k for k in ("keyon_dp", "keyon_at", "keyon_instant", "dp_to_at", "at_to_dc", "to_su", "keyoff")]
need += ["engine." + k for k in ("stale_active", "prep_by_count", "prep_by_write", "am_wraps", "pm_wraps", "prep_count_mask")]
need += ["bus." + k for k in ("resets", "poweron", "same_clk_tick", "clk_before_tick", "clk_after_tick", "during_sample")]
need += ["bus2.reset_and_write", "bus2.reset_write_tick"]
need += ["boundary." + k for k in ("keyon_1fe", "keyon_1ff", "keyon_200", "keyon_201", "prep_37f", "prep_380")]
holes = [k for k in need if cov.get(k, 0) == 0]
invariant = [k for k in ("engine.masked_nonquiet",) if cov.get(k, 0) != 0]

summary = []
summary.append("TOTAL samples=%d clks=%d mismatches=%d runs=%d failed=%d" % (tot["samples"], tot["clks"], tot["mismatches"], len(RUNS), failed))
summary.append("coverage bins required: %d, holes: %d %s" % (len(need), len(holes), " ".join(holes)))
if invariant:
    summary.append("INVARIANT VIOLATED: " + " ".join(invariant))
summary.append("max: " + " ".join("%s=%d" % kv for kv in sorted(mx.items())))
summary.append("ranges: " + " ".join("%s=%d..%d" % (k, a, b) for k, (a, b) in sorted(rng.items())))
groups = {}
for k, v in cov.items():
    g, n = k.split(".", 1)
    groups.setdefault(g, []).append((n, v))
def keyf(item):
    n = item[0]
    return (0, int(n)) if n.isdigit() else (1, n)
for g in sorted(groups):
    summary.append("cov %s: %s" % (g, " ".join("%s=%d" % kv for kv in sorted(groups[g], key=keyf))))
text = "\n".join(lines + [""] + summary) + "\n"
open(out + "/full_results.txt", "w").write(text)
print("\n".join(summary))
sys.exit(0 if (failed == 0 and tot["mismatches"] == 0 and not invariant) else 1)
