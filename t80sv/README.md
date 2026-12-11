# t80sv

SystemVerilog rewrite of the T80 Z80 core (MiSTer-devel lineage, T80 v350 / 351), cycle-identical to the VHDL in every
configuration the fleet uses, plus the Phoenix 8080 / 8085 additions (runtime `I8080` / `I8085`, RIM / SIM / SOD).

8085 mode (`I8085` with 8080 mode): RIM / SIM / SID / SOD and the RST 5.5 / 6.5 / 7.5 and TRAP interrupts (active-high
pins `RST55` / `RST65` / `RST75` / `TRAP` on `t80sv_T80pa_phx`, `t80sv_T80_phx`, `t80sv` and the `z80pa85` fleet bus;
every other top ties them 0). Behaviour follows MAME's i8085: masks 111 and IE 0 after reset, RST 7.5 edge flip-flop
(set even while masked, cleared by acceptance or SIM A4), RST 5.5 / 6.5 level, TRAP rising edge + level and ignores IE,
priority TRAP > 7.5 > 6.5 > 5.5 > INTR, EI delay, the first RIM after a TRAP returns the pre-TRAP IE. RIM returns
`{SID, I7.5, RST 6.5, RST 5.5, IE, masks}` with SID = `RIM_D[7]`; `RIM_D[6:0]` are unused. The interrupts reuse T80's
NMI push + jump. **Not modelled yet: 8085 T-state counts** (8080 mode runs T80's 8080 timing), and a SIM that unmasks
a pending source is taken one instruction later than on MAME. Bench: `verify/i8085int/run.sh <build dir>`. HW: Phoenix
(RIM / SIM / SOD paths, interrupts unused) good 2026-12-04; the interrupts themselves are sim-only. With `I8085` low the core is cycle-identical to the previous version (old-vs-new lockstep, every MODE).
T80 (c) 2001-2002 Daniel Wallner; T80(b) MikeJ, TobiFlex, Sean Riddle; T80(c) Sorgelig and contributors.

- `rtl/t80sv_all.sv`: the one file a Quartus project needs (core + every drop-in top). Drop-ins keep the VHDL tops'
  ports and generics: `t80sv_T80s`, `t80sv_T80pa`, `t80sv_T80se`, `t80sv_T80sed`, `t80sv_T8080se`, `t80sv_GBse`,
  `t80sv_T80a`, `t80sv_T80as`, `t80sv_T80`; Phoenix: `t80sv_T80pa_phx`.
- `rtl/t80sv_fleet.sv`: wrappers on the fleet's `chip_pool_pkg` bus types (needs that package).
- `verify/`: Verilator lockstep harness against GHDL models of the VHDL; ZEXDOC / ZEXALL logs. `REPORT.md`: results.
- `verify/sst/`: SingleStepTests/z80 bench (all 1,604,000 cases incl. WZ, Q, bus order and strobe timing). Four fixes
  found with it (DD/FD INC/DEC DE, SCF/CCF Q, MEMPTR, block-repeat flags) are in `rtl/`; with them t80sv passes every
  case, stays cycle-identical to the equally patched VHDL (`verify/sst/vhdl/`), and Modes 2 / 3 are unchanged.
  See `verify/sst/README.md`.

Hardware-verified (2026-10-29): `T80s` (Arabian, BluePrint, CrazyClimber, ChampionBaseball), `T80se` x3 (Galaga),
`T80pa` incl. BUSRQ / BUSAK (Nintendo), Phoenix 8080 / 8085.

License: T80's BSD-style terms (Daniel Wallner and the other T80 authors) plus Rodimus. See `LICENSE`.
