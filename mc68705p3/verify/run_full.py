#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> [per_op] [rand_steps] -- the full-volume lockstep run, sharded over processes.
#   directed (3 seeds P5 + 1 seed P3) + every opcode 00..ff x per_op random-state executions (16 shards, 4 of them P3)
#   + 20 x rand_steps random-program steps (5 of them P3).  Prints the totals, writes full_results.txt next to obj/.
import subprocess, sys, re, os, concurrent.futures as cf

exe, jobs = sys.argv[1], int(sys.argv[2])
per_op = int(sys.argv[3]) if len(sys.argv) > 3 else 150000
rsteps = int(sys.argv[4]) if len(sys.argv) > 4 else 3200000

cmds = []
for sd in (1, 2, 3):
    cmds.append(("directed", [exe, "directed", str(sd)]))
cmds.append(("directed", [exe, "directed", "4", "p3"]))
for i in range(16):
    a = [exe, "ops", str(16 * i), str(16 * i + 15), str(per_op), str(1000 + i)] + (["p3"] if i % 4 == 3 else [])
    cmds.append(("ops", a))
for i in range(20):
    a = [exe, "rand", str(rsteps), str(2000 + i)] + (["p3"] if i % 4 == 3 else [])
    cmds.append(("rand", a))

def run(c):
    kind, a = c
    r = subprocess.run(a, capture_output=True, text=True)
    return kind, a, r.returncode, r.stdout + r.stderr

KEYS = ["steps", "mismatches", "irq_entries", "timer_entries", "irq_taken_line_clear", "both_pending", "tir_sets", "toggles",
        "pulse1clk_steps", "multi_toggle_steps", "resets", "reseeds", "writes", "pa_strobes", "clk"]
XKEYS = ["swi_with_masked_pending", "irq_preempts_swi", "bil", "bih", "tog_first_clk", "tog_last_clk", "timer_line_kept_over_reset",
         "masked_cleared_pending"]
tot = {k: 0 for k in KEYS + XKEYS}
steps_by = dict(directed=0, ops=0, rand=0)
p3_steps = 0
cov = [0] * 256
togph = [0] * 8
tcount = [0] * 64
thit = [0] * 16
bad, lines = [], []
with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
    for kind, a, rc, out in ex.map(run, cmds):
        lines.append("== " + " ".join(os.path.basename(x) for x in a) + "  rc=%d" % rc)
        lines.append("\n".join(l for l in out.strip().split("\n") if not l.startswith("COV")))
        if rc != 0 or "PASS" not in out:
            bad.append((a, out))
        m = re.search(r"^steps=.*$", out, re.M)
        if m:
            d = dict(x.split("=") for x in m.group(0).split())
            for k in KEYS:
                tot[k] += int(d[k])
            steps_by[kind] += int(d["steps"])
            if a[-1] == "p3":
                p3_steps += int(d["steps"])
        m = re.search(r"^EXTRA .*$", out, re.M)
        if m:
            d = dict(x.split("=") for x in m.group(0).split()[1:])
            for k in XKEYS:
                tot[k] += int(d[k])
        for tag, arr in (("COV", cov), ("TOGPH", togph), ("TCOUNT", tcount), ("THIT", thit)):
            m = re.search(r"^%s ([\d ]+)$" % tag, out, re.M)
            if m:
                v = [int(x) for x in m.group(1).split()]
                for i in range(len(arr)):
                    arr[i] += v[i]

res = ["steps: directed %d, ops %d, rand %d, total %d (of which on the P3 reference %d)" % (
           steps_by["directed"], steps_by["ops"], steps_by["rand"], sum(steps_by.values()), p3_steps),
       "mismatches: %d" % tot["mismatches"],
       "failures: %d" % len(bad),
       "opcode executions: min %d (opcode %02x), max %d" % (min(cov), cov.index(min(cov)), max(cov)),
       "interrupt entries: /IRQ %d (taken with the line already released %d), timer %d; /IRQ+timer pending together %d" % (
           tot["irq_entries"], tot["irq_taken_line_clear"], tot["timer_entries"], tot["both_pending"]),
       "steps with a masked /IRQ request whose line was already released: %d; SWI with a masked request pending %d; interrupt taken in place of an SWI %d" % (
           tot["masked_cleared_pending"], tot["swi_with_masked_pending"], tot["irq_preempts_swi"]),
       "/IRQ toggles %d (steps with a 1-clk pulse %d, steps with >= 2 toggles %d, on the first clk of a step %d, on its last clk %d)" % (
           tot["toggles"], tot["pulse1clk_steps"], tot["multi_toggle_steps"], tot["tog_first_clk"], tot["tog_last_clk"]),
       "/IRQ toggles by oscillator phase (phase 0..3, other clk / ce clk): " + " ".join(str(x) for x in togph),
       "BIL taken-state executions %d, BIH %d; resets %d (timer line kept asserted over reset %d); state reseeds %d" % (
           tot["bil"], tot["bih"], tot["resets"], tot["timer_line_kept_over_reset"], tot["reseeds"]),
       "TIR set by the counter %d; bus writes compared %d; PA strobes %d; clk simulated %d" % (
           tot["tir_sets"], tot["writes"], tot["pa_strobes"], tot["clk"])]
tab = ["timer: steps counted per [option PGM/MOR][prescaler 0..7][source clock / clock&pin / (off) / pin], zero crossings per prescaler:"]
for mo in range(2):
    for dv in range(8):
        base = (mo * 8 + dv) * 4
        tab.append("  %s /%-3d  clock %9d  clock&pin %9d  pin %9d   crossings %d" % (
            "MOR" if mo else "PGM", 1 << dv, tcount[base], tcount[base + 1], tcount[base + 3], thit[mo * 8 + dv]))
tab.append("opcode coverage (executions of each opcode over all runs):")
for r in range(16):
    tab.append(" ".join("%02x:%d" % (r * 16 + c, cov[r * 16 + c]) for c in range(16)))
outp = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(exe))), "full_results.txt")
open(outp, "w").write("\n".join(res + tab + [""] + lines) + "\n")
print("\n".join(res + tab))
for a, out in bad:
    print("FAILED:", " ".join(a))
    print(out[:3000])
sys.exit(1 if bad or tot["mismatches"] else 0)
