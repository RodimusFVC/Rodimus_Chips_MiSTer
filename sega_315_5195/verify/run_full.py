#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> <out dir> -- the full lockstep run: directed (8 seeds), every size / base (4 seeds),
# overlaps (4 seeds), random traffic (48 x 8 M clocks, each over 4 random board configurations). Sums the counts and the
# coverage bins (every bin must be hit), saves <out dir>/full_results.txt; exit 1 on any failure or empty bin.
import re, subprocess, sys, concurrent.futures as cf
exe, jobs, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
COVN = (["region %d won a read" % n for n in range(8)] + ["region %d won a write" % n for n in range(8)] +
        ["region %d won at size code %d" % (n, s) for n in range(8) for s in range(4)] +
        ["register %02X read" % k for k in range(32)] + ["register %02X written" % k for k in range(32)] +
        ["overlap (2+ regions cover, lowest claimed wins)", "read fell through a covering region",
         "write fell through a covering region", "read fell through a ROM region (no ROM there / write-only)",
         "open bus via a CPU register read", "open bus via a transfer read", "UDS-only register read (FF00, no effect)",
         "UDS-only register write (no effect)", "transfer read of a region", "transfer write to a region",
         "transfer read of the registers", "transfer write to the registers", "nested transfer (write to 05 = 02)",
         "latch read + register 03 write, one clock", "register 03 read + latch write, one clock",
         "iack of the held level", "iack of another level", "iack + register 04 write, one clock",
         "cpu_rst rises", "cpu_rst falls"] +
        ["ROM board %s" % b for b in ("171-5358 small", "171-5358", "171-5521", "171-5704", "171-5797", "Korean")] +
        ["board target %s" % t for t in ("none (absorbed write)", "IO", "PAL", "TILE", "TEXT", "SPR", "WRAM", "ROM", "tile bank",
                                         "compare chip 2", "math", "YM2413")] +
        ["transfer address bit 24 dropped", "pass-through with board wait states", "CPU waits for an MCU op",
         "MCU waits for a CPU access"])
runs = [["directed", str(s)] for s in range(1, 9)]
runs += [["sizes", str(s)] for s in range(1, 5)]
runs += [["overlap", str(s)] for s in range(1, 5)]
runs += [["rand", "8000000", str(s)] for s in range(1, 49)]

def go(args):
    r = subprocess.run([exe] + args, capture_output=True, text=True)
    return args, r.returncode, (r.stdout + r.stderr).strip()

keys = ["clocks", "cpu region reads", "cpu region writes", "cpu register reads", "cpu register writes", "mcu reads",
        "mcu writes", "transfers", "transfer board accesses", "latch reads", "latch writes", "iacks", "resets", "configs",
        "board accesses", "compares"]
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
        assert len(c) == len(COVN), (len(c), len(COVN))
        cov = [a + b for a, b in zip(cov, c)]
ops = sum(tot[k] for k in keys[1:7]) + tot["latch reads"] + tot["latch writes"] + tot["iacks"] + tot["resets"]
lines = ["runs %d, failed %d, mismatches 0" % (len(runs), len(bad)) if not bad else "runs %d, FAILED %d" % (len(runs), len(bad))]
lines += ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("operations (CPU + MCU accesses, latch reads / writes, iacks, resets): %d" % ops)
lines.append("coverage bins (%d):" % len(COVN))
lines += ["  %-56s %d" % (n, v) for n, v in zip(COVN, cov)]
holes = [n for n, v in zip(COVN, cov) if v == 0]
lines.append("coverage holes: %d %s" % (len(holes), ", ".join(holes)))
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(1 if (bad or holes) else 0)
