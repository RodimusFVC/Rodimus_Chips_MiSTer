# m72audio

Irem M72-family sample counter: the sound CPU loads a sample address, reads the ROM byte at it and writes it to the
8-bit DAC, which advances the address (MAME `IREM_M72_AUDIO`). Own design from the behaviour of MAME's
`irem/m72_a.cpp` (Nicola Salmoria, BSD-3-Clause).

## MAME users

irem m72 (m72 / m81 / m82 / m84 / m85 boards), m90, m78, m80, vigilant. Fleet users: IremM75 (slot `m72audio_0`:
vigilant mode 0, m80 mode 1), IremM78 (slot `m72audio_0`, mode 1; bj92 sample ROMs not dumped), IremM72 (planned: all four modes, `start` for the MCU stand-ins, DDR3 sample ROM).

## Files

| File | |
|---|---|
| `rtl/m72audio.sv` | the chip (one module, `AW` address bits, fleet 24) |
| `rtl/m72audio_fleet.sv` | wrapper on `chip_pool_pkg::m72audio_i_t` / `_o_t` (master since 2026-12-10) |
| `verify/` | `gen_ref.py` (builds `ref_m72audio.h` from `verify/mame/`), `tb_m72audio.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `m72_a.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`m72audio`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; synchronous power-on clear (address, DAC) |
| `mode` | in | 2 | address port wiring: 0 vigilant `{hi, lo}`, 1 shisen `<< 2`, 2 rtype2 `<< 5`, 3 poundfor `<< 4` |
| `addr_wr`, `offs` | in | 1, 2 | one-clock strobe; offs 1 = high byte, any other = low byte (poundfor: offs 2-3 ignored) |
| `start_wr`, `start` | in | 1, AW | one-clock strobe: address = start (`set_sample_start`) |
| `data_wr`, `din` | in | 1, 8 | one-clock strobe: `sample_w` (DAC = din, address + 1); din is also the address port data |
| `rom_a` | out | AW | sample address (the board masks it to its ROM; MAME mirrors the region) |
| `rom_d`, `rom_ok` | in | 8, 1 | ROM byte and "rom_d is the byte at rom_a" (BRAM: tie 1 with a one-clock read; DDR3: byte port / cached row client) |
| `dout`, `ready` | out | 8, 1 | `sample_r` data = rom_d, ready = rom_ok: hold the CPU read (WAIT) until ready |
| `dac`, `dac_wr`, `sample` | out | 8, 1, 16 | DAC input (unsigned), pulse after a write, signed 16-bit (`dac ^ 0x80` << 8) |

The byte write keeps the other byte of the shifted address and drops everything above the 16-bit field, exactly as
MAME's `(addr >> s) & 0x00FF / 0xFF00` does. MAME keeps 32 address bits; `AW` = 24 covers every Irem sample ROM.
