# okim6295 — verification report

Written 2026-11-23. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/okim6295/` by default, `OUT=` / `OKI_OUT=` override).

## Result

Run 2026-11-23 on the laptop (Verilator 4.204 at `/usr/local/bin`; Verilator 5.052 at `/usr/bin` for the second
lint). Build output: `OUT=/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/okim6295` (the laptop's
path for the desktop's `/Work/Projects/...`).

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, `okim6295` + `tb_top` (no lint_off), 4.204 | clean, no warnings |
| same, 5.052 | clean |
| `ref_selftest` (reference vs hand-derived MAME values) | 814 checks, 0 failed |
| `fwdref.py rtl/okim6295.sv` | prints nothing |
| Quartus 17 subset greps ([[Quartus 17.0 SystemVerilog subset]]) | no loops, size casts, assignment patterns, `inside`, expression bit-selects (function results go through wires), `$clog2` |
| Lockstep, directed (3 ROM latency pairs: 0/1, 3/8, 12/20) | **0 divergences**, 1,424,568 clocks × 2 instances |
| Lockstep, random | **0 divergences**, 8 seeds × 4 M clocks × 2 instances (128,280 + 131,072 samples compared) |
| Coverage | 0 holes |
| Mutation controls (25 single-bug RTL copies) | 25 caught, 0 survivors |
| Quartus 17 compile / hardware | not yet |

## Method

1. **Reference.** `oki_ref.h`: line-for-line transcription of MAME `okim6295.cpp` (`write`, `read`,
   `device_reset`, `okim_voice::generate_adpcm`) and `okiadpcm.cpp` (`reset`, `clock`, `compute_tables`), MAME's
   member names. Source md5s: `okim6295.cpp` 57500c24…, `okim6295.h` 47b5ef69…, `okiadpcm.cpp` 264cd9e0…,
   `okiadpcm.h` f062cce3…. Replaced, mechanically: the stream (one sample per tick, ticks counted as the RTL counts
   chip clocks), the float volume (x 32: exact integers) and the float sum (integer sum = MAME's output x 65536),
   `read_byte(a)` -> `rom[a & 0x3ffff]`. `device_reset` is the chip's `vrst` (JSA II resets the OKI from WRIO bit 2: voices
   stop, `m_command` is kept). Bench-only observation (marked): coverage counters, `last_start`.
2. **Time base.** MAME applies a write at its instant and generates samples on the stream's grid. The RTL keeps that
   order exactly with an event queue (voice resets, writes and ticks in arrival order; same clock: voice reset, write,
   tick) and a
   sequencer that applies them one at a time, so ROM latency only delays when a sample appears, never its value.
3. **Lockstep** (`tb_oki.cpp`): two RTL instances with their own pins and ROM answers (rom_ok after a random 0..L
   clocks per access, garbage on rom_data until then, rom_ok noise while rom_rd is low). Compared: every
   `sample_ce` against the reference's sample for that tick, in order; and every clock a chip is idle: status,
   pending command and number, and for each playing voice base / index / count / signal / step / volume, plus no
   reference sample owed. Sanity: the queue never fills, the chip never owes more than 8 samples (seen: queue 4,
   owed 2).
4. **Directed** (`directed()`): the `ref_selftest` sequence on the RTL; every volume code; clamp phrases (0x77 /
   0xFF runs); a phrase ending at 0x3FFFF; a phrase table entry with bits above 17 set; a generated nibble stream
   that decodes every (step, nibble) entry of the 49 x 16 table; pin7 low and toggled mid-period; 200 writes landing
   in the exact clock of a tick (start, stop and phrase bytes); a reset while voices play; 40 voice resets (while
   voices play, with a first byte pending, and in one clock with a write and a tick).
5. **Random**: per instance, phases (re-rolled every ~60 k clocks) of driver mode (game-like / busy / chaos), chip
   clock (every clock, every k-th, random), ROM latency (0..30; <= 20 with cen every clock, a sim speed-up: on a board
   a sample period is thousands of fabric clocks), pin7 flips, rare resets. Commands: starts (single voice 80 %,
   any mask), stops, any byte. ROM images: random phrase tables (valid, short, long, invalid, top-of-ROM, bits above
   17) and sample data with mixed nibble statistics; voice resets now and then; a new image now and then, only while both chips are idle (the
   reference reads the ROM the instant an event lands, the chip a few clocks later).
6. **Mutation controls** (`run_mutants.py`): 25 single-bug copies, each built and run (directed + 2 seeds x 1 M):
   signal clamp high / low, step clamp, an index-shift entry, a step-table entry, nibble order, two volume entries,
   count formula, start <= stop accepted, restart of a busy voice, stop mask bits, status high nibble, tick period,
   pin7 polarity, tick before write in the same clock, ADPCM signal not reset at start, rom_ok ignored, end one nibble
   late, reset keeps the pending command, a bit-7 second byte taken as a new command, nibble address, voice reset
   clears the pending command / is ignored / comes after the write in one clock. All caught.

## Coverage (full run)

Per instance: all 784 diff-table entries decoded; signal clamps high 12,667 / 10,852, low 10,448 / 10,171; step clamps
high 19,657 / 17,692, low 82,674 / 86,840; voice ends 1,076 / 1,020; voice resets while playing 1,089 / 1,154, with a
command pending 490 / 568, with a write and a tick in the same clock 120 / 120; every volume code started; invalid phrases, starts on a busy voice, multi-voice starts, stops of playing
voices, writes in a tick clock, writes while busy, ROM answers at latency 0 and at the phase maximum, 4 voices
playing: all non-zero.

## Rerun

```
cd verify
make selftest OUT=<dir>
make lint
make build run OUT=<dir>                 # directed + 8 seeds x 4 M clocks
OKI_OUT=<dir> python3 -B -I run_mutants.py
```
