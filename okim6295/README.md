# okim6295

## From the source header

```
 okim6295.sv -- OKI MSM6295 4-voice ADPCM sample player
 Port of MAME src/devices/sound/okim6295.cpp (license:BSD-3-Clause, copyright-holders: Mirko Buffoni, Aaron Giles)
 and src/devices/sound/okiadpcm.cpp (license:BSD-3-Clause, copyright-holders: Andrew Gardner, Aaron Giles).
 MAME applies a command the instant it is written and makes every voice's sample at each stream tick (chip clock
 / 132 or / 165). Here every voice reset, write and tick goes into one event queue in arrival order (in one clock:
 voice reset, write, tick), and a sequencer applies the events one at a time with MAME's rules, fetching ROM
 bytes through a request port of any latency. So each sample is MAME's sample for that tick; the status byte is
 MAME's whenever the chip is idle and lags the queue by the ROM fetch time otherwise.
```

## Interface

`okim6295(clk, reset, cen, pin7, vrst, wr, din[7:0], dout[7:0], idle, rom_addr[17:0], rom_rd, rom_data[7:0], rom_ok,
sample[19:0], sample_ce)`, one clock domain.

| Port | Meaning |
|---|---|
| `cen` | the chip clock: one pulse per MSM6295 clock (JSA II: 3.579545 MHz / 3 = 1.193 MHz, every 36th clock at 42.954545 MHz) |
| `pin7` | SS pin: 1 = a sample every 132 chip clocks, 0 = every 165 (a change mid-period ends the period at the new length, or at once if already past it) |
| `vrst` | 1-clk strobe: MAME `device_reset` — every voice stops, a pending first command byte stays pending (JSA II: a WRIO write with bit 2 low) |
| `wr` + `din` | 1-clk strobe: write the command register (`0x80 \| phrase`, then `voices << 4 \| volume`; a byte with bit 7 clear stops the voices in bits 6-3) |
| `dout` | status `0xF0 \| playing` (bit n = voice n) |
| `idle` | nothing queued or in progress: `dout` is MAME's status for now |
| `rom_addr` / `rom_rd` | the byte wanted (18 bits: the ROM window; a board's bank switching maps it) and a level request |
| `rom_data` / `rom_ok` | `rom_ok` = `rom_data` is the byte at `rom_addr`, any number of clocks after `rom_rd` (combinational from the address is fine: ddr_rom's byte port `byte_rdy`) |
| `sample` | sum over the voices of signal (-2048..2047) x volume step (32, 22, 16, 11, 8, 6, 4, 3, 2, then 0): MAME's float output x 65536 (signed, up to ±262,144) |
| `sample_ce` | 1-clk pulse: `sample` holds the new value (one per tick) |
| `reset` | power-on state: voices off, no command pending, queue empty, tick counter 0. No declaration initialisers: hold `reset` at power-up |

Event queue: 8 entries. A full queue drops what does not fit; with ROM answers within a few µs and a CPU writing
µs apart (a board), it holds one or two events. A phrase lookup reads the 6 phrase-table bytes at `phrase x 8` (one
8-byte DDR3 word through ddr_rom's byte cache); a tick reads one byte per playing voice.

Known difference from MAME: the status byte lags the queue (MAME's status whenever `idle`); a voice whose phrase
turns out invalid (start >= stop) is never reported busy, as in MAME, because the lookup finishes before the status
changes.

## Files

| File | md5 |
|---|---|
| `rtl/okim6295.sv` | 0dea7441 |

Written 2026-11-23 (new; our own chip, not jotego's jt6295).

## Verification

`verify/`: `oki_ref.h` (MAME transcription), `ref_selftest.cpp` (reference vs hand-derived values, g++ only),
`tb_top.sv` + `tb_oki.cpp` (Verilator lockstep, 2 instances, random ROM latency), `run_mutants.py` (25 single-bug
controls), `Makefile`. Status (`REPORT.md`): lint clean on Verilator 4.204 and 5.052, lockstep 0 divergences
(~259,000 samples), 0 coverage holes (all 784 decode-table entries, both clamps, all 16 volume codes, voice resets),
25 / 25 mutants caught. Not yet in Quartus / on hardware.

## Fleet copies

- Atari68K (pool slot `oki_0`): Escape board JSA II (klaxp1 / klaxp2, guts); ROM through ddr_rom's byte port.

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
