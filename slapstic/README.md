# slapstic

## From the source header

```
 slapstic.sv — Atari Slapstic (137412-101, -103 .. -118) bank-switch / protection chip
 Copyright (C) 2026 Rodimus
 Ported from MAME src/mame/atari/slapstic.cpp (Aaron Giles, BSD-3-Clause); chip tables copied from it
 mechanically (verify/gen_table.py).
```

## Interface

`slapstic #(CHIP)(clk, rst, access, cs, a[13:0], bank[1:0])`, one clock domain, chip-level pins:

| Port | Meaning |
|---|---|
| `a[13:0]` | slapstic A0..A13. 16-bit CPU (68000 / 68010 / T-11): `a = cpu_addr[14:1]`. 8-bit CPU (101: Tetris, Empire Strikes Back): `a = cpu_addr[13:0]`; the 101 has 13 address pins and ignores `a[13]` |
| `cs` | the access is inside the slapstic ROM window (pin /CS low) — the board's decode |
| `access` | one-clk strobe per CPU bus access, **reads and writes, anywhere in the address space** (pin CLK). Out-of-window accesses must be strobed too (`cs = 0`): the alt sequences need them, and any access can break a sequence |
| `bank` | BS1:BS0, registered: changes the clk after the strobe |
| `rst` | synchronous; = MAME `device_reset` (idle, bank 3 on 101-110, bank 0 on 111-118) |

`CHIP` = 101, 103 .. 118 (102 was never found; any other value fails elaboration on a missing module). One module
covers all three MAME logic classes: 101-102 (alt: 2nd access out of range), 103-110 (alt: 1st access anywhere,
bitwise bank twiddling), 111-118 SLAPSTIC-2 (alt: 1st and 3rd anywhere, additive +1 / +2).

**Board wiring rule:** strobe at the END of the access (or latch `bank` for the access), so the access that switches
still reads the old bank, as MAME does (its tap changes the bank after the access).

| Chip | Games (MAME) |
|---|---|
| 101 | Tetris, Empire Strikes Back |
| 103 | Marble Madness |
| 104 | **Gauntlet** |
| 105 | Indiana Jones, Paperboy |
| 106 | **Gauntlet II** |
| 107 | **2-Player Gauntlet**, Peter Packrat, 720°, Xybots |
| 108 | Road Runner, Super Sprint |
| 109 | Championship Sprint, Road Blasters |
| 110 | Road Blasters, APB |
| 111-114 | Pit Fighter (four revisions) |
| 115 / 117 | Race Drivin' DSK / main board (no MAME driver instantiates them) |
| 116 | Hydra, Tournament Cyberball 2072 |
| 118 | Rampart, **Vindicators Part II** |

## Files

| File | md5 |
|---|---|
| `rtl/slapstic.sv` | 4e261959 |

A core lists `rtl/slapstic.sv` in `files.qip`; no `.qip` of its own.

Written 2026-11-17 (new; no earlier copy in any core).

Verification: `verify/` + `REPORT.md`. Verilator lockstep against a C++ transcription of MAME
`atari_slapstic_device` (tables pasted verbatim), 24 board configurations (every MAME driver `set_range` that is
masking-clean, plus 115 / 117 and System 2's header window), every clock: **0 divergences** over 32 M clocks ×
24 instances, every MAME transition of every class taken, every bank committed by every path on every chip;
18 / 18 mutation controls caught. **Not yet compiled in Quartus, not run on hardware.**

**MAME facts found on the way (behaviour kept, both are MAME's):**
1. **117: the additive sequence can never finish.** Its `add3` {3fff, 1a42} is a subset of `addplus1` {3e62, 1a42},
   which `add_set` tests first. The bench asserts this transition stays at 0. Race Drivin' in MAME does not use the
   slapstic device, so the table entry was never exercised — probably a table error. #unverified
2. **atarisy2's `set_range(0100000, 0100777)` (8000-81FF) overlaps the chip's address lines** in MAME's checker, so
   some of MAME's "in range" tests fire for addresses outside 8000-81FF. The board header says the slapstic is mapped
   over 8000-FFFF; the bench runs System 2 with that window. A System 2 board decides its `cs` from the schematic.

## Fleet copies

None yet. First user: Atari Gauntlet (planned).

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holder is credited). See `LICENSE`.
