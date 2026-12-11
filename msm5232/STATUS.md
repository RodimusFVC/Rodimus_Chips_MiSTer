# msm5232 — STATUS

Updated 2026-12-03. **Definition of done met in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/msm5232.sv` (time-shared, one voice at a time; per-board parameters), `rtl/msm5232_fleet.sv`,
  `verify/pool_type_proposal.sv`.
- Reference: MAME's `msm5232.cpp` unchanged behind `verify/shim/`; `ref_selftest` 33 / 33; RTL blocks == MAME
  (`tables-check`); per-board constants proven exhaustively by `gen_tables`.
- Lockstep (`make full`): 46.0 M samples / 14.2 G clk over 3 board configurations, 0 mismatches, 58 / 58 coverage bins.
- Mutants 40 / 41 (the survivor is equivalent for every reachable board, REPORT).
- Lint clean (3 parameter sets + wrapper + tb_top); fwdref silent; q17_check 0 findings.

## Open (owner)
1. Licence: GPL-2.0+ (MAME source licence) — accept or decide otherwise.
2. Add `msm5232_i_t` / `_o_t` to the master `chip_pool_pkg.sv`.
3. Quartus 17 compile (estimate ~600-800 ALMs, 3 DSP, 5 MLAB LABs); optimisation candidates in REPORT.
4. Alpha Denshi run-time clock (`set_clock`) not supported.

## Resume
`make -C verify selftest tables-check lint build quick full mutants` (build output
`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/msm5232/`). Bench:
`$OUT/obj_<a|b|c>/Vtb_top <music|chaos|env|edge> <samples> <seed> [r<min>-<max>] [j]`. Another board's parameters:
`python3 -B -I verify/gen_tables.py verify $OUT params <clock> <cap1..cap8>`. Never edit `verify/mame/*` or the
GENERATED blocks of the RTL by hand (`make -C verify tables`).
