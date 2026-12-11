#!/usr/bin/env python3
# run_full.py <Vtb_top>: lockstep over several seeds, 20 M clocks each; every run must PASS.
import subprocess, sys
exe = sys.argv[1]
bad = 0
for seed in (1, 2, 3, 4, 5):
    r = subprocess.run([exe, 'rand', '20000000', str(seed)], capture_output=True, text=True)
    print('seed %d: %s' % (seed, r.stdout.strip().splitlines()[-1]))
    bad += r.returncode != 0
print('run_full: %s' % ('PASS' if not bad else 'FAIL (%d runs)' % bad))
sys.exit(1 if bad else 0)
