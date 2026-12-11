#!/usr/bin/env python3
"""run_full.py <Vtb_top> <jobs> <out dir>: the definition-of-done lockstep run (>= 100 M chip-clock steps).
Runs the directed suite with several seeds plus random traffic (dense / sparse, several cen spacings) in parallel,
sums steps / compares / mismatches and the coverage counters, and writes <out dir>/full_results.txt."""
import subprocess, sys, os, re
from concurrent.futures import ThreadPoolExecutor

exe, jobs, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
runs = [["directed", str(s)] for s in (1, 2, 3, 4)]
seed = 100
for (n, cmin, cmax, dense, count) in [(8000000, 8, 16, 1, 4), (8000000, 8, 8, 1, 2), (8000000, 12, 12, 1, 2), (8000000, 9, 24, 1, 2),
                                       (10000000, 8, 16, 0, 3), (4000000, 1, 3, 1, 2), (4000000, 2, 2, 1, 1)]:
    for _ in range(count):
        seed += 1
        runs.append(["rand", str(n), str(seed), str(cmin), str(cmax), str(dense)])

def go(args):
    p = subprocess.run([exe] + args, capture_output=True, text=True)
    return args, p.returncode, p.stdout + p.stderr

DUT_KEYS = ["ticks", "compares", "mism", "ticks_ym", "resets_ym0", "resets_ym1", "ysel_flips"]
def dut_rows(text, duts):
    # per configuration totals from the bench's "DUT <n> <name> key value ..." lines
    for line in text.split("\n"):
        f = line.split()
        if len(f) < 3 or f[0] != "DUT": continue
        kv, key = {}, None
        for x in f[3:]:
            if x.isdigit():
                if key is not None and key not in kv: kv[key] = x
            else: key = x
        cur = duts.setdefault(f[2], [0] * len(DUT_KEYS))
        for j, k in enumerate(DUT_KEYS): cur[j] += int(kv.get(k, 0))

duts = {}
tot = {"steps": 0, "clk": 0, "compares": 0, "skipped": 0, "reads": 0, "short": 0, "port": 0, "samples": 0, "mism": 0}
cov = {}
fails = []
log = []
with ThreadPoolExecutor(max_workers=jobs) as ex:
    for args, rc, text in ex.map(go, runs):
        log.append("### " + " ".join(args) + " (exit %d)\n" % rc + text)
        m = re.search(r"== \w+: (\d+) steps, (\d+) clk, (\d+) state compares \((\d+) skipped while busy\), (\d+) reads \((\d+) 1-clk, not compared\), (\d+) port events, (\d+) samples, mismatches (\d+)", text)
        if rc != 0 or not m:
            fails.append(" ".join(args))
        if m:
            for k, g in zip(["steps", "clk", "compares", "skipped", "reads", "short", "port", "samples", "mism"], m.groups()):
                tot[k] += int(g)
        dut_rows(text, duts)
        for line in text.split("\n"):
            if line.startswith("COV "):
                f = line.split()
                # name followed by numbers, or name value name value ...
                if all(x.isdigit() for x in f[2:]):
                    cur = cov.setdefault(f[1], [0] * (len(f) - 2))
                    for i, x in enumerate(f[2:]): cur[i] += int(x)
                else:
                    toks = f[1:]
                    i = 0
                    while i < len(toks):
                        name = toks[i]; i += 1
                        vals = []
                        while i < len(toks) and toks[i].isdigit():
                            vals.append(int(toks[i])); i += 1
                        cur = cov.setdefault(name, [0] * len(vals))
                        for j, x in enumerate(vals): cur[j] += x

res = []
res.append("runs: %d (%d failed)" % (len(runs), len(fails)))
res.append("steps %d  clk %d  state compares %d (+%d skipped while busy)  reads %d (%d 1-clk not compared)  port events %d  samples %d  MISMATCHES %d"
           % (tot["steps"], tot["clk"], tot["compares"], tot["skipped"], tot["reads"], tot["short"], tot["port"], tot["samples"], tot["mism"]))
for k, v in cov.items():
    res.append("COV %-16s %s" % (k, " ".join(str(x) for x in v)))
for name, v in duts.items():
    res.append("DUT %-15s %s" % (name, "  ".join("%s %d" % (k, x) for k, x in zip(DUT_KEYS, v))))
for f in fails: res.append("FAILED: " + f)
os.makedirs(out, exist_ok=True)
open(os.path.join(out, "full_results.txt"), "w").write("\n".join(res) + "\n")
open(os.path.join(out, "full_log.txt"), "w").write("\n".join(log))
print("\n".join(res))
sys.exit(1 if fails or tot["mism"] else 0)
