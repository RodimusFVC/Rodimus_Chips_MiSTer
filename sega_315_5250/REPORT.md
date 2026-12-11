# sega_315_5250 — REPORT

Date 2026-11-27. Reference: MAME `sega_315_5250_compare_timer_device` (`segaic16_m.cpp` md5 a6d952a7..., `segaic16_m.h`
md5 b6bf54d0...), extracted verbatim by `verify/gen_ref.py` (class + 10 member functions) behind a small shim.
Tools: Verilator 4.204, g++ 16.2.

## Reference selftest (`make selftest`)

46 / 46 checks of the generated reference against values worked out by hand from the source: every compare outcome,
bounds in either order, read aliases 5 / 6, history (offset 6 does not shift, offset 4 clears, results 16-31 lost,
result 32 back in bit 0), timer count / expiry / reload / disabled-at-FFF, acknowledge by read 9 and write D, reload
bits 11-0, `exck` level kept across reset, sound byte (UDS-only write, offset F). The history wrap (undefined behaviour
in MAME's C++) was checked identical at -O0 / -O1 / -O2 / -O3.

## Lockstep (`make full`, 16 processes, ~1 min)

| | |
|---|---|
| runs | 28 (directed x 4, random x 16 x 4 M clocks, timer-heavy x 8 x 4 M clocks), **0 failed** |
| clocks | 96,168,982 |
| operations | **65,428,439** = 15,980,699 reads + 24,028,476 writes + 4,799,510 `zrd` + 20,555,421 `exck` edges + 64,333 resets |
| values compared | 2,425,004,759 (per clock: 16 read values, `irq`, `zint`, `zq`, counter, history + position, reload, enable, `exck` level; per access: the `rd` / `zrd` value) |
| **mismatches** | **0** |
| coverage | 28 / 28 bins hit (table below) |

| bin | hits | bin | hits |
|---|---|---|---|
| below / above / inside | 1,238,287 / 1,257,071 / 1,262,295 | bounds swapped: below / above / inside | 1,185,534 / 1,182,270 / 1,243,224 |
| equal bounds | 117,107 | history bit set | 619,067 |
| history result 16-31 (lost) | 10,733 | history position past 31 (wrap) | 7,914 |
| timer fire, enabled / disabled | 32,975 / 263 | timer count | 17,644,506 |
| ack: read 9 / read D / write 9 / write D | 779,644 / 778,099 / 1,167,973 / 1,167,989 | sound write B / F | 1,168,550 / 1,168,772 |
| `zrd` clears `zint` | 1,527,020 | `zrd` + sound write, one clock | 117,596 |
| ack + timer expiry, one clock | 679 | reload write + edge, one clock | 433,203 |
| enable write + edge, one clock | 434,416 | reset with `exck` high | 21,592 |
| write 6 (no history) / write 4 (clear) | 1,844,332 / 1,828,940 | partial byte-lane write | 4,795,902 |

Directed: every pair of 20 edge values as bounds with every edge value as value (through offsets 2 and 6), 200 history
runs of 0-69 results with random outcomes and lanes, timer from 0 through several expiries with every acknowledge form,
enable toggles, disabled-at-FFF, reset with `exck` high, ack / reload / enable writes in the same clock as an edge, the
sound mailbox with `zrd` in the same clock as a write, an X-board frame (`exck` = V0 over 8 frames of 262 lines, IRQ
acknowledged by read 9), every offset read and written.

## Mutants (`make mutants`)

22 single-point RTL bugs (unsigned compare, min picking the larger bound, inclusive below, flag bits swapped, offset 6
shifting the history, history wrapping at 16, position advancing only on inside, clear keeping the position, read 5
returning the value, read 7 unclamped, disabled timer not firing, reload / enable taken from before a same-clock write,
acknowledge beating the expiry, `zrd` beating a sound write, read not acknowledging, acknowledge decoding ignoring A4,
`exck` detector cleared by reset, sound byte from the upper lane, reload / enable ignoring the lanes, counter wrapping
to 0 instead of reloading): **22 / 22 caught**, control passes. Log: `.../sega_315_5250/mutants.txt`.

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/sega_315_5250.sv`, `verify/tb_top.sv`, `rtl/sega_315_5250_fleet.sv` (against
  the scratch master package + proposal): clean.
* `fwdref.py` on the RTL and wrapper: prints nothing. `t48sv/verify/lint/q17_check.py`: 0 findings (the master `tools/`
  has no Quartus-17 checker).

## Not measured

No Quartus run. Expected: ~115 registers (bounds, value, history, reload, counter, compare result, sound byte), three
16-bit signed comparators and their muxes, a 12-bit incrementer; no DSP, no memory.
