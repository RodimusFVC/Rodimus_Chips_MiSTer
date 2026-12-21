# x2212

## From the source header

```
 x2212.sv — Xicor X2212 256 x 4 NOVRAM
 Copyright (C) 2026 Rodimus
 Ported from MAME devices/machine/x2212.cpp (smf, Barry Rodewald, BSD-3-Clause)

 a / din / we / cs  write(): sram[a] = din (cs & we, one-clock strobe)
 dout               read():  sram[a], REGISTERED (holds sram[a] of the previous clk)
 store_n            MAME store(!store_n):  falling edge copies SRAM -> E2
 recall_n           MAME recall(!recall_n): falling edge copies E2 -> SRAM
 nv_a/nv_din/nv_we/nv_dout   second port onto the E2 array (MiSTer NVRAM loader / saver), nv_dout registered
 busy               high for 257 clks while a store / recall copy runs
```

## Interface

`x2212(clk, rst, cs, we, a[7:0], din[3:0], dout[3:0], store_n, recall_n, busy, nv_a[7:0], nv_din[3:0], nv_we, nv_dout[3:0])`,
one clock domain. SRAM = single-port RAM, E2 = true dual-port RAM (both infer M10K, one block each).

- **Bus:** write when `cs & we` (one clock); `dout` is registered: present `a`, read `dout` one clk later. Reading the
  address written on the same clk is undefined. No read strobe (MAME's read has no side effect).
- **store_n / recall_n:** the pins. A falling edge starts the copy (MAME acts on a rising `state` argument; the Sente
  board calls `recall(!latch output 7)`, so connect `recall_n = latch output 7`, `store_n = 1`).
- **busy:** MAME copies in zero time, the RTL walks the 256 nibbles in 257 clks. While `busy` there must be no bus access,
  no nv access and no new falling edge (it would be ignored); `dout` is undefined. SAC-1: the game recalls at start-up and
  does not touch the NOVRAM for far longer than 257 clks.
- **NVRAM loader / saver:** `nv_*` is port A of the E2 array: write with `nv_we` (loader), read `nv_dout` one clk after
  `nv_a` (saver). The E2 array is what MAME's `.nv` file holds (`nvram_read` / `nvram_write`; MAME keeps 8-bit bytes,
  only the low nibble exists). Two X2212 = 512 bytes in the core's `nvram.v`.
- **Auto save** (MAME `set_auto_save(true)`, used by both SAC-1 NOVRAMs): MAME does a store before it writes the file. Do
  the same: pulse `store_n` low for one clk (back high), wait for `busy` low, then read E2 through `nv_*`.
- `rst` clears the edge detectors and the copy engine only (the arrays are RAM). Power-up contents: SRAM and E2 = 0xF (MAME: 0xff
  fills). The core's loader overwrites E2 (then a recall loads it into the SRAM, as the game does).

## Files

| File | md5 |
|---|---|
| `rtl/x2212.sv` | 52ec351b |

A core lists `rtl/x2212.sv` in `files.qip`; no `.qip` of its own.

Written 2026-12-18 (new; no earlier copy in any core). No datasheet in the repo: no datasheet deviation.

Verification: `verify/` + `REPORT.md` — Verilator lockstep against a C++ transcription of MAME `x2212_device`,
0 divergences over 200 M clocks (200 k copies); 18 / 18 mutation controls caught.

## Fleet users

- BallySenteSAC1 (system NOVRAM at 9b00 / cartridge NOVRAM at 9c00; two instances, one per nibble of the byte)

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
