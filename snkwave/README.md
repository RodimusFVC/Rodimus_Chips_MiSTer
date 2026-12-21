# snkwave

SNK wave generator: the single-voice programmable-waveform circuit on SNK's A2003 sound board (A2003UC03-01, TTL:
LS174 latches, LS163 counters, LS151 muxes, LS86 XORs, R-2R ladder), MAME's `SNKWAVE`. Own design from the A2003
schematic (marvinsmaze.pdf p.20-21), checked against MAME's `devices/sound/snkwave.cpp` (Nicola Salmoria,
BSD-3-Clause).

## MAME users

`SNKWAVE` in snk.cpp: marvins, vangrd2 (madcrash / madcrush configs instance it too). Fleet users: SNKZ80 (slot
`snkwave_0`, marvins board, planned).

## Files

| File | |
|---|---|
| `rtl/snkwave.sv` | the chip (one module) |
| `rtl/snkwave_fleet.sv` | wrapper on `chip_pool_pkg::snkwave_i_t` / `_o_t` (master since 2026-12-15) |
| `verify/` | `gen_ref.py` (builds `ref_snkwave.h` from `verify/mame/`), `tb_snkwave.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `snkwave.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`snkwave`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous: latches, counter and step cleared (A2003: latches on a reset net, counters free-running) |
| `ce` | in | 1 | chip clock enable, 8 MHz (A2003 sound XTAL) |
| `wr` | in | 1 | register write, one clock |
| `a` | in | 3 | sound CPU A2..A0 (0x8000-0x9FFF decode, A3-A12 mirror): 2 F1, 3 F2, 4-7 W3-W6; 0 / 1 = the AYs, ignored |
| `din` | in | 8 | F1: freq[11:6] = din[7:2]; F2: freq[5:0] = din[5:0]; Wn: sample 2k = din[6:4], 2k+1 = din[2:0] |
| `dout` | out | 4 | DAC code |

Every `ce` the 12-bit counter counts up and reloads `freq` after 0xFFF; leaving 0xFFF clocks the 4-bit step counter
(one step per 0x1000 - freq clocks, tone = 8 MHz / (16 x (4096 - freq))). Steps 0-7 play samples 0-7 as `8 + s`,
steps 8-15 play samples 7-0 as `7 - s`. A write on a `ce` clock takes effect from the next clock.

**DAC (board side):** the A2003 ladder (10k legs, 5.1k series, 10k termination) is linear within 0.05 LSB, so `dout`
is the level: open-circuit output = dout / 16 x V(high) to 3 decimals. The mix (wave 1k into the sum node, each AY
group 10k, 0.047 uF) belongs to the board.

## Differences from MAME (hardware followed)

| Case | A2003 / this chip | MAME |
|---|---|---|
| freq = 0xFFF | counter runs on to 0xFFF and holds there (RCO stays high, the step clock stops): output holds its level | `sound_stream_update` returns: counter and position frozen where they were, output 0 |
| leaving 0xFFF | first clock reloads and steps | continues from the frozen counter |
| power-up | W latches 0 -> backward half plays 7 (DAC 7 - 0) | waveform array zeroed until the first W write (backward half 0, not ~0) |
| output | instantaneous 4-bit level every clock | box filter of 256 clocks (CLOCK_SHIFT 8), bipolar `s << 4` / `~(s << 4)` |

All are inaudible after the board's AC coupling except a phase shift of the wave after a 0xFFF silence.
