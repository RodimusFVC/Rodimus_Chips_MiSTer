# slapstic — verification report

Written 2026-11-17. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/slapstic/`). Verilator 4.204.

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, all 17 chips (`-GCHIP=101,103..118`) + `tb_top` (no lint_off) | clean, no warnings |
| `-GCHIP=102` | fails elaboration (intended: missing module `slapstic_CHIP_parameter_must_be_101_or_103_to_118`) |
| `fwdref.py rtl/slapstic.sv` | prints nothing |
| Quartus 17 subset greps ([[Quartus 17.0 SystemVerilog subset]]) | no loops, casts, patterns, `inside`, expression bit-selects; one argument macro (localparam slicing, `undef`'d) |
| RTL table rows = `gen_table.py` output over MAME `slapstic.cpp` | identical (diff) |
| `slap_ref.h` table block = MAME `slapstic.cpp` table block | byte-identical (diff) |
| Lockstep, directed | **0 divergences**, 38,552 clocks × 24 instances |
| Lockstep, random | **0 divergences**, 8 seeds × 4 M clocks × 24 instances |
| Coverage | 0 holes (below) |
| Mutation controls (18 single-bug RTL copies) | 18 caught, 0 survivors |

## Method

1. **Reference.** `slap_ref.h`: MAME's chip tables pasted verbatim (`#define UNKNOWN` … `slapstic_table[]`,
   compiled against a stub of `slapstic.h`'s structs), then a line-for-line transcription of the state classes
   (`idle`, `active_*`, `alt_valid_*`, `alt_select_*`, `alt_commit`, `bit_load`, `bit_set`, `add_load`, `add_set`),
   `checker` (range / mirror masks, data-width shift, 13 / 14 address lines), `device_start`, `device_reset`,
   `change_bank`, `commit_bank`. The reference tests the **full CPU address** exactly as MAME's address-space tap
   does. Omitted: logerror, save state, memory bank / view hookup. Source md5s: `slapstic.cpp` 4e3c743a…,
   `slapstic.h` ee523ea1…. The reference was not changed to fit the RTL.
   Table extraction command (both blocks, run in `src/mame/atari/`):
   `sed -n '/^#define UNKNOWN 0xffff/,/^const atari_slapstic_device::slapstic_data \*const atari_slapstic_device::slapstic_table/p' slapstic.cpp | sed '$d'`
   then `sed -n '/^const atari_slapstic_device::slapstic_data \*const atari_slapstic_device::slapstic_table/,/^};/p' slapstic.cpp`.
2. **RTL is chip-level.** The RTL sees only the pins: `cs` (in the window) and `a` (A1..A14, or A0..A13 on the 8-bit
   101). The bench computes `cs` with MAME's own range test and `a` from the address lines, so **the board mapping
   is part of what is checked**: MAME's `test_in` = `cs && (a & m) == v`, `test_any` = `(a & m) == v`,
   `test_reset` / `test_bank` = `cs && a == b` (13 / 14 lines). That split is exact only when the range bits and the
   address lines don't overlap; the bench asserts this for every configuration at start-up.
3. **Configurations (one RTL instance each, `tb_top.sv`).** All MAME drivers' `set_range` calls:
   `atetris` 101 (8-bit, 6000-7FFF) · `atarisy1` 103/105/107/108/109/110 (80000-87FFF) · `gauntlet` 104/106/107/118
   (38000-3FFFF, mirror 280000) · `atarig1` 111/112/113/114 (38000-39FFF, mirror 6000) and 116 (78000-79FFF) ·
   `cyberbal` 116 (18000-1FFFF). Plus 115 / 117 (no MAME user; 38000-3FFFF) and System 2 105/107/108/109/110 at
   8000-FFFF (header window; see "Differences"). Every chip number runs in at least one configuration.
4. **Lockstep.** Every clock, every instance: `bank` vs `m_current_bank`, internal state vs `state_id()` (same enum
   order), `loaded` vs `m_loaded_bank`. Idle clocks between accesses carry garbage on `a` / `cs` (must be ignored).
   Reset and access on the same clock: reset wins on both sides.

## What is covered

| Suite | Content |
|---|---|
| directed | per instance, from every start bank (set by a direct switch): direct switch to every bank; clean alt sequence to every bank; bitwise with every op sequence of length 0..3 (85 sequences) or additive with every +1/+2 sequence of length 0..4, entered from ACTIVE and from ALT_VALID (31 × 2); then a break sweep: 40 random strict sequences per mode, each re-emitted with one disturbing access (random in-window, random out-of-window, $0000, a bank address, same lines with `cs` flipped) at every position |
| random | 8 seeds × 4 M clocks: sequence generator (direct / alt / bitwise or additive, random op lists) with per-step corruption (one masked address bit flipped, `cs` flipped, wrong bitwise parity) and noise accesses between steps; noise and corruption rates re-rolled every 4096 clocks (0 – 60 % / 0 – 50 %); 0-2 idle clocks between accesses; random resets (~1 000 per instance) |

Per instance (all suites): ~25.6 M accesses (~20 M in window, ~5.3 M out of window). The bench requires every
transition MAME can make for the chip's class (12 common + 12 bitwise or 7 additive) to be taken, and every bank to be
committed through every path (direct, alt, bitwise or additive): smallest transition count over all instances
40,026; smallest per-path-per-bank commit count 154,579; bitwise ops 2.19-2.33 M, additive ops 1.89 M per instance.

**117 exception (asserted, not skipped):** `ADD_SET -> ALT_COMMIT` and every additive commit are unreachable in MAME
(`add3` {3fff,1a42} ⊂ `addplus1` {3e62,1a42}, tested first). The bench fails if either count is ever non-zero.

## The rig can fail

`run_mutants.py` makes single-bug RTL copies under the build dir (never in the repo), builds each, runs directed +
2 seeds × 0.5 M random clocks. All 18 caught:

| Mutant | First divergence |
|---|---|
| alt 1st access in range on every class | cyc 21, sys1_108 state |
| alt 3rd access in range on 111-118 | cyc 23, synth_115 state |
| 101 alt 2nd access in range | cyc 31, tetris_101 state |
| 111-118 ALT_VALID → ADD_LOAD dropped | cyc 61, g1_111 state |
| bitwise odd/even parity ignored | cyc 100, sys1_105 state |
| bitwise parity flip stuck | cyc 100, sys1_105 state |
| altshift ignored | cyc 23, synth_115 loaded |
| ALT_COMMIT breaks on a non-matching access | cyc 3619, g1_111 state |
| additive +2 → +3 | cyc 99, synth_115 loaded |
| ADD_LOAD does not break | cyc 3781, g1_111 state |
| 101 with 14 address pins | cyc 4, tetris_101 state |
| reset bank 3 on every chip | cyc 1, gaunt_118 bank |
| BIT_LOAD keeps old loaded bank | cyc 55, sys1_110 loaded |
| ALT_COMMIT ignores reset | cyc 3647, g1_111 state |
| reset address ignores `cs` | cyc 13665, synth_115 state |
| direct bank 0 ignores `cs` | cyc 38723, gaunt_118 bank |
| state advances without `access` | cyc 12, tetris_101 state |
| one table value (104 alt2 3735 → 3734) | cyc 27, gaunt_104 state |

## Divergences

Target 0, result **0**. Seeds 1..8 (random), 12345 (directed).

## Not reproduced / differences from MAME

- **Interface, not behaviour:** MAME taps every access of the CPU space with the full address; the RTL takes the
  chip pins. Identical whenever the board's `cs` equals MAME's range test and the range does not overlap the
  address lines (asserted for all 24 configurations).
- **atarisy2:** MAME's `set_range(0100000, 0100777)` = 8000-81FF leaves range bits 9-14 overlapping the chip lines
  A8-A13, so MAME's `test_in` there requires those address bits to equal the table value OR'd with the range value:
  some "in range" tests fire for addresses outside 8000-81FF, and a chip with real pins cannot do that. The driver
  header says "8000-FFFF Program ROM (slapstic mapped here as well)"; the bench runs System 2 with `cs` = 8000-FFFF.
  Not compared against MAME's own System 2 configuration. A System 2 board picks `cs` from the schematic.
- **Bank timing:** `bank` is registered, so it changes the clk after the strobe. MAME changes it after the access
  (tap); the board strobes at the end of the access (README).
- **DRAM bank cell decay** (the real chip reverts to the default bank after ~5 s without CLK, per the MAME FAQ): not in
  MAME, not modelled.
- **`loaded` is not reset** (MAME keeps `m_loaded_bank` over `device_reset`). It is written before it can reach
  `bank` on every path; power-up value 0 (as MAME's constructor).
- **SLOOP** (the GAL-based successor, MAME `atarixga` / other devices) is a different chip: not covered.

## Resource notes

Not synthesised here (Quartus is the user's). Storage: state 4 + bank 2 + loaded 2 = 8 flip-flops. Logic: ~20
constant-mask 14-bit compares (most share the `cs` gate) and a 10-state next-state mux; expected a few tens of ALMs.
**First Quartus build: check the slapstic entity in `map.rpt` / `fit.rpt` is non-trivial (tens of ALMs, 8 registers)
— a parameter-selected table once synthesised to ~nothing in Quartus 17 (sega_decrypt, 2026-10-29, cause not
isolated; see [[Quartus 17.0 SystemVerilog subset]]).**

## Run

```
make -C verify            # lint (17 chips + tb_top), build, run directed + 8 x 4 M random
python3 -B -I verify/run_mutants.py
obj/Vtb_top [all|directed|random] [--seed S] [--seeds K] [--cycles N]
python3 -B -I verify/gen_table.py <mame>/src/mame/atari/slapstic.cpp   # regenerate the RTL table rows
```
Whole suite ≈ 1 min (24 instances per clock); mutants ≈ 10 s.
