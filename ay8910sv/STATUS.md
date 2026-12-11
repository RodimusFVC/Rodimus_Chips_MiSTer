# ay8910sv — STATUS

Updated 2026-12-02: **TYPE 4** (AY-3-8910 or YM2149 at run time, input `ym`, pool field `ay8910_i_t.ym`) added for
Technos6502, owner-approved. Chip 3674208c / wrapper 05368b49, master `chip_pool_pkg.sv` 4e1777d6 (passaudit --master
PASS). Lockstep 236,918,641 steps x 12 configurations, 0 mismatches; mutants 45 / 45; lint clean. **The 21 core copies
(the 20 below + Technos6502) are still 48b5669c / af815e8f and fail the gate's md5 check until the fleet sweep
re-copies them** (no core was touched). TYPE 4 not yet in Quartus / on hardware.

Before (2026-11-30): **In the fleet: 20 cores, 19 hardware-confirmed** (LaserdiscGames pending). Master pool types
added, jt49-era AY types removed from the master. Fleet list: `README.md` "Fleet copies".

## Done 2026-12-02 (TYPE 4)
- `rtl/ay8910sv.sv` 3674208c: `TYPE` 4 + input `ym` (latched while `rst`; ym 0 = TYPE 0, ym 1 = TYPE 3; `VOL_TAB` /
  `ENV_TAB` refused, `TAB3D` = AY side). TYPE 0-3: `ym` ignored, select constant. `rtl/ay8910sv_fleet.sv` 05368b49:
  `.ym(i.ym)`. `verify/pool_type_proposal.sv` = the master's AY block + `logic ym;` (last field).
- Master `chip_pool_pkg.sv` 4e1777d6 (was 77b6cf49): `ay8910_i_t.ym` added; `passaudit --master` PASS, 5 WARN (as before).
- Bench: 12 configurations (4 TYPE 4, both MAME devices per DUT, `ym` noise outside reset from its own random stream);
  original eight unchanged on the same stimulus (1,577,389,815 compares, = 2026-11-27). `make full` 0 mismatches,
  `make mutants` 45 / 45, `make lint` clean (incl. the TYPE 4 table-override refusal), selftest 70 / 70,
  `q17_check.py` 0 findings, `fwdref.py` nothing.

## Done / verified (2026-11-27 version, 48b5669c)
- `rtl/ay8910sv.sv` (md5 48b5669c): AY-3-8910 / 8912 / 8913 and YM2149, `PORTA_PINS` / `PORTB_PINS` read-back,
  per-channel index + MAME-table outputs + mix (three outputs or tied outputs). `rtl/ay8910sv_fleet.sv` (af815e8f) on the
  master pool types `ay8910_i_t` / `ay8910_o_t`.
- Reference `verify/ay8910_ref.h` = MAME 0.289 `ay8910.cpp` / `.h` verbatim behind a framework shim (`gen_ref.py`);
  `ref_selftest` 70 / 70.
- Lockstep (`make full`): 236,918,641 chip-clock steps over 8 configurations, 1.58 G state compares, **0 mismatches**.
- Mutants (`make mutants`): **31 / 31** caught, control passes.
- Lint clean (Verilator 4.204 `-Wall`: RTL, 8 bench configurations, wrapper vs scratch master package); `fwdref.py`
  prints nothing; fleet `q17_check.py` 0 findings.
- jt49 information runs (`make jt49cmp`, `make jt49cmp_new`): differences tabled in `README.md`.
- README (ports, timing contract, outputs in MAME terms, migration table, level changes), LICENSE.
- REPORT.md: not written here (the agent harness refuses report files from a sub-agent); its full text was handed back
  to the caller with the final answer. The verification summary is in `README.md` ("Verify").

## Done in the fleet (2026-11-30)
- Master `chip_pool_pkg.sv`: `ay8910_i_t` / `ay8910_o_t` added; `ay_*`, `ayr_*`, `ayio_*`, `aysel_*`, `jt49_*` removed and
  the package synced to every synced core.
- Quartus 17: compiled in 19 cores and played on hardware (owner): Phoenix (pilot), Kangaroo, Arabian, Irem1, TaitoSJ,
  CrazyClimber, Pacman, BluePrint, Kyugo, Vastar, ChampionBaseball, Centipede, SegaVICDual, SpaceInvaders, Nintendo,
  DECOCassette, BallyMidwayMCR, Galaxian, Konami82. Gains re-trimmed per board against MAME (per-core REPORT.md under
  `/Work/Projects/verilator_local_files/_aymig/`).

## Open
0. Fleet sweep (separate task): copy 3674208c / 05368b49 + master `chip_pool_pkg.sv` 4e1777d6 into the 21 cores.
   pkgdiff: `ay8910_i_t` changed in all 21, no pattern-assigned uses; the only whole-struct constants
   (Technos6502 `AY_IDLE`, its board template) use the `$bits` form and stay valid. 19 cores also carry an older
   `mcs51_i_t` (master-newer, not from this change). Other cores leave `ym` undriven (0; a new UNDRIVEN warning in
   -Wall lint), harmless for TYPE 0-3. Then Technos6502 wires `ym` from its game select; Quartus / HW test of TYPE 4.
0b. TYPE 4 takes no `VOL_TAB` / `ENV_TAB` (refused at elaboration): a board needing non-default flags under TYPE 4
   needs a second table pair (owner decision).
1. LaserdiscGames: hardware test (beep levels kept at the jt49 full scale; DL2's beep now shares the pooled AY).
2. `TAB3D` (`MIX3D` = 1) has not been used by any core yet: area of the 17,442-bit parameter ROM unmeasured.
3. Galaxian Scorpion's third AY: silent in sim before and after, unverified by ear.
4. Last jotego jt49 file in the fleet: `jt49_dcrm2` (DC blocker, not part of the AY) is still compiled in CrazyClimber
   (cclimber / swimmer / tangramq / yamato `_snd.sv`), Centipede and Galaxian, so their `rtl/sound/jt49/` stays. Fix =
   our own shared DC-blocker module (base: Phoenix's inline one-pole blocker, `phx_board.sv:630`) in the master or chips
   repo, then swap per core with a before/after WAV measure (different filter, output moves slightly). Deferred by the
   user 2026-11-30; its own small fleet task.

## Resume
`cd verify; make selftest lint build quick` then `make full` (2 min with 20 processes; `JOBS=1`: about 25 min) /
`make mutants` (`JOBS=1 VJ=1`: about 40 min, 46 builds).
Bench options: `tb_ay rand <steps> <seed> [cmin cmax [dense]]`, `tb_ay directed <seed>`; `AY_FAILFAST=1` stops at
the first mismatch; `AY_TRACE=lo,hi` prints DUT 0 per clk. Tables for a board: `gen_tables.py params ...`.

## Notes
- Bus timing contract: an access happens on the clk edge where its code ends; a read code must be held >= 2 clk.
- Never hand-edit `verify/ay8910_ref.h`, `verify/tb_top.sv`, `verify/tb_cfg.h` or the GENERATED block of the RTL
  (all generated); never overwrite `verify/mame/*`.
- Build output: `/Work/Projects/verilator_local_files/ay8910sv/` (never inside the chip folder).
