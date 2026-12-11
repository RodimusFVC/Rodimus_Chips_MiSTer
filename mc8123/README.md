# mc8123

NEC **MC-8123** encrypted Z80 (Sega 317-xxxx), as a decrypt-on-read stage in front of the fleet Z80 (`t80sv`). Own
SystemVerilog port of MAME's model (`src/devices/cpu/z80/mc8123.cpp`, BSD-3-Clause, copyright-holders Nicola Salmoria,
David Widel; MAME 0.289, copied unchanged to `verify/mame/`). Status: 🟡 **sim-verified** against MAME's own code
(exhaustive), plus t80sv running encrypted programs through it; **not yet in Quartus / on hardware**. Numbers in
`REPORT.md`, resume notes in `STATUS.md`.

First users: the 6 Sega System 16B sets whose sound Z80 is an MC-8123 (aliensyn7, altbeast4, altbeast2, cencourt,
shinobi4, shinobi3; key region `soundcpu:key`) and the 6 System 1 / 2 sets with an MC-8123 main CPU (blockgal;
tokisens, wbml, wbmljo, dakkochn, ufosensi; key region `maincpu:key`). Both cores use this chip (SegaSystem1-2 since its
standards pass 2026-12-01, replacing jotego's `jtmc8123` + adapter; frames byte-identical on wbml); it takes the MAME
key as it is (no inversion, key byte FF = pass-through built in).

UPLFramebuffer (2026-12-01): the sound Z80 of the 4 MC-8123 sets (ninjakd2, ninjakd2c, rdaction, jt104) (`STAGES = 1`, block RAM key and ROM,
`en = !A15`), replacing its own combinational `UPLFramebuffer_MC8123` (HW-proven): the two decoders are equal on all
131,072 key x byte x opcode / data inputs, and a 1100-frame ninjakd2 sim (attract, coin, start, gameplay) gives
byte-identical audio and frames with either. Quartus 17 + HW in that core 2026-12-01 (user: working).

## What it is

The MC-8123 is a Z80 with an 8 KB battery-backed key RAM. Every byte the CPU reads is decoded on its own from
{address, byte, opcode fetch or not, one key byte}: **no state, no history**, so it is a plain stage between the ROM
store and the Z80's data input.

* **Key byte** = `key[{~M1, A15, A14, A13, A12, A11, A10, A8, A6, A4, A2, A1, A0}]`: opcode fetches use 0x0000-0x0FFF,
  every other read 0x1000-0x1FFF; A9, A7, A5, A3 are not used. The key is the game's 8 KB `key` ROM region.
* **Key byte FF** = that address is not encrypted (the byte passes unchanged). The known keys were made by an LCG and are
  FF above an upper bound (0x1800 or 0x1C00), which exempts the RAM half of the data reads; MAME documents the LCG and
  the seeds in the header of `mc8123.cpp`.
* Otherwise the inverted key byte selects one of 7 decrypt functions (3-bit type, type 0 and 1 share one), one of 4
  bit permutations and 4 parameter bits; data reads flip type bit 0 and parameter bit 0. Every (key byte, opcode / data)
  pair is a permutation of the 256 byte values (checked by `ref_selftest`).

## Files

| File | |
|---|---|
| `rtl/mc8123.sv` | the module (function blocks between `GENERATED` markers, written by `verify/gen_mc8123.py`) |
| `rtl/mc8123_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::mc8123_i_t` / `mc8123_o_t` (**proposed**, below) |
| `verify/gen_mc8123.py` | `--write` / `--check`: C to SystemVerilog translation of MAME's functions into the RTL blocks; `--write-ref` / `--check-ref`: the reference header |
| `verify/mc8123_ref.h` | MAME's `decrypt_type0..3b` / `decrypt_internal` / `decrypt` / `decode`, `generate_key` and the seed table, extracted verbatim behind a shim |
| `verify/mame/` | MAME 0.289 sources, unchanged: `mc8123.cpp/.h`, `segas16b.cpp`, `system1.cpp`, `z80.cpp`, `z80.lst` |
| `verify/ref_selftest.cpp` | reference vs hand-derived values |
| `verify/tb_top.sv`, `verify/tb_mc8123.cpp`, `verify/keys.h` | Verilator lockstep (exhaustive jobs + Z80-like bus traffic) |
| `verify/tb_z80.sv`, `verify/tb_z80.cpp`, `verify/z80_margin.py` | t80sv runs a program from an encrypted ROM through the chip |
| `verify/run_full.py`, `verify/run_mutants.py`, `verify/Makefile` | full run, 31 mutants, targets |
| `verify/pool_type_proposal.sv`, `verify/make_scratch_pkg.py` | the two typedefs for the master `chip_pool_pkg.sv`; scratch copy for lint |
| `REPORT.md`, `STATUS.md`, `LICENSE` | |

Build output goes to `/Work/Projects/verilator_local_files/mc8123/` (`OUT=` moves it).

## Ports

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `en` | in | 1 | 1 = this read is in the encrypted range (board decode, see the hookups), 0 = pass-through with the same latency |
| `m1` | in | 1 | 1 = opcode fetch (the Z80's M1 cycle), 0 = any other memory read (operands, data, tables) |
| `a` | in | 16 | the Z80 address (the address the CPU sees, also for banked ROM; not the ROM offset) |
| `key_a` | out | 13 | byte address into the 8 KB key region, **combinational** from `a` and `m1` |
| `key_d` | in | 8 | the key byte at `key_a` |
| `din` | in | 8 | the encrypted byte from the ROM store |
| `vin` | in | 1 | `din`, `key_d`, `en`, `m1` belong to the access in this clock. Tie to 1 with block RAM ports |
| `dout` | out | 8 | decrypted byte, `STAGES` clocks after the `vin` clock; changes only after a `vin` clock, held otherwise |
| `vout` | out | 1 | `vin` delayed by `STAGES` clocks |

Parameter `STAGES` = 1 (default) or 2. No reset (stateless; `dout` / `vout` power up 0). 0 M10K: the key stays in the
core's ROM store.

## Timing contract

```
clock t       : a, m1 on the ports           -> key_a = {~m1, a[15:10], a[8], a[6], a[4], a[2], a[1], a[0]}
                the caller reads the ROM byte at a and the key byte at key_a
clock u >= t+1: din = ROM byte, key_d = key byte, en, m1 for this access, vin = 1
clock u+STAGES: dout = decrypted byte (din if en = 0), vout = 1; dout stays until the next vin
```

* **Block RAM ports (one clock, both)**: tie `vin = 1`, give `din` / `key_d` straight from the two block RAMs. `dout`
  is the decode of the inputs `STAGES` clocks earlier, i.e. valid `1 + STAGES` clocks after the address. The Z80 holds
  its address for the cycle, so `dout` is stable from then on.
* **Slow ports (SDRAM, DDR3, any latency)**: issue both reads in the same clock (`key_a` of that clock), hold or
  register whichever byte comes first, and give `vin = 1` in the clock both are on the ports; then wait for `vout`
  (hold the Z80 clock enable, as 16B does for its bank window). Only the `vin` clock's `din` / `key_d` / `en` / `m1`
  matter; afterwards the ports may carry anything and `dout` holds.
* **`STAGES = 1`**: block RAM output, decode and output register in one clock. **`STAGES = 2`**: the four inputs and
  `vin` are registered first (cuts the block RAM clock-to-out from the decode path), latency 2.
* **Z80 clock-enable margin, measured with t80sv** (`make z80margin`; the smallest CPU clock-enable period in fabric
  clocks that still gives the identical trace):

  | Hookup | STAGES 1 | STAGES 2 |
  |---|---|---|
  | block RAMs fed from the CPU's live address bus and `M1_n` (like 16B `rom0`) | 2 | 2 |
  | address and M1 latched at the start of each read (MREQ and RD low) | 3 | 4 |
  | slow ports, CPU clock enable held until `vout` | 2 | 2 |

  16B runs its Z80 at 5 MHz on a 50.35 MHz clock (about 10 fabric clocks per enable), System 1 / 2 at 4 MHz: wide margin.

### What `m1` must be

`m1 = !M1_n` of the memory read (`MREQ_n = 0`, `RD_n = 0`, `RFSH_n = 1`). With t80sv this is exactly MAME's split between
`opcode_read()` (opcodes space, the opcode key half) and `arg_read()` / `data_read()` (program space, the data half):
the prefix bytes CB / DD / ED / FD and the opcode after them are M1 fetches, immediates and displacements are not, and
the fourth byte of `DD CB d op` / `FD CB d op` is a plain read (MAME: `@arg` in `z80.lst`); a repeating `LDIR` / `CPIR`
fetches `ED xx` again with M1. Checked in `tb_z80` (the CPU's M1 on every read decides which half each ROM byte is
encrypted with, and the program runs identically). Both the live `!M1_n` and a value latched at the start of the read
work with t80sv (table above). Not through the chip: refresh cycles, I/O reads, and the interrupt acknowledge
(`M1_n` + `IORQ_n`; MAME does not decrypt IM0 / IM2 vectors).

## What goes through it (MAME's `decode()` ranges)

MAME decrypts only the ROM it passes to `decode(rom, opcodes, length)`; RAM, I/O and undecoded ROM are read raw. `en` must
reproduce that per board (the bench checks these exact `en` rules against MAME's `decode()` output):

| Board / sets | MAME | `en` | Raw (around the chip or `en = 0`) |
|---|---|---|---|
| System 16B sound Z80: aliensyn7, altbeast4, altbeast2, cencourt, shinobi4, shinobi3 (`system16b_mc8123`, `decode(soundcpu, .., 0x8000)`) | 0000-7FFF opcodes + data decrypted | `!A15` | 8000-DFFF sound bank (DDR3 window), E800 latch, F800-FFFF RAM |
| System 1: blockgal (`init_blockgal`, `decode(maincpu, .., 0x8000)`) | 0000-7FFF | `!A15` | 8000-BFFF (bank1 = region + 0x8000, not decoded), C000-DFFF RAM (opcodes from RAM raw), E000+ I/O |
| System 2: tokisens, wbml, wbmljo, dakkochn, ufosensi (`init_wbml`, `decode(maincpu, .., region size)`) | 0000-7FFF and every 16 KB bank at 8000-BFFF, decrypted as CPU address `0x8000 + (offset & 0x3FFF)` | `A < 0xC000` | C000-DFFF RAM (opcodes from RAM raw), E000+ |

MAME details a board may want to copy (not the chip's business): on 16B the opcode map has nothing above DFFF
(`unmap_value_high`), so an M1 fetch from F800-FFFF reads FF in MAME; System 1 / 2 execute RAM at C000-DFFF raw.

## Hookups

### Sega System 16B (SegaSystem16 core, board 2): the six MC-8123 sound CPUs

The core already loads `soundcpu:key` into ROM block **`rom2`** (8 KB at index-0 0x12A000, the block shared with
`maincpu:key` and the i8751 program; none of the six sets has either) and the program into **`rom0`** (0000-7FFF, one
clock). `game_cfg[11]` = MC-8123 set (today the Z80 is held in reset on these sets).

```systemverilog
// dispatcher (one stage; key = rom2, program = rom0, both one clock)
mc8123 #(.STAGES(1)) mc8123_0 (
    .clk(clk), .en(!za[15]), .m1(!z80_0_o.m1_n), .a(za),            // za = z80_0_o.a (live, as rom0_a is fed)
    .key_a(mc8123_0_key_a), .key_d(rom2_d), .din(rom0_d), .vin(1'b1),
    .dout(mc8123_0_dout), .vout());
assign rom2_a = rom2_mcu ? {1'b0, mcs51_0_pmem_a} : mc8123_set ? mc8123_0_key_a : sega68k_decrypt_0_key_a;
```

* `s16b_sound.sv` registers the rom0 byte once (`z_di <= rom0_d`): with `STAGES = 1` `mc8123_0_dout` has exactly that
  timing (valid 2 clocks after the address), so on MC-8123 sets the Z80 takes `mc8123_0_dout` wherever it takes `z_di`
  for a ROM read; nothing else in the board changes. The bank window (8000-DFFF, DDR3) and RAM stay raw.
* `sega68k_decrypt` still fetches key[0..3] over `rom2` after a reset whatever its mode; on MC-8123 sets its mode is 0
  (the 68000 is not encrypted), so the bytes it gets do not matter.
* Remove the "Z80 held in reset" on `game_cfg[11]`; the MRA already loads the key.

### Sega System 1 / 2 (SegaSystem1-2 core)

Same stage in front of the main Z80, key = the set's `maincpu:key` (8 KB, one-clock store), `din` = the program ROM byte
of the address the CPU sees. `en = !A15` for blockgal, `en = (A < 0xC000)` for the five System 2 sets: the banked window
8000-BFFF uses the **CPU address** (MAME decodes each bank as `0x8000 + (offset & 0x3FFF)`), so the bank register does
not enter the chip. If the banked ROM comes from SDRAM, use the slow-port contract for those reads (`vin` when both the
ROM byte and the key byte are there, CPU clock enable held until `vout`). Replaces `jtmc8123` and its adapter (key
inversion and the FF check are not needed).

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (paste into `chip_pool_pkg`; `rtl/mc8123_fleet.sv` is linted against a scratch copy of the
master package with it appended, at both `STAGES`):

```systemverilog
// NEC MC-8123 encrypted Z80, decrypt on read (rtl/rodimus/mc8123, ours; STAGES = latency, instance parameter).
// en = this read is in the encrypted range (board decode: 16B sound 0000-7FFF, System 1 Block Gal 0000-7FFF,
// System 2 0000-BFFF with the banked CPU address), 0 = pass-through; m1 = opcode fetch (Z80 M1); a = Z80 address.
// key_a (combinational from a / m1) = byte address into the game's 8 KB key region (soundcpu:key / maincpu:key);
// din / key_d = the ROM byte and the key byte, both valid in the clock vin = 1 (block RAM ports: tie vin = 1).
// dout = decrypted byte STAGES clocks after the vin clock, held until the next one; vout = vin delayed by STAGES
typedef struct packed {
    logic        en;
    logic        m1;
    logic [15:0] a;
    logic  [7:0] din;
    logic  [7:0] key_d;
    logic        vin;
} mc8123_i_t;
typedef struct packed {
    logic [12:0] key_a;
    logic  [7:0] dout;
    logic        vout;
} mc8123_o_t;
```

Wrapper: `mc8123_fleet #(.STAGES(n)) (.clk, .i(mc8123_i_t), .o(mc8123_o_t))`, fields assigned one by one.

## Verification

`make -C verify` = `gencheck selftest lint quick`; `make -C verify full`, `z80`, `z80margin`, `mutants`. Summary
(`REPORT.md` has the numbers): the reference is MAME's code extracted mechanically; every key byte x every byte x
opcode / data, every address x opcode / data for `key_a`, and every address x every byte x opcode / data for 15 keys
(7 synthetic, 8 built with MAME's LCG from its seed table) at both latencies: about 1.02 G compared outputs per latency,
0 mismatches; Z80-like bus traffic on the three board maps with block RAM and slow ports; t80sv runs an encrypted
program identically; 31 / 31 mutants caught; lint clean, `fwdref.py` silent.

## Quartus notes

Plain SystemVerilog: functions with blocking `if` / XOR / bit-select chains (a literal translation of MAME's), one
`generate if`. Not compiled yet. Expected: 0 M10K, 9 flops (`STAGES = 2`: 28), and the decode as LUT logic
(seven 14-input decrypt functions in parallel and an 8-way select; a rough estimate is 150 to 250 ALMs, to be measured).
If `STAGES = 1` misses timing on the core clock, use `STAGES = 2` (the block RAM clock-to-out leaves the path).

## License

BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
