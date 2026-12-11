# namco_s1_key

The Namco System 1 **key customs** (protection chips) in SystemVerilog, all three types in one module, picked at run time
from the per-game config: type 1 = CUS136 / 143 / 144, type 2 = CUS151-155, type 3 = CUS181-185 / CUS308-311, type 0 =
no key chip. Own design, written from the behaviour of MAME's `namcos1_state::key_type1/2/3_r/_w`
(`src/mame/namco/namcos1_m.cpp`, BSD-3-Clause, Ernesto Corvi). `verify/` checks it in lockstep against MAME's own
handlers, with every game's configuration taken from MAME's own `init_<game>()`. Status: 🟡 sim-verified, not yet in
Quartus / on hardware.

Users: Namco System 1 (`Arcade-NamcoSystem1_MiSTer`, board `namcos1`), mapped at 2F8000-2F9FFF of the virtual space.

## Files

| File | |
|---|---|
| `rtl/namco_s1_key.sv` | the chip (one module) |
| `verify/` | `gen_ref.py` (builds `ref_key.h` from `verify/mame/`), `tb_top.sv`, `tb_key.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | unmodified MAME files: `namcos1_m.cpp` (the handlers + inits), `namcos1.h`, `namcos1.cpp` (GAME list) |
| `STATUS.md`, `LICENSE` | numbers + resume notes, BSD-3 + upstream attribution |

## Interface

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; synchronous reset = MAME `machine_reset` (keys, quotient, remainder, high word cleared) |
| `cfg_type` | in | 2 | 0 none, 1, 2, 3 (stable while running) |
| `cfg_id` | in | 8 | key id (MAME `key_id` & 0xFF) |
| `cfg_reg`, `cfg_rng`, `cfg_swap4_arg`, `cfg_swap4`, `cfg_bottom4`, `cfg_top4` | in | 4 each | type-3 op numbers (0-7), `4'hF` = absent (MAME -1) |
| `rd`, `wr`, `a`, `din` | in | 1, 1, 13, 8 | one-clock access strobes (a read's strobe carries the type-2 side effect), offset, data |
| `dout` | out | 8 | read value, combinational, no side effects |
| `busy` | out | 1 | division running (16 clocks after the write that starts it) |

## Per-game config (from MAME's `init_<game>()`)

| Init (sets) | type | id | reg | rng | arg | swap4 | bottom4 | top4 |
|---|---|---|---|---|---|---|---|---|
| shadowld (shadowld, youkaidk1/2), berabohm (+b), faceoff, quester (+s) | 0 | | | | | | | |
| dspirit (+1, 2) | 1 | 0x36 | | | | | | |
| wldcourt | 1 | 0x35 | | | | | | |
| blazer | 1 | 0x13 | | | | | | |
| puzlclub | 1 | 0x35 | | | | | | |
| pacmania (+o, j) | 2 | 0x12 | | | | | | |
| alice (mmaze, mmaze2) | 2 | 0x25 | | | | | | |
| galaga88 (+a, j) | 2 | 0x31 | | | | | | |
| ws | 2 | 0x07 | | | | | | |
| bakutotu | 2 | 0x22 | | | | | | |
| splatter (+2, j) | 3 | 0xB5 (181) | 3 | 4 | - | - | - | - |
| rompers (+o) | 3 | 0xB6 (182) | 7 | - | - | - | - | - |
| blastoff | 3 | 0xB7 (183) | 0 | 7 | 3 | 5 | - | - |
| ws89 | 3 | 0xB8 (184) | 2 | - | - | - | - | - |
| tankfrce (+j), tankfrc4 | 3 | 0xB9 (185) | 5 | - | 1 | - | 2 | - |
| dangseed | 3 | 0x34 (308) | 6 | - | 5 | - | 0 | 4 |
| pistoldm | 3 | 0x35 (309) | 1 | 2 | 0 | - | 4 | - |
| ws90 | 3 | 0x36 (310) | 4 | - | 7 | - | 3 | - |
| soukobdx (boxyboy, boxyboya) | 3 | 0x37 (311) | 2 | 3 | 0 | - | 4 | - |

(`-` = absent = `4'hF`; `arg` for configs without swap4 / bottom4 / top4 is don't-care.)

## Differences from MAME

- Division takes 16 clocks (`busy`); MAME divides instantly. At 49.152 MHz a 6809 bus cycle is 32 clocks, so a read in
  the next CPU cycle already sees the result.
- Type-3 RNG: MAME returns `machine().rand()`; the real chip's value is unknown (open question). Here: a free-running
  16-bit LFSR's low byte. Used by splatter, blastoff, pistoldm, soukobdx.
