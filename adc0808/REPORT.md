# adc0808 — verification report

Written 2026-11-22. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/adc0808/` by default, `OUT=` / `ADC_OUT=` override).

## Result

Run 2026-11-22 on the laptop (Verilator 4.204 at `/usr/local/bin`, built from source with GCC 16.2; Verilator 5.052
at `/usr/bin` for the second lint). Build output: `OUT=/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/adc0808`
(the laptop's path for the desktop's `/Work/Projects/...`).

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, DIV 1 / 2 / 3 / 48 + `tb_top` (no lint_off), 4.204 | clean, no warnings |
| same, 5.052 | clean (after dropping the declaration initialisers: 5.x `PROCASSINIT`; power-on state = `reset`) |
| `ref_selftest` (reference vs hand-derived MAME timings, DIV 1 / 2 / 3 / 48) | 105 checks, 0 failed |
| `fwdref.py rtl/adc0808.sv` | prints nothing |
| Quartus 17 subset greps ([[Quartus 17.0 SystemVerilog subset]]) | no loops, size casts, assignment patterns, `inside`, expression bit-selects, `$clog2` |
| Lockstep, directed | **0 divergences**, 574,240 clocks × 4 instances |
| Lockstep, random | **0 divergences**, 8 seeds × 4 M clocks × 4 instances |
| Coverage | 0 holes (DIV 1 exception below, asserted) |
| Mutation controls (16 single-bug RTL copies) | 16 caught, 0 survivors |
| Quartus 17 compile / hardware | not yet |

## Method

1. **Reference.** `adc_ref.h`: line-for-line transcription of MAME `adc0808.cpp` (`device_start`, `update_state`,
   `data_r`, `address_w`, `start_w`, `eoc_r`, `address_offset_start_w`, `address_data_start_w`), MAME's member names
   and state enum order. Source md5s: `adc0808.cpp` 0914fb1b…, `adc0808.h` b5d95af5…. Only the timer is replaced,
   mechanically: `adjust(never)` -> 0, `adjust(from_hz(clock()))` -> DIV, `adjust(from_ticks(64, clock()))` ->
   64 × DIV fabric clocks; `device_start`'s periodic timer from time zero (first callback = IDLE -> never) -> 0.
   `m_eoc_ff_cb` drives a flip-flop variable (the RTL's `eoc_ff`). Omitted: logerror, save state.
2. **Time base.** MAME schedules "one ADC clock from now" from the instant of each event, not on a clock grid, so
   the RTL counts fabric clocks from the event too: exact when the fabric clock is DIV × the ADC clock (both Atari
   boards: DIV = 48 exactly).
3. **Same-clock order** (MAME has none; both sides use this one): timer step, `rd`, `start` level, `ale`, `aos`.
   So a read in the clock a conversion ends leaves `eoc_ff` clear, and an `aos` in that clock starts a new
   conversion after the end was recorded.
4. **Lockstep** (`tb_adc.cpp`): one RTL instance per DIV (1, 2, 3, 48; 1 and 2 put timer expiries and pin events in
   the same clocks constantly), each with its own pins. Every clock, every instance: `dout` vs `m_sar`, `eoc`,
   `eoc_ff`, state vs `m_state`, countdown vs the reference timer, start latch vs `m_start`, address vs `m_address`.
   First divergence: exit 1 with the last 16 clocks.

## What the bench covers

| Suite | Content |
|---|---|
| directed | one conversion per channel (input moved mid-conversion, read after); START pin falling at every ADC clock of a conversion (MAME cuts a running conversion to one ADC clock); restart by `aos` at every third ADC clock; `ale` at every third ADC clock; end + `rd` + `aos` in one clock; `aos` with START held high |
| random | 8 seeds × 4 M clocks; per instance a driver re-rolled every 4096 clocks: board-like (`aos` now and then, often with a read, sometimes timed around the end), pin-level (START held for random lengths, `ale`, `rd`, rare `aos`), chaos (every pin random); random inputs; rare resets |

Coverage gates (each must be non-zero per instance, else exit 3): START rising in each of the 4 states,
`update_state` in each of the 4 states (IDLE = an expiry after a falling-edge re-arm), completed conversions,
conversions cut short by a falling edge, restarts while RUNNING, end + read and end + `aos` in one clock, `ale` while
RUNNING, `aos` with START high, input changed between the first and the final sample, reset while RUNNING,
falling-edge re-arms, reads that clear a set `eoc_ff`. Smallest counts (DIV 48): end + `aos` 19, reset while
RUNNING 110, end + read 159, IDLE expiries 13.

**DIV 1 exception (asserted, not skipped):** a START rising edge while in START is unreachable at DIV 1 — START is
entered with the timer at 1 and every event re-arms it to 1, so the next clock's timer step always reaches READY
before any pin event. The bench fails if that count is ever non-zero at DIV 1.

## The rig can fail

`run_mutants.py` makes single-bug RTL copies under the build dir (never in the repo), builds each, runs directed +
2 seeds × 0.5 M random clocks. All 16 caught:

| Mutant | First divergence |
|---|---|
| conversion 63 clocks | cyc 5, DIV 1 timer |
| READY skipped | cyc 4, DIV 1 dout |
| EOC low at START | cyc 4, DIV 1 eoc |
| falling edge not re-arming | cyc 32,690, DIV 1 timer |
| rising edge not entering START | cyc 28,843, DIV 1 state |
| read not clearing the flip-flop | cyc 72, DIV 1 eoc_ff |
| read losing to the end in the same clock | cyc 563,259, DIV 1 eoc_ff |
| end keeping the first sample | cyc 69, DIV 1 dout |
| flip-flop not set | cyc 69, DIV 1 eoc_ff |
| `aos` always rising | cyc 574,260, DIV 2 state |
| `aos` not latching the address | cyc 3,608, DIV 1 address |
| `ale` ignored | cyc 470,914, DIV 1 address |
| sample from the live `addr` pin | cyc 3,610, DIV 1 dout |
| IDLE expiry re-arming | cyc 278,835, DIV 1 timer |
| timer firing one clock early | cyc 4, DIV 1 state |
| reset SAR 0x00 | cyc 1, DIV 1 dout |

## Differences from MAME

- Event timing is quantised to the fabric clock (MAME: exact attotime). The boards' bus events are fabric-clock
  aligned anyway.
- Board hookups: MAME's `address_offset_start_w` happens at the CPU access; the boards strobe `aos` once per bus
  cycle at their decode point.
