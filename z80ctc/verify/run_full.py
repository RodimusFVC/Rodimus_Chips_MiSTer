#!/usr/bin/env python3
# run_full.py <Vtb_top>: ab (old vs new, new pins inactive) and mame (new vs MAME), seeds 1-5, 20 M clocks each: every
# run must PASS; mameold (the 2026-10-31 version vs MAME) must FAIL on every seed; aback is printed (informative).
import subprocess, sys, time
exe = sys.argv[1]
bad = 0
for mode in ('ab', 'mame'):
    for seed in (1, 2, 3, 4, 5):
        t = time.time()
        r = subprocess.run([exe, mode, '20000000', str(seed)], capture_output=True, text=True)
        print('%-5s seed %d (%.1f s): %s' % (mode, seed, time.time() - t, r.stdout.strip().splitlines()[-1]))
        bad += r.returncode != 0
for seed in (1, 2, 3, 4, 5):
    r = subprocess.run([exe, 'mameold', '20000000', str(seed)], capture_output=True, text=True)
    last = r.stdout.strip().splitlines()[-1]
    print('mameold seed %d (control, must FAIL): %s' % (seed, 'FAILED as required' if r.returncode else 'PASSED -> control broken'))
    bad += r.returncode == 0
r = subprocess.run([exe, 'aback', '20000000', '1'], capture_output=True, text=True)
print(r.stdout.strip().splitlines()[-1])
print('run_full: %s' % ('PASS' if not bad else 'FAIL (%d runs)' % bad))
sys.exit(1 if bad else 0)
