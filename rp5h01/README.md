# rp5h01

Ricoh **RP5H01** serial security PROM in SystemVerilog: 72 bits (64 + 8 "dummy") read one bit at a time through a
6- or 7-bit address counter (the PlayChoice-10 cartridge security chip). Own design, written from the behaviour of
MAME's `rp5h01_device` (`src/devices/machine/rp5h01.cpp`, `.h`, BSD-3-Clause, copyright-holder Nicola Salmoria).
`verify/` checks it in lockstep against MAME's own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in
Quartus / on hardware (numbers in `REPORT.md`).

## MAME users

| Driver | Sets | Map |
|---|---|---|
| `nintendo/playch10.cpp` | every pc_* set (one RP5H01 per cart; MAME models slot 0 only) | BIOS Z80 $E000-$FFFF: write D4 TEST, D3 CLOCK, D0 /RESET; read D4 = ~COUNTER OUT, D3 = DATA, other bits 0xE7 |

First user: **Arcade-NintendoVsPC_MiSTer** (PC-10 board, slot `rp5h01_0`).

## Files

| File | |
|---|---|
| `rtl/rp5h01.sv` | the chip (one module) |
| `rtl/rp5h01_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::rp5h01_i_t` / `_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/` | `gen_ref.py` (builds `ref_rp5h01.h` from `verify/mame/`), `ref_selftest.cpp`, `tb_top.sv`, `tb_rp5h01.cpp`, `make_scratch_pkg.py`, `run_full.py`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `rp5h01.cpp` / `.h`, unchanged (md5 f41fb258 / 79d2b82e) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

A core lists `rtl/rp5h01.sv` (and the wrapper if it uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Interface (`rp5h01`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `por` | in | 1 | synchronous device reset (MAME `device_reset`): counter 0, 6-bit mode, remembered CLOCK / RESET low |
| `ce_n` | in | 1 | /CE level: high = every pin ignored, `data` and `counter` read 1 (high impedance) |
| `test` | in | 1 | TEST level: 1 = 7-bit counter mode, 0 = 6-bit |
| `clock` | in | 1 | DATA CLOCK: a 1 -> 0 edge counts |
| `reset` | in | 1 | RESET: a 0 -> 1 edge clears the counter |
| `cs` | in | 1 | CS: high clears the counter (level) |
| `rom_we` / `rom_a` / `rom_d` | in | 1 / 4 / 8 | PROM byte write (the MRA's 16-byte overdump, as MAME stores it) |
| `data` | out | 1 | bit (7 - counter[2:0]) of PROM byte (counter & mode) >> 3, combinational |
| `counter` | out | 1 | counter bit 5 (COUNTER OUT), combinational |

No parameters. The PROM powers up with MAME's unprogrammed pattern (`s_initial_data`); `por` does not clear it.

## Timing contract

* Pins are levels, sampled every `clk`; edges are against the level remembered from the previous enabled clock (MAME
  stores CLOCK / RESET only while enabled, and so does the chip).
* Several pins changing in one clock act in MAME's order: TEST, CLOCK, RESET, CS (a RESET edge or CS in the same clock
  as a CLOCK edge wins: counter 0). The PC-10 BIOS writes TEST, CLOCK and RESET in one store.
* MAME's counter is an `int`; only its low 7 bits are observable (`counter & mode`, bit 5), so the chip keeps 7.
* `por` wins over everything; a PROM write in the same clock still lands.
* MAME's `device_reset` also leaves the chip disabled until the driver calls `enable_w` again (playch10 does so at
  once). /CE is a level pin here, so after `por` the chip is enabled whenever `ce_n` is low.

## Fleet pool types (proposed; not in the master `chip_pool_pkg.sv` yet)

`verify/pool_type_proposal.sv`: `rp5h01_i_t` = {por, ce_n, reset, clock, test, rom_we, rom_a[3:0], rom_d[7:0]},
`rp5h01_o_t` = {data, counter}. CS is left off the bus (no MAME driver drives it); the wrapper ties it low.
`make -C verify lint` lints the wrapper against a scratch copy of the master package with the proposal pasted in.
