#!/usr/bin/env python3
# run_full.py <build dir> [jobs] -- every bench job at both latencies, in parallel; sums the RESULT lines.
# Needs <build dir>/s1/obj/Vtb_top and <build dir>/s2/obj/Vtb_top (make build1 build2).  Writes <build dir>/full_results.txt.
import os, re, sys, subprocess, concurrent.futures as cf

out = sys.argv[1]
jobs = int(sys.argv[2]) if len(sys.argv) > 2 else 16
NKEYS = 15
BUS_KEYS = {0: [7, 8, 9, 0, 3],          # 16B sound: Shinobi, Altered Beast, Center Court LCG keys + 2 synthetic
            1: [10, 1],                  # System 1: Block Gal LCG key + 1 synthetic
            2: [11, 12, 13, 14, 2]}      # System 2: Toki no Senshi, WBML, Ufo Senshi, DakkoChan LCG keys + 1 synthetic
BUS_N = 1000000

work = []
for s in (1, 2):
    exe = os.path.join(out, "s%d" % s, "obj", "Vtb_top")
    work += [(s, "decode", [exe, "decode"]), (s, "keyaddr", [exe, "keyaddr"]),
             (s, "passthru", [exe, "passthru", "20000000", str(10 + s)]),
             (s, "hold", [exe, "hold", "20000000", str(20 + s)])]
    work += [(s, "sweep k%d" % k, [exe, "sweep", str(k)]) for k in range(NKEYS)]
    for b, ks in BUS_KEYS.items():
        for p in (0, 1):
            for k in ks:
                work.append((s, "bus b%d p%d k%d" % (b, p, k), [exe, "bus", str(b), str(p), str(k), str(BUS_N), str(100 * s + 10 * b + p + k)]))

def run(item):
    s, name, cmd = item
    r = subprocess.run(cmd, capture_output=True, text=True)
    m = re.search(r"RESULT job=\S+ stages=\d+ compared=(\d+) mismatches=(\d+)", r.stdout)
    clk = re.search(r"job \S+, (\d+) clocks", r.stdout)
    info = [l.strip() for l in r.stdout.split("\n") if l.strip().startswith(("bus board", "sweep key"))]
    if not m:
        return s, name, 0, -1, 0, info + [(r.stdout + r.stderr)[-300:]]
    return s, name, int(m.group(1)), int(m.group(2)) + (r.returncode != 0 and int(m.group(2)) == 0), int(clk.group(1)) if clk else 0, info

res = []
with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
    for t in ex.map(run, work):
        res.append(t)
        print("S%d %-18s compared %12d  mismatches %d" % (t[0], t[1], t[2], t[3]), flush=True)

lines = []
tot = {1: [0, 0, 0], 2: [0, 0, 0]}
groups = {}
for s, name, n, bad, clk, info in res:
    tot[s][0] += n; tot[s][1] += max(bad, 0) if bad >= 0 else 1; tot[s][2] += clk
    g = name.split()[0]
    groups.setdefault((s, g), [0, 0])
    groups[(s, g)][0] += n
    groups[(s, g)][1] += bad if bad >= 0 else 1
    lines.append("S%d %-18s compared %12d mismatches %d clocks %d" % (s, name, n, bad, clk))
    lines += ["      " + i for i in info]
lines.append("")
for (s, g), (n, bad) in sorted(groups.items()):
    lines.append("S%d %-9s compared %13d mismatches %d" % (s, g, n, bad))
for s in (1, 2):
    lines.append("STAGES=%d total: compared %d, mismatches %d, clocks %d" % (s, tot[s][0], tot[s][1], tot[s][2]))
open(os.path.join(out, "full_results.txt"), "w").write("\n".join(lines) + "\n")
print("\n".join(lines[-(len(groups) + 2):]))
sys.exit(0 if tot[1][1] == 0 and tot[2][1] == 0 else 1)
