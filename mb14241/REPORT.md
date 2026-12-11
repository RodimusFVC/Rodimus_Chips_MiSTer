# mb14241 — REPORT

Date 2026-12-02. Reference: MAME `mb14241_device` (`mb14241.cpp` md5 8874d07c..., `mb14241.h` md5 1f2e1618...),
extracted verbatim by `verify/gen_ref.py` (class + 6 member functions) behind a small shim. Tools: Verilator 4.204,
g++ 16.2. **Sim-verified, not yet in Quartus / HW.**

## Reference selftest (`make selftest`)

16 / 16 checks of the generated reference against values worked out by hand from the source (reset, first data write,
count inversion, upper count bits ignored, two-byte window, read at counts 0 / 2 / 7, reset again).

## Lockstep (`make full`, one process at a time)

| | |
|---|---|
| runs | 16 (exhaustive x 8 count values, random x 8 seeds), **0 failed** |
| clocks | 967,403,536 (whole state + read value compared after every clock) |
| data writes / count writes / resets | 620,633,388 / 387,265,627 / 741,777 |
| exhaustive transitions | 201,850,880 = every state (window 0000-7FFF x count 0-7 = 262,144) x every operation (data write 00-FF, count write 00-FF, both strobes in one clock 00-FF, idle, reset) |
| **mismatches** | **0** |

Every state is reached through the chip's own ports (two data writes + one count write) before each operation.
Random: 20 M clocks x 8 seeds (data / count / both / idle / reset, random data).

## Mutants (`make mutants`)

13 single-point RTL bugs (data entering at the bottom, window kept 8 bits wide, count not inverted, count from din[3:1],
count write ignored, data write without strobe, reset keeping count / window, reset count 7, shift 3 / 0 / 7 wrong,
count write blocking a data write): **13 / 13 caught**, control passes. Log: `.../mb14241/mutants.txt`.

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/mb14241.sv`, `verify/tb_top.sv`, `rtl/mb14241_fleet.sv` (against
  `verify/scratch/chip_pool_pkg.sv` = master package + `pool_type_proposal.sv`): clean.
* `RodimusCoresMaster_MiSTer/tools/fwdref.py` on the RTL and wrapper: prints nothing. `t48sv/verify/lint/q17_check.py`:
  0 findings.

## Not measured

No Quartus run (owner compiles). Estimate: 18 registers, ~12-20 ALMs (8 x 8:1 read mux + write enables), 0 M10K,
0 DSP.

## Differences from the standard / MAME

None. MAME's model is complete for what the chip does on these boards (the real part's strobe timing is not modelled
by MAME and is replaced by one-clock strobes).
