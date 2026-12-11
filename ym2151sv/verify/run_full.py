#!/usr/bin/env python3
# run_full.py <out dir> <jobs> [scale] -- full lockstep campaign (<out>/obj/Vtb_top): directed runs + random runs over
# several clock ratios, in parallel. Sums the bench's RESULT lines, intersects the per-run coverage holes (a bin is a
# hole only if no run hit it), writes <out>/full_results.txt. Exit 0 = every run passed with 0 mismatches, no hole,
# no same-address MLAB read + write. (Adapted from ym3526sv/verify/run_full.py, ours.)
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

out, jobs = sys.argv[1], int(sys.argv[2])
scale = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
M = 1000000
exe = "%s/obj/Vtb_top" % out
RUNS = [["directed", str(s)] for s in range(1, 5)]
RUNS += [["rand", str(int(3 * M * scale)), str(1000 + k)] for k in range(8)]             # clock ratio picked per segment
RUNS += [["rand", str(int(3 * M * scale)), str(2000 + k), "2"] for k in range(2)]        # clk = 2 x ce (the minimum)
RUNS += [["rand", str(int(2 * M * scale)), str(3000 + k), "14"] for k in range(3)]       # 50 MHz / 3.58 MHz
RUNS += [["rand", str(int(2 * M * scale)), str(4000 + k), "12", "3"] for k in range(2)]  # 48 MHz / 4 MHz, jittered

def go(args):
    r = subprocess.run(["nice", "-n", "19", exe] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return args, r.returncode, r.stdout

with ThreadPoolExecutor(max_workers=jobs) as ex:
    res = list(ex.map(go, RUNS))

RX = re.compile(r"RESULT (\w+): samples (\d+) clk (\d+) mismatches (\d+) \| por (\d+) resets (\d+) data writes (\d+) \| "
                r"max queue (\d+) max sample computation (\d+) clk \| rw_op (\d+) rw_bank_used (\d+)")
lines, holes = [], None
tot = dict(samples=0, clks=0, mism=0, por=0, resets=0, writes=0)
mq = mp = rw = 0
failed = 0
for args, rc, txt in res:
    m = RX.search(txt)
    h = next((l for l in txt.splitlines() if l.startswith("HOLES")), None)
    if rc != 0 or not m or h is None:
        failed += 1
        bad = [l for l in txt.splitlines() if l.startswith(("MISMATCH", "BENCH"))][:5]
        lines.append("FAIL %s rc=%d %s" % (" ".join(args), rc, " | ".join(bad)))
        if not m:
            continue
    tot["samples"] += int(m.group(2)); tot["clks"] += int(m.group(3)); tot["mism"] += int(m.group(4))
    tot["por"] += int(m.group(5)); tot["resets"] += int(m.group(6)); tot["writes"] += int(m.group(7))
    mq = max(mq, int(m.group(8))); mp = max(mp, int(m.group(9))); rw += int(m.group(10)) + int(m.group(11))
    lines.append("%-28s samples=%s clks=%s mismatches=%s maxq=%s maxproc=%s" % (" ".join(args), m.group(2), m.group(3), m.group(4), m.group(8), m.group(9)))
    for l in txt.splitlines():
        if l.startswith("COVER"):
            lines.append("    " + l)
    hs = set(h.split(":", 1)[1].split()) if h else set()
    holes = hs if holes is None else (holes & hs)
holes = sorted(holes or [])
ok = failed == 0 and tot["mism"] == 0 and not holes and rw == 0
summary = ["== YM2151: TOTAL samples=%d clks=%d mismatches=%d runs=%d failed=%d" % (tot["samples"], tot["clks"], tot["mism"], len(RUNS), failed),
           "power-ons %d, /IC resets %d, data writes %d" % (tot["por"], tot["resets"], tot["writes"]),
           "coverage holes (no run hit the bin): %d %s" % (len(holes), " ".join(holes)),
           "max queue %d / 32, max sample computation %d clk, same-address MLAB read + write %d" % (mq, mp, rw),
           "RESULT %s" % ("PASS" if ok else "FAIL")]
open(out + "/full_results.txt", "w").write("\n".join(lines + [""] + summary) + "\n")
print("\n".join(summary))
sys.exit(0 if ok else 1)
