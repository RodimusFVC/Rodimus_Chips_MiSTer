# sega_315_5195

Sega **315-5195** memory mapper (PGA135) in SystemVerilog: decodes the 68000 address space into eight programmable
regions, holds the 68000 interrupt and reset requests, carries the sound-CPU latch (`pbf`) and runs a one-word bus
transfer engine. Plus `sega_315_5195_s16b`, the System 16B board's half of the decode (which region holds what, where an
access goes). Own design, written from the behaviour of MAME's `sega_315_5195_mapper_device` (`src/mame/sega/315_5195.cpp`,
BSD-3-Clause, copyright-holder Aaron Giles) and the 16B `memory_mapper()` callback (`segas16b.cpp`). `verify/` checks both in
lockstep against MAME's own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in Quartus / on hardware
(numbers in `REPORT.md`).

Users in MAME: System 16B (`segas16b.cpp`), System 18 (`segas18.cpp`), OutRun (`segaorun.cpp`). X-board / Y-board have no mapper.

## Files

| File | |
|---|---|
| `rtl/sega_315_5195.sv` | the mapper (one module, board independent) |
| `rtl/sega_315_5195_s16b.sv` | System 16B routing: `claim` for the mapper's decode, target + word address for a region access (combinational) |
| `rtl/sega_315_5195_fleet.sv` | mapper wrapper on the fleet pool types `chip_pool_pkg::sega_315_5195_i_t` / `_o_t` (in the master package) |
| `verify/` | `gen_ref.py` (builds `ref_5195.h` from `verify/mame/`), `ref_board.h` (bench board), `ref_selftest.cpp`, `tb_top.sv` (mapper + 16B helper), `tb_5195.cpp`, `run_full.py`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME files used: `315_5195.cpp/.h`, `segas16b.cpp/.h`, `segas18.cpp`, `segaorun.cpp` (users), `fd1089.*`, `fd1094.*` (decryption interplay), `emumem.cpp`, `emumem_heu.cpp` (install / 8-bit unit semantics), `diexec.cpp` (HOLD_LINE), `m68000.h` (byte lanes) |
| `MCU_MODE.md` | how the Golden Axe lockup was traced to the real chip's MCU mode and fixed (case study, HW-confirmed 2026-12-01) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`sega_315_5195`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; synchronous device reset (see timing) |
| `cpu_req` | in | 1 | a 68000 access is pending (level, held with the fields until `cpu_ack`) |
| `cpu_a` | in | 23 | A23-A1 |
| `cpu_rw` | in | 1 | 1 = read |
| `cpu_be` | in | 2 | `{UDS, LDS}` (active high) |
| `cpu_din` | in | 16 | write data (byte writes: the 68000 drives the byte on both lanes) |
| `cpu_ack` | out | 1 | one clock: access done; `cpu_dout` valid in this clock |
| `cpu_dout` | out | 16 | read data |
| `mcu_req`, `mcu_a[4:0]`, `mcu_rw`, `mcu_din[7:0]` | in | | 8-bit register port (16B: i8751 MOVX `00-1F`), same handshake |
| `mcu_ack`, `mcu_dout[7:0]` | out | | |
| `dec_a[23:1]`, `dec_rw` | out | | the access being decoded (the CPU's, or the transfer's) |
| `rsize` | out | 16 | region n size code at `[2n+1:2n]` |
| `claim` | in | 8 | **from the board, combinational**: region n maps an access at `dec_a` for `dec_rw` |
| `acc_req` | out | 1 | region access for the board (level until `acc_ack`) |
| `acc_dma` | out | 1 | the access is the mapper's own transfer |
| `acc_rgn` | out | 3 | winning region |
| `acc_a[23:1]` | out | | full address |
| `acc_off[20:1]` | out | | offset inside the region (address bits below its size) |
| `acc_size` | out | 2 | size code of the winning region |
| `acc_rw`, `acc_be`, `acc_dout[15:0]` | out | | direction, byte enables (`11` for a transfer), write data |
| `acc_ack` | in | 1 | one clock: the board did the access; read data on `acc_din` in this clock |
| `acc_din` | in | 16 | |
| `obus` | in | 8 | open-bus byte: D7-D0 of the word the 68000 last saw on its bus (see "What the bus cannot give") |
| `snd_rd` | in | 1 | one clock: the sound CPU reads the latch (`snd_dout`); clears `pbf` |
| `snd_wr`, `snd_din[7:0]` | in | | one clock: the sound CPU writes a byte back; raises `mcu_int` |
| `snd_dout` | out | 8 | byte for the sound CPU |
| `pbf` | out | 1 | byte waiting for the sound CPU (level) |
| `mcu_int` | out | 1 | byte from the sound CPU waiting (level; cleared by a read of register 03) |
| `ipl` | out | 3 | held 68000 interrupt level, 0 = none |
| `irq_set` | out | 1 | one clock after a register-04 write that set a level |
| `iack`, `iack_lvl[2:0]` | in | | one clock: the 68000 acknowledges an interrupt of this level |
| `cpu_rst` | out | 1 | hold the 68000 in reset (register 02 bits 1-0 = 11) |

## Registers

Offset = A5:A1 of a CPU access that no region wins (the registers repeat every 32 words over all unmapped space), or
the MCU port address. Only D7-D0 connect: a CPU word read returns `{FF, byte}`; a read with only UDS returns `FF00`
and touches nothing; a write with LDS low does nothing.

| Offset | Write | Read |
|---|---|---|
| 00 / 01 | data latch high / low | the latch |
| 02 | bits 1-0 = 11: `cpu_rst` | `00` while bits 1-0 = 11, else `0F` |
| 03 | byte for the sound CPU (`snd_dout`), raises `pbf` | byte from the sound CPU; clears `mcu_int` |
| 04 | 68000 interrupt: level `~D2-D0` held until the 68000 acknowledges that level (D2-D0 = 7: no change; 0 = level 7) | open bus |
| 05 | `01`: transfer write of `{00, 01}` to `{0A, 0B, 0C} << 1`; `02`: transfer read of `{07, 08, 09} << 1` into 00 / 01. The address bit above A23 (bit 7 of 07 / 0A) is dropped | open bus |
| 07-09, 0A-0C | transfer read / write address | open bus |
| 10 + 2n | region n size: bits 1-0 (0 = 64 KB, 1 = 128 KB, 2 = 512 KB, 3 = 2 MB) | open bus |
| 11 + 2n | region n base A23-A16 (bits inside the size are ignored) | open bus |
| 06, 0D-0F | (stored by MAME, never used) | open bus |

Open bus = `obus` on the CPU port and for transfer reads, `FF` on the MCU port.
A transfer runs over the same decode as a CPU access: to a region (board access with `acc_dma` = 1) or back into the
registers (a transfer write to register 05 with D7-D0 = `02` starts a transfer read; with `01` MAME recurses forever, and
so does the chip).

## Decode, and the board's claim

Region n covers an address when the address bits above its size equal its base. MAME builds the map by installing, for
n = 7 down to 0, whatever the board's callback maps in region n, over a background of the mapper's own registers; a
later install wins. So for every address and direction the **lowest-numbered region that maps it** wins, and an address
no region maps reaches the registers. "Maps it" is the board's business and differs by direction: on 16B a ROM region
maps reads only where ROM exists but swallows every write in its window; the 5704 tile-bank region maps writes only;
the Korean board's region 2 maps nothing. The chip therefore asks the board: `claim[n]` = region n maps (`dec_a`, `dec_rw`),
computed combinationally from `dec_a`, `dec_rw` and `rsize` (the offset is `dec_a` below the size). The chip ANDs it with its
own window decode and takes the lowest. `sega_315_5195_s16b` is that function for System 16B (verified with the chip);
System 18 / OutRun need their own (OutRun's region 1 has holes: `0x0A0000-0x0FFFFF` of a 2 MB window maps nothing).

## Timing contract

* All synchronous to `clk`. `cpu_req` / `mcu_req` are levels held with their fields until the one-clock ack and dropped
  in the clock after it.
* **Region access (CPU)**: passes straight through in the same clock, `acc_req` = `cpu_req`, `cpu_ack` = `acc_ack`,
  `cpu_dout` = `acc_din`: the chip adds no latency; the board's own wait states are the only ones. The combinational path
  is `cpu_a` -> window compare -> board `claim` -> priority -> `acc_rgn` / `acc_off` -> board memory address.
* **Register access (CPU or MCU)**: runs on the engine: the op happens in the first clock the engine is free, the ack
  comes in the next clock (`cpu_dout` = `{FF, byte}` / `FF00`, `mcu_dout` = byte). The CPU wins when both wait; an MCU
  request is taken in a clock without `cpu_req`, so a CPU access is never split.
* **Transfer** (register 05 = `01` / `02`, from either port or from a transfer): the engine's next steps use `dec_a` /
  `acc_*` with `acc_dma` = 1 (a region access waits for `acc_ack`; a register step takes one clock); the requester's ack
  comes one clock after the last step. A CPU request waits meanwhile (the 68000 just sees a longer DTACK).
* `acc_req` is a level until the board's one-clock `acc_ack`; the board serves each `acc_req` exactly once (at its ack).
* **One clock, several events**: `snd_rd` and `iack` first, then the engine's register op, then `snd_wr`: a set in the
  same clock as a clear wins (`pbf`, `mcu_int`, a register-04 write vs an acknowledge). A transfer's own steps come in
  later clocks, so a `snd_wr` in the clock of the register-05 write that starts it acts before the transfer.
* `rst` = device reset: registers, latches, `pbf`, `mcu_int` to 0, engine idle. It does **not** clear a held interrupt
  (`ipl`): in MAME that is the 68000's input-line state, which a reset leaves alone; power-up clears it. Assert `rst`
  only between accesses (an access cut by `rst` is dropped without an ack).

### MAME behaviours reproduced (checked by the bench)

| | |
|---|---|
| priority | lowest region index wins, per direction, per address (install order 7 .. 0) |
| windows | base bits inside the size ignored; a 2 MB region can cover `0xE00000-0xFFFFFF` etc. |
| registers everywhere | every address no region wins reaches the registers (offset = A5:A1, any page) |
| 8-bit unit | registers on D7-D0 only; UDS-only read = `FF00` without side effects; word reads `{FF, byte}` (the map's `unmap_value_high`) |
| open bus | unused offsets read the open-bus byte (16-bit ports), `FF` (8-bit MCU port) |
| status (02) | `00` when bits 1-0 = 11, else `0F` |
| interrupt (04) | `HOLD_LINE` of level `~D2-D0` until that level is acknowledged; every write sets one level (MAME also clears the other seven lines: `irq_set`); `xxxxx111` ignored |
| reset line (02) | follows bits 1-0 = 11 |
| transfers | write `{00, 01}` / read into 00 / 01; addresses `(r << 17) \| (r << 9) \| (r << 1)` masked to 24 bits; through the full decode, registers included (open bus, 03 side effect, nesting) |
| sound latch | `pbf` set by a 03 write, cleared by `pread`; `mcu_int` set by `pwrite`, cleared by a 03 read; reset clears both and both bytes |
| reset | registers 0 -> all regions 64 KB at base 0 (region 0 wins `0x000000-0x00FFFF`) |

### Real-chip behaviour MAME lacks: MCU mode (2026-12-01)

Source: die trace of the real 315-5195 by Furrtek / Sean Gonsalves (2022; schematic + notes in the SegaSystem16 core's
`Useful Information/schematics/315-5195/`, page 13 "ADDRESS DECODING", cell K20; that corner is marked "broken area
guesses" on the die, but the notes say the same in words). The first MCU port write sets MCU mode until reset; from then
on only the MCU writes the registers. A CPU write that reaches the register space is acknowledged and ignored
(`op_wr` gated by `op_cpu && mcu_mode`; that also blocks a CPU-started transfer). Reads are unchanged.
**Why it matters:** goldnaxe's i8751 moves the sprite region every 256 frames while the 68000 is still copying sprites
through the old base (it reads the base once per frame); those stale writes land in the register space. MAME accepts
them and rewrites the memory map, so MAME freezes the 68000 for 2 ms after every i8751 P1 write (`spin_68k_w`,
"probably a hack"); the real chip ignores them. With MCU mode no freeze is needed. Bench: `ref_board.h` models the
rule on top of MAME's mapper (`mcu_lock`, on for the RTL bench, off for `ref_selftest` which checks MAME itself);
mutants `no_mcu_mode` / `mcu_mode_never_set`. Full story, timeline and dead ends: `MCU_MODE.md`. Confirmed on hardware
(SegaSystem16 core, goldnaxe) 2026-12-01.

Other die-trace facts that confirm the design (no RTL change): the chip takes the bus per transfer only (BR from the
transfer trigger, released once it owns the bus; BGACK held until the operation ends, unless register 06 D2 =
continuous auto-increment mode, which the 16B games tested don't use); register 04 D3 = autovector the interrupt
acknowledge (VPA) and keeps the /CS outputs off during it.

Not reproduced (MAME artefacts outside the chip): MAME's `synchronize()` delays the latch write to the end of the writing
CPU's slice (immediate here; nothing can read it in between); `configure_explicit()` (bootleg hard-wired maps) = 16 writes
to registers 10-1F through the MCU port; `decryption_changed()` is declared in `315_5195.h` but never defined.

## What the bus cannot give: the open-bus word

MAME's `open_bus_r()` returns the word **at the 68000's current PC** read through the (encrypted) program space
(`m_space->read_word(m_cpu->pc())`), i.e. MAME's view of the prefetch; Cotton depends on it (`btst #0,$7038f7`). The pool
68000 bus (`m68k_o_t`) carries no PC, so the chip takes the byte as an input, `obus`, and the board supplies it. Options
for the board: latch D7-D0 of the last word the 68000 read on its bus (what real hardware does; equals MAME whenever the
last bus word is the word at MAME's `pc()`), or have `m68ksv` export its prefetch address. MAME's own corner cases (the
PC itself in unmapped space: the fetch reads the registers again; register 03 there would clear `mcu_int`) are not
modelled. The board's own handlers that return open bus in MAME (16B: `standard_io_r` unused offsets,
`rom_5797_bank_math_r` unused range) need the same word.

## FD1089 / FD1094 interplay (read from MAME)

* MAME's mapper keeps a decrypted copy per ROM region (`decrypt_bank`): it re-decrypts when a ROM region moves and, for
  the FD1094, re-points it on every state change. That is MAME's caching of decrypt-on-read; nothing for the chip to do.
* The key address is the **68000 address** the ROM is mapped at, not the ROM offset: FD1094 `decrypt_one((baseaddr +
  offset) / 2, ...)`, FD1089 `decrypt_one(baseaddr + offset, ...)` with `baseaddr = info.start`. So the fleet's
  decrypt-on-read stage (`sega68k_decrypt`, keyed by the CPU bus address) needs no mapper output. Differences that remain
  (MAME artefacts): (1) mirrors inside a region are decrypted with the first copy's address in MAME; the FD1089 table
  uses A16-A23 (`addr & 0xff0000`), so code run from a mirror copy decrypts differently in MAME than on a real chip;
  the FD1094 key uses only A1-A13 plus the "address < 8" vector rule, so only a mirror of the first 8 bytes differs;
  (2) FD1089 data decryption: MAME overwrites the shared ROM image with data decrypted for the last region set up, so
  ROM bytes visible through two regions at different bases read the same in MAME but differently on the real chip;
  (3) MAME installs decrypted opcodes only for ROM regions and never removes them (`m_decrypted_space` is not
  unmapped on a remap); 16B's opcode map is `0x000000-0x0FFFFF` = the whole ROM decrypted as if mapped at 0, so code executed from RAM
  under an FD1094 reads decrypted ROM in MAME, not RAM.
* Register 02 = 11 resets the 68000; in MAME the FD1094 is the CPU device, so its state machine resets too: the board
  must drive the decrypt stage's reset from `cpu_rst` as well as the 68000's.

## System 16B hookup (`segas16b.cpp`)

| Mapper | Connect |
|---|---|
| `cpu_*` | the 68000 bus (`m68k_o_t`): one request per bus cycle (not IACK cycles), `cpu_be` = `{~uds_n, ~lds_n}`; DTACK from `cpu_ack` (hold it until AS rises); `cpu_dout` -> `m68k_i_t.d` |
| `dec_a` / `dec_rw` / `rsize` / `claim`, `acc_*` | `sega_315_5195_s16b` (`dec_a[18:1]`, `rsize[5:0]`, `acc_off[18:1]`; `romboard`, `rom_64k` = program ROM size / 64 KB, `wram_256k` per game) gives `claim` and, per access, `tgt` + `tgt_a`: 1 I/O (16 KB), 2 palette, 3 tile RAM, 4 text RAM, 5 sprite RAM, 6 work RAM, 7 program ROM (ROM word address), 8 5704 tile bank (write), 9 5797 second compare chip, 10 5797 math (multiplier at word offsets `0x000-0x7FF`, compare chip 1 at `0x800-0xFFF`, tile bank at `0x1000-0x17FF`, open bus above; `offset &= 0x1FFF`), 11 Korean YM2413 (write, `data >> 8`), 0 = write swallowed. The board serves `acc_req` from its memories / chips and pulses `acc_ack` |
| `obus` | the open-bus byte (see above) |
| `ipl` | 68000 IPL, merged with the VBLANK interrupt: non-MCU sets get IRQ4 at VBLANK as a held level (`irq4_line_hold`), MCU sets get no VBLANK IRQ (the i8751 raises interrupts through register 04). On `irq_set` MAME clears every other line, so clear the board's held VBLANK request then. `iack` / `iack_lvl` from the 68000's IACK cycle (FC = 7, A3-A1); the board also clears its VBLANK hold on a level-4 acknowledge |
| `cpu_rst` | 68000 `reset_n` **and** the decrypt stage's reset (FD1094 state); on release the 68000 refetches its vectors through the current mapping |
| `snd_dout` / `pbf` / `snd_rd` | sound Z80: `pbf` = INT (level, cleared by the read); the Z80 reads the latch at memory `0xE800` and I/O `0xC0-0xFF` (`0xC0` mirror `0x3F`): one `snd_rd` per Z80 read |
| `snd_wr` / `snd_din` / `mcu_int` | not wired on 16B (System 18: Z80 I/O write `0xC0`, `mcu_int` -> i8751 INT1) |
| `mcu_*` | i8751 sets (`system16b_i8751`): MOVX `00-1F` (`global_mask(0xff)`, so the board decodes `x_a[7:0] < 0x20`) -> `mcu_req` / `mcu_a` / `mcu_rw` / `mcu_din`, `x_ack` = `mcu_ack`, `x_di` = `mcu_dout`; MOVX `20-FF` reads `FF`. The MCU's INT0 = VBLANK (level). Non-MCU sets tie `mcu_req` = 0 |
| `rst` | board reset |

Boot: after reset every region is 64 KB at base 0 and region 0 (ROM 0) wins `0x000000-0x00FFFF`, so the 68000 fetches its
vectors from ROM and programs registers 10-1F from code (at any address above `0x00FFFF`, typically `0xFE00xx`, as byte
writes). The register values come from each game's ROM (not in MAME); the bench uses the layout MAME's hard-wired
bootleg map shows (`system16b_bootleg_map`) and OutRun's explicit image (`init_outrunb`).

## Fleet pool types (in the master `chip_pool_pkg.sv` since 2026-11-27)

`rtl/sega_315_5195_fleet.sv` is linted against the master package (`make lint`). The board computes `i.claim` from `o.dec_a` / `o.dec_rw` / `o.rsize` in the same clock and `o.cpu_ack` follows
`i.acc_ack` in the same clock on a pass-through, so a dispatcher that wires these structs whole has a struct-level
`o -> i -> o` path (no real combinational loop); if Verilator reports UNOPTFLAT there, wire `claim` / `acc_ack` as separate
signals or mark the struct `split_var`.

```systemverilog
// Sega 315-5195 memory mapper (rtl/rodimus/sega_315_5195, ours). rst = device reset (registers, latches, pbf, mcu_int to 0;
// a held interrupt stays: it is the 68000's input state). cpu_* = one 68000 access: cpu_req level, held with
// cpu_a / cpu_rw (1 = read) / cpu_be ({UDS, LDS}) / cpu_din until the one-clock cpu_ack (cpu_dout valid then), dropped
// the clock after; mcu_* = the 8-bit register port (16B i8751 MOVX 00-1F), same handshake. claim = the board's answer
// to o.dec_a / o.dec_rw / o.rsize, combinational (region n maps this access); acc_ack / acc_din = the board's one-clock
// answer to o.acc_req; obus = open-bus byte for register reads of unused offsets. snd_rd / snd_wr = sound-CPU latch
// read / write strobes (snd_din); iack = one-clock 68000 interrupt acknowledge of level iack_lvl.
// Out: a claimed CPU access passes straight through (acc_req = cpu_req, cpu_ack = acc_ack in the same clock); acc_* =
// region access for the board (acc_rgn, acc_off = offset inside the region of size acc_size, acc_dma = the mapper's own
// transfer); snd_dout / pbf = byte and flag for the sound CPU; mcu_int = byte from the sound CPU waiting; ipl = held
// 68000 interrupt level (0 none); irq_set = one clock after a level was written; cpu_rst = hold the 68000 in reset
typedef struct packed {
    logic        rst;
    logic        cpu_req;
    logic [23:1] cpu_a;
    logic        cpu_rw;
    logic  [1:0] cpu_be;
    logic [15:0] cpu_din;
    logic        mcu_req;
    logic  [4:0] mcu_a;
    logic        mcu_rw;
    logic  [7:0] mcu_din;
    logic  [7:0] claim;
    logic        acc_ack;
    logic [15:0] acc_din;
    logic  [7:0] obus;
    logic        snd_rd;
    logic        snd_wr;
    logic  [7:0] snd_din;
    logic        iack;
    logic  [2:0] iack_lvl;
} sega_315_5195_i_t;
typedef struct packed {
    logic        cpu_ack;
    logic [15:0] cpu_dout;
    logic        mcu_ack;
    logic  [7:0] mcu_dout;
    logic [23:1] dec_a;
    logic        dec_rw;
    logic [15:0] rsize;
    logic        acc_req;
    logic        acc_dma;
    logic  [2:0] acc_rgn;
    logic [23:1] acc_a;
    logic [20:1] acc_off;
    logic  [1:0] acc_size;
    logic        acc_rw;
    logic  [1:0] acc_be;
    logic [15:0] acc_dout;
    logic  [7:0] snd_dout;
    logic        pbf;
    logic        mcu_int;
    logic  [2:0] ipl;
    logic        irq_set;
    logic        cpu_rst;
} sega_315_5195_o_t;
```

`sega_315_5195_s16b` is board logic (instanced by the 16B board next to the pooled mapper), so it has no pool type.

## Verification

Reference = MAME's own code compiled standalone: `verify/gen_ref.py` cuts the class out of `315_5195.h`, all 22 member
functions of the mapper and its `decrypt_bank` out of `315_5195.cpp`, and the ROM board enum, `memory_mapper()`,
`init_generic()` and its five one-line variants out of `segas16b.h` / `.cpp`, verbatim. The shim models MAME's address space
(installs in order per direction, `address & ~mirror` range match, the 8-bit unit with `unmap_value_high`, 24-bit
masking, MAME's install checks asserted), the 68000's input lines (`HOLD_LINE` cleared on acknowledge) and `pc()`, and
replaces `device_start()` by its three relevant lines (checked against MAME's text). `ref_board.h` is the bench's board
(memories and handler stand-ins, an access log). The bench (`tb_5195.cpp`) is the 16B board around `tb_top` (chip +
`sega_315_5195_s16b`): see the header of `tb_5195.cpp` and `REPORT.md`. `make -C verify` targets: `ref`, `selftest`, `lint`,
`build`, `quick`, `full`, `mutants` (build output in `/Work/Projects/verilator_local_files/sega16b_chips/sega_315_5195/`).
