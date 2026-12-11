# upd4701sv — report (2026-12-10)

Lockstep vs MAME's own `upd4701_device` (verify/ref_upd4701.h: class declaration + every member function pasted
verbatim by gen_ref.py; shim for device_t / ioport finders / devcb only). Random per-clock switch, reset, /CS, X/Y,
U/L changes and X / Y counts (small and full-range deltas, zero deltas); /CF and /SF compared every clock (callback
level and cf_r / sf_r), D compared on every clock with /CS low.

| Seeds | Clocks | /CS latches | D compares | Result |
|---|---|---|---|---|
| 1, 2, 3 | 3 x 20 M | 6.0 M | 30.0 M | 0 mismatches |

Mutants (`run_mutants.py`, 2 M clocks seed 1): 8 / 8 caught. Lint: Verilator 4.204 `-Wall` clean (chip, fleet wrapper
against the master package). Open: Quartus / HW.
