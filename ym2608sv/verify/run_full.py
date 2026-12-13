#!/usr/bin/env python3
# Copyright (C) 2026 Rodimus
# run_full.py <build dir> -- the full lockstep campaign, one process at a time (machine heavy-job limit): every
# stimulus mode at clk / ce 6 (the contract minimum; wc90: 48 MHz / 8 MHz), 8, 12 and 6-16 with jitter, with random
# memory latencies (ADPCM-B 0..m, rhythm ROM 0..a). Sums the PASS lines, unions the coverage bins (a required bin never
# hit = a hole), saves <build dir>/full_results.txt; exit 1 if any run fails or a required bin is a hole.
# Adapted from ym2203sv/verify/run_full.py (ours).
import os, re, subprocess, sys
out = sys.argv[1]
exe = os.path.join(out, "obj", "Vtb_top")
RAT = [["r6-6", "m16", "a8"], ["r8-8", "m12", "a12"], ["r12-12", "m0", "a0"], ["r6-16", "j", "m8", "a4"]]
MODES = [("music", 1000000), ("chaos", 500000), ("timers", 500000), ("ssg", 500000), ("rhythm", 500000),
         ("adpcmb", 1000000), ("lfo", 500000), ("edge", 500000), ("quiet", 1000000)]
REQUIRED = (["alg_%d_active" % a for a in range(8)] + ["fm_tick_prescale_%d" % p for p in (2, 3, 6)] +
            ["resample_p6_step%d" % s for s in range(4)] +
            ["resample_p3_step0", "resample_p3_step1", "resample_p2_step0", "resample_p2_step1"] +
            ["ssg_env_step_shape%d" % s for s in range(16)] +
            ["lfo_rate_%d" % r for r in range(8)] + ["lfo_pms_%d" % s for s in range(1, 8)] +
            ["lfo_ams_%d" % s for s in range(1, 4)] +
            ["rhythm_%d_keyon" % c for c in range(6)] + ["rhythm_%d_end" % c for c in range(6)] +
            ["eg_1_to_2", "eg_2_to_3", "eg_1_to_4", "eg_2_to_4", "eg_3_to_4", "eg_4_to_1", "eg_3_to_1",
             "busy_seen", "status_flag_seen", "data_read_ssg", "data_read_port", "irq_rise", "irq_fall", "irq_rise_adpcmb",
             "irq_mask_change", "timer_a_expiry", "timer_b_expiry", "timer_b_load", "csm_expiry", "csm_in_tick_clk",
             "csm_source_pending", "ch3_special_mode_active", "feedback_active", "ssgeg_invert_change", "key_on", "key_off",
             "periodic_prepare", "output_clamp", "prescale_to_2", "prescale_to_3", "prescale_to_6", "port_a_write",
             "port_b_write", "ic_reset", "ic_reset_timers_running", "power_on", "event_in_tick_clk", "read_in_tick_clk",
             "ssg_noise_step", "ssg_noise_step_period0", "ssg_output", "write_prescale_addr", "write_prescale_addr_upper",
             "write_ssg", "write_rhythm", "write_29", "write_fm0", "write_fm1", "write_adpcmb", "write_110_flags",
             "write_110_reset", "ignored_write_port1_upper", "ignored_write_port3_lower", "read_status_hi", "read_id",
             "read_adpcmb_08", "read_adpcmb_other", "status_hi_brdy", "status_hi_eos", "status_hi_playing",
             "status_hi_read_raises_irq", "upper_channel_output", "upper_channel_3ch_mode", "pan_l", "pan_r", "pan_lr",
             "pan_off", "am_enabled_operator", "am_with_lfo_off", "rhythm_45_odd_cycle", "rhythm_audible",
             "rhythm_silent_volume", "rhythm_index_max", "adpcmb_audible", "b_play_rom", "b_play_dram8", "b_play_dram1",
             "b_play_cpu", "b_interpolate", "b_eos", "b_eos_repeat", "b_eos_memory_access", "b_drain", "b_suppress",
             "b_record_mode", "b_memory_read_mode", "b_mem_write", "b_limit_wrap", "b_acc_clamp", "b_step_max",
             "b_reset_flag", "b_unit_32", "b_unit_4", "b_write_during_fetch", "write_upper_inert", "rhythm_hold"])
keys = ["ticks", "samples", "clocks", "reads", "adpcmb compares"]
tot = dict.fromkeys(keys, 0)
cov, bad, mp = {}, [], 0
seed = 2000
for mode, n in MODES:
    for r in RAT:
        seed += 1
        rr = list(r)
        if mode == "edge":                      # edge drives the bus 4-12 clk apart: memories within that
            rr = [x for x in rr if x[0] not in "ma"] + ["m2", "a2"]
        args = [mode, str(n), str(seed)] + rr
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
# controls that must fail: the bench must see a corrupted rhythm ROM / ADPCM-B memory (exit 1) and a memory slower
# than the contract (exit 3)
CONTROLS = [(["rhythm", "20000", "3001", "r6-6", "cR"], 1), (["adpcmb", "40000", "3002", "r6-6", "cM"], 1),
            (["music", "40000", "3003", "r8-8", "cR"], 1), (["edge", "40000", "3004", "r6-6", "m40", "a2", "cL"], 3)]
ctl = []
for args, want in CONTROLS:
    res = subprocess.run([exe] + args, capture_output=True, text=True)
    txt = (res.stdout + res.stderr).strip().split("\n")
    ok = res.returncode == want
    ctl.append("control %s: exit %d (%s) %s" % (" ".join(args), res.returncode, "as required" if ok else "WRONG, want %d" % want,
                                                 next((l for l in txt if "MISMATCH" in l or "BENCH" in l), txt[0])[:120]))
    print(ctl[-1], flush=True)
    if not ok:
        bad.append((args, "control did not fail as required"))
holes = [k for k in REQUIRED if cov.get(k, 0) == 0]
lines = ["runs %d, failed %d" % (len(MODES) * len(RAT), len(bad))] + ["%s: %d" % (k, v) for k, v in tot.items()]
lines.append("max processing (tick to sample_ce): %d clk" % mp)
lines += ctl
lines.append("required coverage bins %d, holes %d %s; bins seen %d" % (len(REQUIRED), len(holes), " ".join(holes), len(cov)))
lines.append("bins: " + " ".join("%s=%d" % kv for kv in sorted(cov.items())))
for a, t in bad:
    lines.append("FAILED %s: %s" % (" ".join(a), t))
open(out + "/full_results.txt", "w").write("\n".join(lines) + "\n")
print("\n".join(lines[:-1]))
sys.exit(1 if bad or holes else 0)
