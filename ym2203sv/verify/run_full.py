#!/usr/bin/env python3
# run_full.py <build dir> -- the full lockstep campaign, one process at a time (machine heavy-job limit): every
# stimulus mode at clk / ce 8 (the contract minimum), 12 (48 MHz / 4 MHz, lkage), 16 (48 MHz / 3 MHz) and 8-24 with
# jitter. Sums the PASS lines, unions the coverage bins (a required bin never hit = a hole), saves
# <build dir>/full_results.txt; exit 1 if any run fails or a required bin is a hole.
import os, re, subprocess, sys
out = sys.argv[1]
exe = os.path.join(out, "obj", "Vtb_top")
RAT = [["r8-8"], ["r12-12"], ["r16-16"], ["r8-24", "j"]]
MODES = [("music", 2000000), ("chaos", 1000000), ("timers", 1000000), ("ssg", 1000000), ("edge", 1000000), ("quiet", 2000000)]
REQUIRED = (["alg_%d_active" % a for a in range(8)] + ["ssgeg_mode%d_invert_change" % m for m in range(8)] +
            ["fm_tick_prescale_%d" % p for p in (2, 3, 6)] + ["resample_p6_step%d" % s for s in range(4)] +
            ["resample_p3_step0", "resample_p3_step1", "resample_p2_step0", "resample_p2_step1"] +
            ["ssg_env_step_shape%d" % s for s in range(16)] +
            ["ssg_env_hold_shape%d" % s for s in (0, 1, 2, 3, 4, 5, 6, 7, 9, 11, 13, 15)] +
            ["eg_1_to_2", "eg_2_to_3", "eg_1_to_4", "eg_2_to_4", "eg_3_to_4", "eg_4_to_1", "eg_3_to_1", "eg_2_to_1",
             "busy_seen", "status_flag_seen", "data_read_ssg", "data_read_port", "irq_rise", "irq_fall",
             "timer_a_expiry", "timer_b_expiry", "timer_b_load", "csm_expiry", "csm_in_tick_clk", "csm_source_pending",
             "ch3_special_mode_active", "feedback_active", "ssgeg_restart", "key_on", "key_off", "periodic_prepare",
             "fm_clamp", "prescale_to_2", "prescale_to_3", "prescale_to_6", "port_a_write", "port_b_write", "ic_reset",
             "ic_reset_timers_running", "power_on", "event_in_tick_clk", "ssg_noise_step", "ssg_noise_step_period0",
             "ssg_tone_period0", "ssg_env_output", "ssg_fixed_output", "write_prescale_addr"])
keys = ["ticks", "samples", "clocks"]
tot = dict.fromkeys(keys, 0)
cov, bad, mp = {}, [], 0
seed = 1000
for mode, n in MODES:
    for r in RAT:
        seed += 1
        args = [mode, str(n), str(seed)] + r
        res = subprocess.run([exe] + args, capture_output=True, text=True)
        txt = (res.stdout + res.stderr).strip()
        if res.returncode != 0 or "PASS" not in txt:
            bad.append((args, txt[-400:]))
            print("FAILED", " ".join(args), txt[-300:], flush=True)
            continue
        for k in keys:
            tot[k] += int(re.search(r"(?:: |, )" + k + r" (\d+)", txt).group(1))
        mp = max(mp, int(re.search(r"max processing (\d+)", txt).group(1)))
        for name, val in re.findall(r" (\w+)=(\d+)", txt.split("COV", 1)[1]):
            cov[name] = cov.get(name, 0) + int(val)
        print("ok", " ".join(args), flush=True)
holes = [k for k in REQUIRED if cov.get(k, 0) == 0]
lines = ["runs %d, failed %d" % (len(MODES) * len(RAT), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("max processing (tick to sample_ce): %d clk" % mp)
lines.append("required coverage bins %d, holes %d %s; bins seen %d" % (len(REQUIRED), len(holes), " ".join(holes), len(cov)))
lines.append("bins: " + " ".join("%s=%d" % kv for kv in sorted(cov.items())))
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines[:-1]))
sys.exit(1 if bad or holes else 0)
