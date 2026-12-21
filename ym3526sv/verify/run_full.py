#!/usr/bin/env python3
# run_full.py <out dir> <jobs> [scale] [objs] -- full lockstep campaign per bench configuration (<out>/obj<n>/Vtb_top:
# 0 = TYPE 0 vs YM3526, 1 = TYPE 1 vs YM3812, 2 = TYPE 2 opl2 = 0 vs YM3526, 3 = TYPE 2 opl2 = 1 vs YM3812; objs =
# comma list, default 0,1,2,3): directed runs + random runs over several clock ratios, in parallel. Sums the bench's
# RESULT / COV lines per configuration, lists coverage holes, writes <out>/full_results.txt. Exit 0 = every run passed
# with 0 mismatches and no hole. Configurations 2 / 3 run the same stimulus as 0 / 1 (the bench seeds and stimulus
# follow the reference chip). 6 = TYPE 3 vs Y8950 (2026-12-13; Y8950 bins replace the status / opl2 bins). (Adapted from
# ym2413sv/verify/run_full.py, ours.)
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

out, jobs = sys.argv[1], int(sys.argv[2])
scale = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
OBJS = [int(x) for x in sys.argv[4].split(",")] if len(sys.argv) > 4 else [0, 1, 2, 3]
NAMES = {0: "YM3526", 1: "YM3812", 2: "T2sel0_YM3526", 3: "T2sel1_YM3812", 6: "Y8950"}
M = 1000000
RUNS = []
for t in OBJS:
    exe = "%s/obj%d/Vtb_top" % (out, t)
    R = [["directed", str(s)] for s in range(1, 5)]
    R += [["rand", str(int(4 * M * scale)), str(1000 + k)] for k in range(8)]             # clock ratio picked per segment
    R += [["rand", str(int(4 * M * scale)), str(2000 + k), "2"] for k in range(2)]        # clk = 2 x ce (the minimum)
    R += [["rand", str(int(1 * M * scale)), str(3000 + k), "16"] for k in range(3)]       # 48-50 MHz / 3 MHz
    R += [["rand", str(int(1 * M * scale)), str(4000 + k), "12", "3"] for k in range(2)]  # 48 MHz / 4 MHz, jittered
    RUNS += [(t, exe, r) for r in R]

def go(item):
    t, exe, args = item
    r = subprocess.run(["nice", "-n", "19", exe] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return t, args, r.returncode, r.stdout

with ThreadPoolExecutor(max_workers=jobs) as ex:
    res = list(ex.map(go, RUNS))

def need_bins(t):
    need = ["egst.%s" % s for s in ("AT", "DC", "SU", "RL")]
    need += ["trans." + x for x in ("AT>AT", "AT>DC", "AT>SU", "AT>RL", "DC>DC", "DC>SU", "DC>RL", "SU>SU", "SU>RL",
                                    "RL>AT", "RL>DC", "RL>SU", "RL>RL")]
    for st in ("AT", "DC", "SU", "RL"):
        need += ["rate_%s.%d" % (st, r) for r in [0] + list(range(4, 64))]
    need += ["ws.m0", "ws.c0"] + (["ws.%s%d" % (o, k) for o in "mc" for k in (1, 2, 3)] if t % 2 == 1 else [])
    if t in (2, 3):
        need += ["opl2." + k for k in ("resets", "noise_high_clks", "wse_on_writes", "e0_f5_writes")]
    need += ["alg.0", "alg.1"] + ["fb.%d" % k for k in range(8)]
    for g in ("am", "pm", "egt", "ksr"):
        need += ["%s.%s" % (g, k) for k in ("m0", "m1", "c0", "c1")]
    need += ["ksl.%s%d" % (o, k) for o in "mc" for k in range(4)]
    for g in ("mult", "ar", "dr", "sl", "rr"):
        need += ["%s.%d" % (g, k) for k in range(16)]
    need += ["blk.%d" % k for k in range(8)] + ["tl8.%d" % k for k in range(8)]
    need += ["glob." + k for k in ("nts0", "nts1", "amd0", "amd1", "pmd0", "pmd1", "pm_wrap12")]
    need += ["rhythm." + k for k in ("samples", "BD", "SD", "TOM", "TC", "HH", "act6", "act7", "act8", "bd_alg1")]
    need += ["events." + k for k in ("keyon_at", "keyon_instant", "at_to_dc", "to_su", "keyoff")]
    need += ["boundary.prep_37f", "boundary.prep_380"]
    need += ["engine." + k for k in ("stale_active", "prep_by_count", "prep_by_write", "am_wraps", "pm_wraps", "prep_count_mask", "frozen_fb")]
    need += ["timer." + k for k in ("a_exp", "b_exp", "a_load", "a_stop", "b_stop", "flag_reset_a", "flag_reset_b", "mask_hides",
                                    "unmask_shows", "irq_reset", "irq_rise", "irq_fall", "reset_running")]
    need += ["bload.%d" % k for k in range(16)]
    need += ["csm." + k for k in ("keyon_ops", "exp_and_write", "exp_and_tick", "queue", "after_tick", "exp_csm_off")]
    if t == 6:
        need += ["status.a1"] + ["ystatus.s%02x" % v for v in (0x00, 0x01, 0x88, 0x89, 0x90, 0x91, 0x98, 0x99, 0xc0, 0xa0, 0xe0,
                                                             0xc8, 0xa8, 0xe8, 0xc9, 0xa9)]
        need += ["yirq." + k for k in ("irq_ab", "unmask_show", "irst_clear", "rise_masked", "rise_eos", "rise_brdy", "clr_brdy",
                                       "mskw_clear", "rd_clear")]
        need += ["ynib.%d" % k for k in range(16)]
        need += ["ydec." + k for k in ("step_min", "step_max", "acc_hi", "acc_lo", "out_nz", "interp", "lvl_max")]
        need += ["yplay." + k for k in ("cpu", "rom", "ram8", "ram1", "cpu_take", "limit_wrap", "hi_addr", "end_rep", "start", "stop", "rst_flag")]
        need += ["yeos." + k for k in ("end", "rep", "drain", "drain_rep", "rec", "clr04")]
        need += ["ymem." + k for k in ("rd", "wr", "lat0", "lat1", "lat2_8", "lat9_48", "cancel_buf", "cancel_cpd", "ic_pending", "rec_w", "supp_w")]
        need += ["yread." + k for k in ("r0f", "r0f_pad", "r0f_zero", "r05", "r19", "r1a", "r09", "other", "w0f_read", "w0f_cpu", "status", "st_clear")]
        need += ["yport." + k for k in ("kb_w", "io_w", "io_partial", "tick_wr", "tick_start")]
    else:
        need += ["status." + k for k in ("s06", "sa6", "sc6", "se6", "a1")]
    need += ["bus." + k for k in ("resets", "poweron", "same_clk_tick", "clk_before_tick", "clk_after_tick", "during_sample",
                                  "addronly", "dataonly")]
    need += ["bus2.reset_and_write", "bus2.reset_write_tick", "clamp.hi", "clamp.lo"]
    need += ["fexp.%s%d" % (s, e) for s in "pn" for e in range(1, 8)]
    return need

lines = []
summary = []
allok = True
for t in OBJS:
    name = NAMES[t]
    tot = {"samples": 0, "clks": 0, "mismatches": 0}
    cov, mx, rng = {}, {}, {}
    failed = 0
    nruns = 0
    for tt, args, rc, txt in res:
        if tt != t:
            continue
        nruns += 1
        m = re.search(r"RESULT samples=(\d+) clks=(\d+) mismatches=(\d+)", txt)
        if rc != 0 or not m:
            failed += 1
            bad = [l for l in txt.splitlines() if l.startswith(("MISMATCH", "BENCH"))][:5]
            lines.append("FAIL %s %s rc=%d %s" % (name, " ".join(args), rc, " | ".join(bad)))
            if not m:
                continue
        tot["samples"] += int(m.group(1)); tot["clks"] += int(m.group(2)); tot["mismatches"] += int(m.group(3))
        lines.append("%s %-30s samples=%s clks=%s mismatches=%s" % (name, " ".join(args), m.group(1), m.group(2), m.group(3)))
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
    need = need_bins(t)
    holes = [k for k in need if cov.get(k, 0) == 0]
    invariant = [k for k in ("engine.masked_nonquiet", "statx.other", "rwcheck.op", "rwcheck.ch", "rwcheck.bank_used") if cov.get(k, 0) != 0]
    ok = failed == 0 and tot["mismatches"] == 0 and not invariant and not holes
    allok &= ok
    summary.append("== %s: TOTAL samples=%d clks=%d mismatches=%d runs=%d failed=%d" % (name, tot["samples"], tot["clks"], tot["mismatches"], nruns, failed))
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
print("\n".join(l for l in summary if not l.startswith("cov ")))
sys.exit(0 if allok else 1)
