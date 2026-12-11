#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> -- the full-volume lockstep run, sharded over processes.
#   directed (3 seeds) + every opcode 00..ff x 110,000 random-state executions + 16 x 8 M random-program steps.
# Prints the totals and writes build/full_results.txt next to the binary.
import subprocess, sys, re, os, concurrent.futures as cf

exe, jobs = sys.argv[1], int(sys.argv[2])
per_op = int(sys.argv[3]) if len(sys.argv) > 3 else 110000
rsteps = int(sys.argv[4]) if len(sys.argv) > 4 else 8000000

cmds = []
for sd in (1, 2, 3):
    cmds.append(("directed", [exe, "directed", str(sd)]))
for i in range(16):
    cmds.append(("ops", [exe, "ops", str(16 * i), str(16 * i + 15), str(per_op), str(1000 + i)]))
for i in range(16):
    cmds.append(("rand", [exe, "rand", str(rsteps), str(2000 + i)]))

def run(c):
    kind, a = c
    r = subprocess.run(a, capture_output=True, text=True)
    return kind, a, r.returncode, r.stdout + r.stderr

tot = dict(directed=0, ops=0, rand=0)
irq = nest = movx = portw = edges = pulses = 0
mincov = 1 << 60
covtab = {k: [0] * 256 for k in ('directed', 'ops', 'rand')}
mism = 0
bad = []
lines = []
with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
    for kind, a, rc, out in ex.map(run, cmds):
        lines.append("== " + " ".join(os.path.basename(x) for x in a) + "  rc=%d" % rc)
        lines.append(out.strip())
        if rc != 0 or "PASS" not in out:
            bad.append((a, out))
        m = re.search(r"steps=(\d+) mismatches=(\d+) irq_entries=(\d+) nested_steps=(\d+) movx_events=(\d+) port_events=(\d+) line_edges=(\d+) pulses=(\d+)", out)
        if m:
            s, mm, i_, n_, mx, pw, ed, pu = map(int, m.groups())
            tot[kind] += s; mism += mm; irq += i_; nest += n_; movx += mx; portw += pw; edges += ed; pulses += pu
        m = re.search(r"^COV ([\d ]+)$", out, re.M)
        if m:
            v = [int(x) for x in m.group(1).split()]
            for i in range(256):
                covtab[kind][i] += v[i]
        m = re.search(r"coverage: executed-opcode count min=(\d+)", out)
        if m:
            mincov = min(mincov, int(m.group(1)))
allcov = [sum(covtab[k][i] for k in covtab) for i in range(256)]
mincov = min(allcov)
tab = ["opcode coverage (executions of each opcode over all runs; ops / rand / directed / total):"]
for r in range(16):
    tab.append(" ".join("%02x:%d" % (r * 16 + c, allcov[r * 16 + c]) for c in range(16)))
res = ["steps: directed %d, ops %d, rand %d, total %d" % (tot["directed"], tot["ops"], tot["rand"], sum(tot.values())),
       "mismatches: %d" % mism,
       "per-opcode executions (min over the 256 opcodes, counting the executed opcode of every step): %d" % mincov,
       "interrupt entries %d, nested-state steps %d, MOVX events %d, port-write events %d, line edges %d, pulses %d" % (irq, nest, movx, portw, edges, pulses),
       "failures: %d" % len(bad),
       "opcode executions: min %d (opcode %02x), max %d, all 256 opcodes >= 100000: %s, 0xA5 executed %d times" % (
           min(allcov), allcov.index(min(allcov)), max(allcov), min(allcov) >= 100000, allcov[0xa5])] + tab
outp = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(exe))), "full_results.txt")
open(outp, "w").write("\n".join(res + [""] + lines) + "\n")
print("\n".join(res))
for a, out in bad:
    print("FAILED:", " ".join(a))
    print(out[:3000])
sys.exit(1 if bad or mism else 0)
