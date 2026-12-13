# mb88sv

Our own Fujitsu MB88xx (MB8841 / 42 / 43 / 44) 4-bit MCU, replacing the Dar-derived `mb88` (licence). Drop-in: module
`mb88sv` has the old `mb88`'s parameters and ports (swap = change the module name in the dispatcher and the file list).

**Status (2026-12-11): ✅ in Kangaroo, HW-confirmed 2026-12-11; Arabian ✅ HW 2026-12-11; both
first proven byte-identical to the old chip in their board harnesses (frames + audio). Galaga ✅ HW 2026-12-11.
PolePosition ✅ HW 2026-12-11; Namco6809 ✅ HW 2026-12-11. **Complete: every fleet MB88 is mb88sv.** The old `mb88` is retired into `verify/oracle/` (modules `mb88_oracle*`, test only).**

Fleet copies: Kangaroo, Arabian, Galaga, PolePosition, Namco6809 (`rtl/rodimus/mb88sv/`, md5-identical).

| File | Module | Role |
|---|---|---|
| `rtl/mb88sv.sv` | `mb88sv` | fleet module: internal timer /32 prescaler, port mapping (old `mb88` port list) |
| `rtl/mb88sv_core.sv` | `mb88sv_core` | the MCU (old `mb88_core` port list, for the test benches) |

Parameters: `IRQ_ENTRY_STALL` (0; Namco 54xx = 3), `IRQ_AFTER_INSN` (1 = Arabian: interrupt after the instruction,
MAME's order). `ram_clr`: hold with reset for the power-on RAM / stack clear (Galaga), else tie 0.

All fleet fixes of the old chip are kept as behaviour (timer pio7 gate, TC external timer, TSTV coincident overflow,
serial one shift per ce, runaway guard, o_wr on every OUTO, both interrupt-entry modes, ram_clr); header of
`rtl/mb88sv_core.sv`.

## Verification
- `verify/testsuite/` (lockstep vs MAME's mb88xx, unmodified sources in `mame/`; `make bootstrap` then `make suite
  OBJDIR=<dir>`, run from a dir with `results/`): 2044 opcode tests 0 architecture / 0 cycle failures, timer 27/27,
  TC match, interrupt entry vector / push / pending MATCH with `MB88DEF=+define+MB88_AFTER` (IRQ_AFTER_INSN = 1; the
  default at-fetch entry pushes the deferred instruction's address by design, as the old chip). Serial-live tests
  (509): SB / SF not compared (the RTL shifts once per ce, HW-confirmed; MAME's step() does not run its serial timer).
  The old chip gives the identical result (its 2026-08-21 "0 fail" predates SERIALRATE).
- `verify/shadow/` (old `mb88` and `mb88sv` side by side, every output, ROM address and register every clock, RAM
  every 1000 clocks; real MCU programs 50xx / 51xx / 52xx / 53xx / 54xx / 62xx / Kangaroo / Arabian + two directed
  programs, random pins / ena / resets, all three parameter sets): 0 mismatching clocks in 6 billion; eight mutants
  (one per fleet fix, plus the RAM power-on sweep) all caught.

- `syn/quartus/` (Quartus 17, 5CSEBA6U23I7): mb88sv 465 ALMs / 258 registers / 1,024 MLAB bits / Fmax 99.4 MHz
  against the old chip's 656 / 766 / 0 / 85.0 MHz (over four fitter seeds mb88sv's worst, 86.7, beats the old
  chip's best). The data RAM is two 128 x 4 MLAB copies (`mb88sv_ram`); `dbg_ram` is simulation-only
  (`+define+MB88SV_DBGRAM`).

Fleet users (all swapped 2026-12-11, harness byte-identical vs the old chip first): Kangaroo, Arabian, Galaga,
PolePosition, Namco6809. Swap recipe for a new user: `mb88sv.sv` + `mb88sv_core.sv` in files.qip, instance `mb88sv`;
the RAM uses 2 x 512 MLAB bits per instance.
