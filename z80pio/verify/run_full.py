#!/usr/bin/env python3
# run_full.py <Vtb_top>: ab / mame / daisyA / daisyB, seeds 1-5, 20 M clocks each; every run must PASS.
import subprocess, sys, time
exe = sys.argv[1]
bad = 0
for mode in ('ab', 'mame', 'daisyA', 'daisyB'):
    for seed in (1, 2, 3, 4, 5):
        t = time.time()
        r = subprocess.run([exe, mode, '20000000', str(seed)], capture_output=True, text=True)
        print('%-6s seed %d (%.1f s): %s' % (mode, seed, time.time() - t, r.stdout.strip().splitlines()[-1]))
        bad += r.returncode != 0
print('run_full: %s' % ('PASS' if not bad else 'FAIL (%d runs)' % bad))
sys.exit(1 if bad else 0)
