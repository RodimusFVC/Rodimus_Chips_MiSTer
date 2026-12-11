# namco_c116

Namco **CUS116** (C116) in SystemVerilog, as used on Namco System 1: CPU interface to the three palette RAMs, the
visibility window (pixels outside it go black) and its registers. Own design, written from the behaviour of MAME's
`namco_c116_device` (`src/mame/namco/namco_c116.cpp`, BSD-3-Clause, Alex W. Jackson) and the System 1 window arithmetic
in `namcos1_state::screen_update` (`namcos1_v.cpp`, Ernesto Corvi); wiring from Namco's SP-315 schematics (CPU p5).
`verify/` checks it in lockstep against MAME's own code. Status: 🟡 sim-verified, not yet in Quartus / on hardware.

Users: Namco System 1 (`Arcade-NamcoSystem1_MiSTer`, pooled in its dispatcher, driven by board `namcos1`). Pool types: master
`chip_pool_pkg` `namco_c116_i_t` / `namco_c116_o_t` (other MAME users: namcos2, namcofl, namconb1 — their window
offsets may differ from System 1's; check before a second core uses it). The palette RAMs are not in the chip: they map
onto three two-port RAM pool blocks (core blocks 3 / 4 / 5: port A = CPU, port B = pixel).

## Files

| File | |
|---|---|
| `rtl/namco_c116.sv` | the chip (one module) |
| `verify/` | `gen_ref.py` (builds `ref_c116.h` from `verify/mame/`), `tb_top.sv`, `tb_c116.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | unmodified MAME files: `namco_c116.cpp/.h`, `namcos1_v.cpp` (`screen_update`), `namcos1.h` |
| `STATUS.md`, `LICENSE` | numbers + resume notes, BSD-3 + upstream attribution |

## Interface

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; synchronous reset (registers cleared) |
| `wr`, `a`, `din` | in | 1, 15, 8 | CPU write strobe (chip selected), offset in the COLCS window (2E0000-2E7FFF), data |
| `dout` | out | 8 | read value: register byte, or `cpu_ram_q_*` of the addressed RAM (valid one clock after a stable address) |
| `cpu_ram_a`, `cpu_ram_d`, `cpu_ram_we[2:0]` | out | 13, 8, 3 | CPU port of the RAMs: address `{a[14:13], a[10:0]}`, data, `{B, G, R}` write enables |
| `cpu_ram_q_r/g/b` | in | 8 | CPU port read data (one clock after the address) |
| `pix_a`, `x`, `y` | in | 13, 9, 9 | palette index from the mixer (C120) and its pixel position in MAME's bitmap coordinates (visible x 73-360, y 16-239) |
| `pix_ram_a` | out | 13 | pixel port address (= `pix_a`) |
| `pix_q_r/g/b` | in | 8 | pixel port read data (one clock after the address) |
| `r`, `g`, `b` | out | 8 | colour, registered: valid two clocks after `pix_a` / `x` / `y`; 0 outside the window |
| `irq_line` | out | 8 | register 5 bits 7-0 (raster IRQ scanline; the IRQ itself is not modelled) |

| Offset `a[12:11]` | |
|---|---|
| 0 / 1 / 2 | R / G / B RAM, address `{a[14:13], a[10:0]}` (four pages of 2048 pens) |
| 3 | registers: reg `a[3:1]`, `a[0]` = 0 bits 15-8, 1 bits 7-0; mirrored every 16 bytes |

Window: shown when `reg0 - 1 <= x <= reg1 - 2` and `reg2 - 0x11 <= y <= reg3 - 0x12` (signed; MAME's offsets).

## Differences from MAME

- MAME applies the window once per `screen_update` (per frame); the chip applies it per pixel, so a register write
  mid-frame (berabohm's iris) takes effect at that pixel, as on the board.
- The raster IRQ (C116 /FIRQ → CUS117 on SP-315) is not modelled; MAME has none on System 1.
- Shadow sprites are not C116's: MAME's shadow table (tilemap pens 0x800-0xFFF → +0x800) is the mixer's (CUS120) job.
