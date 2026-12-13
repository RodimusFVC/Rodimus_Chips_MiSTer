# ym2203sv — STATUS

**2026-12-12 (OPNA superset for ../ym2608sv):** the body is now module `ym2203sv_core` (parameter `OPNA`, 0 = this chip);
`ym2203sv` keeps its pins and wraps it (README "OPNA superset"). RTL md5 b5d51528 -> 58bd35cf (`_tables`, `_fleet`,
fmsv unchanged). Proof, same bench (only `U()` path) and scripts (3 mutant patterns re-anchored, same mutations):
- before (frozen copy of b5d51528): `make full` 24 / 24 runs, 32,000,020 samples / 4,992,249,603 clk, 0 mismatches,
  97 / 97 bins, max 172 clk, `full_results.txt` md5 87894f50 (= the 2026-12-03 file), 947 s; `make mutants` 61 / 61
  + 5 equivalent, `mutants.txt` md5 42413012 (= 2026-12-03), 293 s.
- after (58bd35cf): `full_results.txt` md5 **87894f50**, 1223 s; `mutants.txt` md5 **42413012**, 346 s: **byte-identical**.
- `make lint` clean (QLOG2 4 / 3, tb_top, fleet wrapper vs the master package, fwdref, q17_check, fmsv tables).
- Build dirs: `/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2608sv/base2203` (before),
  `.../ym2608sv/new2203` (after). A core syncing this file gets no pin change; Quartus not re-run.

**2026-12-03 (fmsv):** on the shared FM engine (`../fmsv`: rates, EG with SSG-EG, operator with the inversion,
roundtrip_fp); x MUL as shift-add (one DSP less per chip; the SSG / 3 stays a DSP). Full campaign identical totals,
mutants 61 / 61 (+ 5 equivalent); `make lint` against the master package. TaitoZ80 build + HW (lkage / lsasquad)
good, owner 2026-12-03: 1 DSP per chip (was 2), ~1,165 ALMs each (+15).

Updated 2026-12-03. **Definition of done met in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/ym2203sv.sv` (+ `_eg`, `_op`, `_fp`, `_tables`), `rtl/ym2203sv_fleet.sv`, `verify/pool_type_proposal.sv`
  (`ym2203sv_i_t` / `_o_t`; the master's jt03-shaped `ym2203_i_t` untouched).
- Reference: MAME's ymopn.cpp + ymfm (opn, fm, ssg, adpcm) unchanged behind `verify/shim/`; `ref_selftest` 32 / 32;
  RTL tables == ymfm's (`tables-check`).
- Lockstep (`make full`): 32.0 M output samples / 4.99 G clk, 0 mismatches, 97 / 97 required coverage bins.
- Mutants 60 / 60 (+ 5 proven-equivalent survivors, REPORT). Lint clean (QLOG2 4 / 3, tb_top, wrapper vs scratch master package); fwdref silent;
  q17_check 0 findings.

## Open (owner)
1. Add `ym2203sv_i_t` / `_o_t` to the master `chip_pool_pkg.sv`.
2. Quartus 17 compile (estimate ~1,000-1,300 ALMs per instance; lkage needs two, see REPORT for the reduction options).

## Resume
`make -C verify selftest tables-check lint build quick full mutants` (build output
`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2203sv/`). Bench:
`$OUT/obj/Vtb_top <music|chaos|timers|ssg|edge|quiet> <ticks> <seed> [r<min>-<max>] [j]`. Never edit `verify/mame/*`
or `rtl/ym2203sv_tables.sv` by hand (`make -C verify tables`).
