# upd7759sv — STATUS

Updated 2026-11-27. **Definition of done met in simulation**; not yet synthesised (no Quartus run) or tried on hardware.

## Done / verified
- `rtl/upd7759sv.sv` (uPD7759; `UPD7756 = 1` for the uPD7756; `START_DELAY`), `rtl/upd7759sv_fleet.sv`,
  `verify/pool_type_proposal.sv`.
- Reference `verify/upd7759_ref.h` = MAME's `upd7759.cpp` / `.h` pasted whole by `gen_ref.py`; `ref_selftest` 43 / 43.
- Lockstep: 744.5 M steps + 10.6 M event compares, 0 mismatches; all 13 states on both engines, all 4 header kinds, all
  256 ADPCM (state, nibble) pairs, reset in every state; mutants 37 / 37.
- Lint clean (Verilator 4.204 -Wall: RTL x 3 parameter sets, tb_top, wrapper vs scratch master pkg); fwdref silent;
  q17_check 0.

## Open (needs the owner)
0. `REPORT.md` was not written: the agent harness refuses report files from subagents. Its full text is in the agent's
   final answer (numbers: 744,453,487 steps, 0 mismatches; 37 / 37 mutants); save it as `REPORT.md`.
1. Add `upd7759_i_t` / `upd7759_o_t` (`verify/pool_type_proposal.sv`) to the master `chip_pool_pkg.sv` and the row to the
   chips README (not edited here).
2. Quartus 17 compile: area / Fmax; 16B hookup (README table).
3. Decide whether the 16B control latch powers up as 0 (chip held in reset until the first Z80 control write).

## Resume
`make -C verify build` then `$OUT/obj/Vtb_top directed <seed> [quick] | rand <steps per channel> <seed> [lagtest]`
(OUT = /Work/Projects/verilator_local_files/upd7759sv/build); `make -C verify full | mutants | lint | selftest`.
Env `UPD_TRACE=<ch>` traces events and ce's of one chip, `UPD_WIN=1` prints short prefetch windows.
Regenerate the reference with `make -C verify ref` (never hand-edit `upd7759_ref.h`, never overwrite `verify/mame/*`).

## Bench notes
- Internal signals are reached as `top->tb_top__DOT__uN__DOT__<name>` (Verilator `--public-flat-rw`).
- Same-clk events are queued md, reset, start, data (the chip's order); pins changed in different clks keep >= 16 clk
  apart (README contract). Outside the envelope (no_lag false) the host only acts while the chip is idle and caught up.
- The Verilator makefile forces gnu++14, so the C++20 bench is linked by hand (Makefile).
