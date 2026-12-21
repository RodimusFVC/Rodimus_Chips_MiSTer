# mm5837

## From the source header

```
 mm5837.sv — National Semiconductor MM5837 digital noise source
 Copyright (C) 2026 Rodimus
 Ported from MAME devices/sound/mm5837.cpp / .h, class mm5837_source (Dirk Best, BSD-3-Clause)

 17-bit shift register (x^17 + x^14 + 1, 131071 shifts, maximal length). ce = one call of mm5837_source::clock();
 out = the bit clock() returns (m_shift bit 16 after the shift), held until the next ce. rst = reset() (0x1ffff).
```

## Interface

`mm5837(clk, rst, ce, out)`, one clock domain. One `ce` pulse per shift clock; `out` is registered (the shift register's
top bit), 1 after reset. 17 flip-flops, one XOR.

## Shift clock rate (MAME `mm5837_source::frequency(vdd)`)

The chip's rate depends on VDD (negative supply, -6.2 .. -15 V):
`f = max(2 * (191.98 vdd^3 + 5448.4 vdd^2 + 43388 vdd + 105347), 100)` Hz, truncated to an integer (the factor 2: MAME's
note says the 17-bit register ticks twice per "clock"). MAME's stream device calls `clock()` once per output sample at this
rate; its timer device once per period. Values from the reference (`verify/mm5837_ref.h`, double arithmetic as MAME):

| VDD (V) | shift clock (Hz) |
|---|---|
| -6.2 | 100 |
| -6.5 | 1594 |
| -7.0 | 5506 |
| -7.5 | 10835 |
| -8.0 | 17293 |
| -8.5 | 24592 |
| -9.0 | 32443 |
| -9.5 | 40560 |
| -10.0 | 48653 |
| -10.5 | 56436 |
| -11.0 | 63620 |
| -11.5 | 69916 |
| -12.0 | 75038 |
| -12.5 | 78697 |
| -13.0 | 80605 |
| -13.5 | 80474 |
| -14.0 | 78016 |
| -14.5 | 72944 |
| -15.0 | 64969 |

Sente SAC-1 sound board: `noise.set_vdd(-8.0)` -> **17293 Hz** (the commented-out `-6.5` -> 1594 Hz: "seems too low").
The core picks its divider: `ce` every `clk_hz / 17293` clks (fractional accumulator if the clock is not a multiple).

## Files

| File | md5 |
|---|---|
| `rtl/mm5837.sv` | 2e4d8ab1 |

A core lists `rtl/mm5837.sv` in `files.qip`; no `.qip` of its own.

Written 2026-12-18 (new; no earlier copy in any core).

Verification: `verify/` + `REPORT.md` — Verilator lockstep against a C++ transcription of MAME `mm5837_source`, 0 divergences
over 201 M clocks (66 M shifts); 11 / 11 mutation controls caught.

MAME's `zero` feedback term (`m_shift == 0`) is not implemented: it can never be true (see the RTL header and REPORT).

## Fleet users

- BallySenteSAC1 (sound board 6VB: noise source through the R19 / R20 / C115 high-pass into the CEM3394 external input)

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holder is credited). See `LICENSE`.
