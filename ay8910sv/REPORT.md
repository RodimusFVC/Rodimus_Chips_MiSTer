# ay8910sv — REPORT

Date 2026-12-02 (TYPE 4 added; first version 2026-11-27). Reference: MAME 0.289 `ay8910.cpp` / `.h` (md5 c0eaad97 / f3ab89f2), compiled verbatim into
`verify/ay8910_ref.h` by `verify/gen_ref.py` behind a small framework shim (only `#include` lines dropped and
`private:` / `protected:` opened). Output tables from MAME's own `build_mixer_table()` (`verify/gen_tables.py`).
Tools: Verilator 4.204. RTL md5: `rtl/ay8910sv.sv` 3674208c, `rtl/ay8910sv_fleet.sv` 05368b49 (before TYPE 4:
48b5669c / af815e8f). Build output and logs: `/Work/Projects/verilator_local_files/ay8910sv/` (`full_results.txt`,
`mutants.txt`, `jt49cmp_results.txt`, `jt49cmp_new_results.txt`; the 2026-11-27 runs as `*_2026-11-27.txt`).

## TYPE 4 (2026-12-02)

`TYPE` 4 = AY-3-8910 or YM2149 chosen at run time by the new input `ym` (pool field `ay8910_i_t.ym`, last field):
`ym` 0 = TYPE 0, `ym` 1 = TYPE 3 (read-back masks, envelope steps / period, tables, tied output). `ym` is latched
while `rst` is high (the last `rst` clk counts) and ignored outside it. `VOL_TAB` / `ENV_TAB` must be 0 under TYPE 4
(elaboration stops otherwise; built-in tables of the selected chip), `TAB3D` = the AY side. TYPE 0-3: `ym` ignored, the
select is a constant, and the original eight configurations give the same compares and 0 mismatches on the same
stimulus as on 2026-11-27.

## Reference selftest

70 / 70 checks against values worked out by hand from `ay8910.cpp`: reset state, register masks, period 0, a period
lowered below the count (101/3 -> 33 toggles, count 2), the first noise shift (1 -> 0x10000), envelope shapes, the
shape write that keeps the count, port callbacks, a legacy table value cross-checked in Python (1698).

## Lockstep

Twelve configurations, one shared stimulus, each against its own MAME devices: AY-3-8910 legacy 1 k / discrete 3.3 k /
resistor 1 k / single-output 1 k; AY-3-8912 legacy + single output 2.2 k; AY-3-8913 discrete with 1 k / 2.2 k / 4.7 k
loads; YM2149 legacy and discrete; TYPE 4 with `ym` 0 at every reset (vs MAME's `ay8910_device`), `ym` 1 (vs
`ym2149_device`), and two with `ym` random at each reset (one with `MIX3D` = 1 and a legacy + single-output `TAB3D`).
A TYPE 4 configuration runs both MAME devices on every access and is compared with the one its latched `ym` selects
(with `MIX3D` and `ym` 1, `mix` must be 0, as TYPE 3); its `ym` pin is random noise outside `rst` (own random stream, so
the other configurations' stimulus is unchanged) and is changed again within some resets. Each port's read-back mode is
pins on some configurations and latch on others.

Before every chip-clock step the whole state is compared: registers, latch and select, divider, tone counts and
outputs, noise count / prescaler / LFSR, envelope count / step / attack / hold / alternate / holding, sample outputs,
port outputs. Port strobes are compared after every clk, every read is checked, and every `sample` strobe must land
exactly 7 clk after its tick.

| | |
|---|---|
| steps | **236,918,641** chip-clock steps (same stimulus as 2026-11-27), 2,367,804,340 state compares |
| **mismatches** | **0** |
| also | 878 k reads, 511 k port events, 333.4 M samples; 2026-11-27 extra run with `cen` every 48-50 clk: 1.5 M steps, 0 mismatches |

| Configuration | samples | state compares | mismatches | |
|---|---|---|---|---|
| ay_legacy | 27,494,442 | 198,745,954 | 0 | |
| ay_discrete | 26,904,558 | 200,249,631 | 0 | |
| ay_resistor | 27,806,227 | 197,539,108 | 0 | |
| ay_single | 28,645,570 | 193,880,778 | 0 | |
| ay12_legsingle | 26,993,468 | 200,157,388 | 0 | |
| ay13_discrete | 28,383,758 | 194,858,550 | 0 | |
| ym_legacy | 27,956,977 | 195,802,254 | 0 | |
| ym_discrete | 28,345,476 | 196,156,152 | 0 | original eight: 1,577,389,815 compares = 2026-11-27 |
| t4_ay | 27,494,442 | 198,745,718 | 0 | 1,608 resets, all ending in `ym` 0 |
| t4_ym | 26,904,558 | 200,249,394 | 0 | 1,608 resets, all ending in `ym` 1 |
| t4_switch | 27,806,227 | 197,538,870 | 0 | 805 resets ending in AY, 803 in YM; 13.8 M samples on the YM side |
| t4_switch3d | 28,645,570 | 193,880,543 | 0 | 788 / 820; 14.6 M YM-side samples |

Coverage: every register written >= 83 k times and read >= 26 k times; all 8 bus codes; tone at period 0 / 1 / max; a
period lowered below the running count 149 k times (quotients 2 to 256+); noise shifts at every period 0-31 (>= 85 k
each); all 16 envelope shapes stepping, all 4 repeating shapes wrapping, all 12 holding shapes reaching hold; envelope
period 0 / 1 / 0xFFFF; shape rewrites while holding (22.8 k) and running; direction switches both ways on both ports
(>= 67 k each); both read-back modes; the 8912 / 8913 port subsets; 19.3 k resets over the twelve configurations
(8.1 k mid-sample); `sel` low on part of the run. (Coverage counts are summed over all configurations.)

## Mutants

45 / 45 caught, control passes (every one by the first, dense random run). The original 31 (same bugs, patterns moved
to the renamed `emask` / `ysel` / `tv0` lines): tone, noise, envelope (including resetting the count on a shape write,
jt49's way), masks, address decode, deselected reads, the pins store, port callbacks, reset, mixer, the tied-output
code, per-channel tables, `sel`. 14 new on TYPE 4:

| Mutant | Bug | Caught by |
|---|---|---|
| t4_ym_live | `ysel` = the live `ym` pin | t4_switch, ch_val |
| t4_latch_always | `ym` latched every clk, not only in reset | t4_switch, ch_val |
| t4_rst_uses_old | reset uses the previous `ym` | t4_switch, env step after a reset |
| t4_inverted | latched select inverted | t4_ay, ch_val |
| t4_mask_never / t4_mask_always | AY read-back masks off / also on the YM side | t4_ay / t4_ym, register 3 |
| t4_eper_fixed / t4_emask_fixed | envelope period / step count from the fixed TYPE | t4_ym, env count / env step |
| t4_tab_ay_only / t4_tab_ym_only | only one table set | t4_ym / t4_ay, ch_val |
| t4_tab_env_ay | AY envelope table on the YM side (channel A) | t4_ym, ch_val |
| t4_mix3d_ym / t4_mix3d_zero | tied output on the YM side / zero on the AY side | t4_switch3d, mix |
| t4_no_port_b | TYPE 4 without port B | t4_ay, reset port strobe |

## Lint and checks

`verilator --lint-only -Wall` clean on the RTL (TYPE 0-4, with and without `MIX3D`), all twelve configurations, and the
wrapper (TYPE 0 / 4) against the master package and against a scratch copy of it with the proposal in place of its AY
types. TYPE 4 with a non-zero `VOL_TAB` or `ENV_TAB` is refused at elaboration (checked by `make lint`). `fwdref.py`: no output. The master `tools/` has no Quartus-17 checker; the
chips repo's `t48sv/verify/lint/q17_check.py`: 0 findings (`declare_before_use.py`: 2 false positives, the 2-D `r`
declaration and the package name).

## Size (estimate, no synthesis run)

TYPE 4 adds one flip-flop and the YM2149 table lookup beside the AY one; TYPE 0-3 unchanged. About 365 flip-flops plus 66 for `ch_val` / `mix` (they drop out if a board leaves them unconnected). Probably 1.5-2x
jt49's area, mostly the tone divider. Longest path: two chained 13-bit compare-subtracts, well inside 50 MHz. With
`MIX3D` = 1 the tied-output ROM (from the 17,442-bit `TAB3D` parameter, built by an `initial` loop) takes ~2 M10K.

MAME's tone `while` loop (a period lowered below the running count subtracts many times in one sample) is a 6-clk
division after each tick, which is why outputs appear 6-7 clk after the tick.

## jt49 comparison (information only)

Against the fleet copy (Konami82) and the newer upstream copy (`verilator_local_files/jt49/probe/new`):

| Case | MAME / ay8910sv | jt49 (Konami82) | newer jt49 |
|---|---|---|---|
| read after reset, nothing latched | FF | 00 | 00 |
| data write before any address | ignored | accepted | accepted |
| R14 / R15 over reset | kept | cleared | reads the pins |
| R14 read, port input / output (pins A5, R14 3C) | pins mode A5 / A5; latch mode 3C / 3C | A5 / 3C | A5 / A5 |
| IOA_out while port is input | FF | register | register |
| read-back masks | AY-3-8910 only | every type | every type |
| tone and noise period 0 | = period 1 | = period 1 | **muted** |
| period lowered below the count | MAME's loop | one toggle; output level differs in 22 of 40 cases | differs in 18 of 40 |
| noise bit | LFSR bit 0 | inverted (same LFSR, leads by 2*NP-3 samples) | inverted |
| AY envelope | 16 steps | 32 half-size steps (same cycle length) | same |
| shape rewritten mid-step | count runs on (63 samples to next step in the test) | restarts (2 samples) | same |

The fleet's current jt49 (Konami82) treats period 0 as 1, as MAME does; only the newer upstream mutes it
(`MUTE_NULL_PERIOD=1` default). Migration table and level changes: `README.md`.
