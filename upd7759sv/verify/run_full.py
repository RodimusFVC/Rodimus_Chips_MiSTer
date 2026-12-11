#!/usr/bin/env python3
# run_full.py <Vtb_top> <jobs> <out dir> [rand steps per channel] [rand runs] -- the full-volume lockstep run.
#   directed x 3 seeds (full sweeps) + <runs> random runs (3 chips each: 7759, 7759 + start delay 250, 7756)
#   + 4 slow-ROM runs (ROM latency 50..600 clk: the chip falls behind and catches up; compared per step).
# Prints the totals and coverage and writes <out dir>/full_results.txt.
import subprocess, sys, re, os, concurrent.futures as cf

exe, jobs, outdir = sys.argv[1], int(sys.argv[2]), sys.argv[3]
rsteps = int(sys.argv[4]) if len(sys.argv) > 4 else 3000000
runs = int(sys.argv[5]) if len(sys.argv) > 5 else 32

cmds = [("directed", [exe, "directed", str(sd)]) for sd in (1, 2, 3)]
cmds += [("rand", [exe, "rand", str(rsteps), str(5000 + i)]) for i in range(runs)]
cmds += [("rand-lag", [exe, "rand", str(rsteps // 4), str(9000 + i), "lagtest"]) for i in range(4)]

def run(c):
    kind, a = c
    r = subprocess.run(a, capture_output=True, text=True)
    return kind, a, r.returncode, r.stdout + r.stderr

STN = ["IDLE", "DROP_DRQ", "START", "FIRST_REQ", "LAST_SAMPLE", "DUMMY1", "ADDR_MSB", "ADDR_LSB", "DUMMY2",
       "BLOCK_HEADER", "NIBBLE_COUNT", "NIBBLE_MSN", "NIBBLE_LSN"]
steps = {}; evc = 0; mism = 0; clocks = 0
adv = [0] * 26; adp = [0] * 256; rst = [0] * 13; misc = {}
MAXK = ("max_busy", "max_busy_nostall", "max_lat", "max_busy_contract")
MINK = ("min_read_gap", "min_window", "min_window_chip")
bad = []; lines = []
with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
    for kind, a, rc, out in ex.map(run, cmds):
        lines.append("== " + " ".join(os.path.basename(x) for x in a) + "  rc=%d" % rc)
        lines.append("\n".join(l for l in out.strip().split("\n") if not l.startswith("COVADP")))
        if rc != 0 or "PASS" not in out:
            bad.append((a, out[-600:]))
        m = re.search(r"steps=(\d+) event_compares=(\d+) clocks=(\d+) mismatches=(\d+)", out)
        if m:
            s, e, c, mm = map(int, m.groups())
            steps[kind] = steps.get(kind, 0) + s; evc += e; clocks += c; mism += mm
        for tag, arr in (("COVADV", adv), ("COVADP", adp), ("COVRST", rst)):
            m = re.search(r"^%s ([\d ]+)$" % tag, out, re.M)
            if m:
                for i, v in enumerate(int(x) for x in m.group(1).split()):
                    arr[i] += v
        m = re.search(r"^COVMISC (.*)$", out, re.M)
        if m:
            for k, v in re.findall(r"(\w+)=(\d+)", m.group(1)):
                v = int(v)
                if k in MAXK: misc[k] = max(misc.get(k, 0), v)
                elif k in MINK:
                    if v: misc[k] = min(misc.get(k, 1 << 62), v)
                else: misc[k] = misc.get(k, 0) + v
tot = sum(steps.values())
res = ["steps compared: %s, total %d (+ %d compares after pin / data events), %d fabric clocks" % (
           ", ".join("%s %d" % kv for kv in steps.items()), tot, evc, clocks),
       "mismatches: %d, failing runs: %d" % (mism, len(bad)),
       "advances per state (timer path / output-sample path):"]
for i, n in enumerate(STN):
    res.append("  %-13s %12d %12d" % (n, adv[i], adv[13 + i]))
res.append("ADPCM (state, nibble) pairs: %d / 256 hit, min %d, max %d" % (sum(1 for v in adp if v), min(adp), max(adp)))
res.append("chip reset (/RESET falling) while in each state: " + ", ".join("%s %d" % (STN[i], rst[i]) for i in range(13)))
res.append("misc: " + " ".join("%s=%d" % kv for kv in misc.items()))
res.append("RESULT: %s" % ("PASS" if mism == 0 and not bad else "FAILED"))
txt = "\n".join(res)
print(txt)
for a, o in bad:
    print("FAILED RUN:", " ".join(a), "\n", o)
os.makedirs(outdir, exist_ok=True)
open(os.path.join(outdir, "full_results.txt"), "w").write(txt + "\n\n" + "\n".join(lines) + "\n")
sys.exit(0 if mism == 0 and not bad else 1)
