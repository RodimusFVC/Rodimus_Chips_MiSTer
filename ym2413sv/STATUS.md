# ym2413sv — STATUS

**2026-12-03 (fmsv):** on the shared FM engine (`../fmsv`: rates, EG with the depress state, operator with the
half sine; sine + power now one M10K). Full campaign 116.5 M samples 0 mismatches, mutants 58 / 58. SegaSystem16 build +
HW (atomicp / snapper) good, owner 2026-12-03: 852 ALMs / 933 regs / 3 M10K (was 909 / 922 / 2).

Updated 2026-11-27. 🟡 sim-verified, final: RTL, reference, bench, campaign, mutants, lint done; not yet in Quartus / on
hardware. REPORT.md: the text is in the final report of the 2026-11-27 resume (subagents cannot write report files);
the owner pastes it in.

## Final (RTL `ym2413sv.sv` md5 6276a4b1, `ym2413sv_fleet.sv` md5 b1e40554)
- Full campaign (`make -C verify full JOBS=8`, bench `tb_ym2413.cpp` md5 54a19019): 40 / 40 runs passed,
  116,537,865 samples, 49,182,326,450 clk, **0 mismatches**, 465 required coverage bins, **0 holes**; invariant
  `masked_nonquiet` 0; worst sample computation 131 clk; queue peak 13 of 16. Results in
  `$OUT/full_results.txt` (md5 11521ca8).
- Mutants (`make -C verify mutants JOBS=8`): control passes, **50 / 50 caught**. No equivalent mutant this round.
  m21 (periodic prepare 4096 -> 4095) survived at first: the bench gap fix changed the random stimulus, and none of
  the 5 mutant tests had a channel going quiet in a write-free stretch any more. That is a stimulus gap, not an
  equivalent mutant. The mutant changes only `prep` (an extra prepare one sample before MAME's), so it can only show
  as an active-mask change. Fixed in the bench: directed now keys and releases a note right before the closing quiet
  stretch, and the new required bin `engine.prep_count_mask` (a periodic prepare that changes the active mask) holds
  1,120 hits in the campaign. m21 is now caught by directed 1 (sample 126374, active 000 vs 001).
- Lint clean (Verilator 4.204 -Wall: RTL x 2 queue depths, tb_top, wrapper vs scratch master pkg); fwdref silent;
  q17_check 0; `gen_tables.py --check` passes; `ref_selftest` 48 / 48; `make quick` 0 mismatches.
- Read-during-write (scratch check, not in the rig: `/Work/Projects/verilator_local_files/ym2413sv/rwcheck`):
  the operator RAM is read and written at the same address 9 times per sample. The channel and instrument RAMs never
  were. With the colliding reads forced to the new data or to inverted old data, 6 runs (directed 1 / 3, rand at
  clk / ce 2, 14, 10 + jitter and random) all match MAME, so `no_rw_check` is safe for any MLAB / M10K result.
- Earlier rounds: the campaign on pre-QFULL RTL 2b506028 (98.76 M samples, 0 mismatches, 0 holes) had 9 / 40 runs
  stopped by "BENCH: event queue overflow". The cause was bench stimulus outside the README bus contract; the bench gap
  rules were fixed and the README contract text updated. The QFULL change (`QN[QLOG2:0]` -> `localparam QFULL`) is
  the same value and only a Quartus 17-friendly rewrite. 3 first-round mutants were equivalent and replaced: rate
  clamp 62 vs 63, quiet test at 0x380, and a clamp compare that cannot change the result.
- Rig: `make mutants` now passes `$(JOBS)` to run_mutants.py (it used the script's default of 16).

## 2026-12-02: reference restored to MAME's file
- `verify/mame/3rdparty/ymfm/src/ymfm_fm.ipp` was not MAME's copy (md5 96a1fc55: the `op13phase` / `op17phase`
  reads in `output()` wrapped in `if constexpr (OPERATORS > 17)`). Replaced with `Projects/Mame_Source`'s file
  (md5 42ae2893); all 14 files in `verify/mame/` now `cmp` identical to the MAME tree.
- Rerun: `ref_selftest` 48 / 48, `make quick` 4 runs 0 mismatches, `make full JOBS=4` 40 / 40 runs, 116,537,865
  samples, **0 mismatches**; `full_results.txt` md5 11521ca8, byte-identical to the result above. Mutants not rerun
  (RTL and bench unchanged).
- (Fixed 2026-12-03: `make lint` checks the wrapper against the master package directly.) Rig gap was: `make lint` FAILed on the wrapper step: `make_scratch_pkg.py` appends `pool_type_proposal.sv` to the
  master `chip_pool_pkg.sv`, which already holds `ym2413_i_t` / `ym2413_o_t` (Duplicate declaration). The master
  structs match the proposal (comments / whitespace aside); the wrapper lints clean against the master package
  directly. The other three lint steps pass. Fix: lint the wrapper against the master package alone.

## Open (needs the owner)
1. Add `ym2413_i_t` / `ym2413_o_t` (`verify/pool_type_proposal.sv`) to the master `chip_pool_pkg.sv` and the row to the
   chips README (not edited here).
2. Instrument table: MAME's `ym2413_instruments.bin` (device ROM set `ym2413`) must be loaded by the core through
   `inst_wr` (MRA ROM region); not opened / not included here. Without it the chip uses ymfm's built-in table.
3. Quartus 17 compile: area / Fmax; check that the three `ramstyle = "MLAB, no_rw_check"` RAMs map as intended,
   especially the instrument RAM, whose power-on content comes from an `initial` loop calling `inst_default()`.
4. atomicp / snapper hookup in the SegaSystem16 core (README table).

## Resume
`make -C verify selftest lint build quick` then `make -C verify full JOBS=8` / `make -C verify mutants JOBS=8`
(OUT = /Work/Projects/verilator_local_files/ym2413sv/build). Bench: `$OUT/obj/Vtb_top rand <samples> <seed>
[ce_period [jitter]]` or `directed <seed>`; env `YM_STOP1=1` stops at the first mismatch, `YM_DBG=1` prints the
boundary-test points. Regenerate the RTL tables with `make -C verify tables` (never hand-edit between the GENERATED
TABLES markers, never edit `verify/mame/*`).

## Bench notes
- Internal signals are reached as `top->tb_top__DOT__u__DOT__<name>` (Verilator `--public-flat-rw`).
- The bench mirrors the RTL's event capture (strobe end with A0 / D of its last clk, /IC falling edge, tick = 72nd ce)
  and feeds the reference in capture order; on each `sample_ce` the reference runs up to that sample's tick.
- Stimulus keeps the README bus contract (>= 9 clk between events; at clk / ce < 4 the sustained rate is limited); a
  queue overflow stops the run as a bench error. The queue-full path (`ovf`, a push in the clk of a pop when full) is
  outside the contract and not exercised by the lockstep bench.
- The Verilator makefile forces gnu++14, so the C++20 bench and the reference objects are linked by hand (Makefile).
