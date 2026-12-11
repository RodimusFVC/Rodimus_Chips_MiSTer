# sega_315_5250

Sega **315-5250** compare / timer (QFP120) in SystemVerilog: a signed range compare with a 16-bit result history, a
12-bit up-counter clocked by the EXCK pin that raises a 68000 interrupt, and a one-byte mailbox to a sound CPU. Own
design, written from the behaviour of MAME's `sega_315_5250_compare_timer_device` (`src/mame/sega/segaic16_m.cpp`,
BSD-3-Clause, copyright-holder Aaron Giles). `verify/` checks it in lockstep against MAME's own code (extracted, not retyped).
Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

Users: Sega System 16B with the 171-5797 ROM board (two: the second one is MAME's guess for region 2), X-board (two).
The 315-5249 divider (same MAME file) is not here.

## Files

| File | |
|---|---|
| `rtl/sega_315_5250.sv` | the chip (one module) |
| `rtl/sega_315_5250_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::sega_315_5250_i_t` / `_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/` | `gen_ref.py` (builds `ref_5250.h` from `verify/mame/`), `ref_selftest.cpp`, `tb_top.sv`, `tb_5250.cpp`, `run_full.py`, `run_mutants.py`, `make_scratch_pkg.py`, `Makefile` |
| `verify/mame/` | the MAME files used: `segaic16_m.cpp/.h` (the device), `segas16b.cpp/.h`, `segaxbd.cpp` (the users), `m68000.h` (byte writes put the byte on both lanes) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`sega_315_5250`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous device reset (registers, counter, history, irq, zint, sound byte to 0) |
| `rd` | in | 1 | one-clock read strobe (only its side effect matters: offsets 9 / D acknowledge `irq`) |
| `wr` | in | 1 | one-clock write strobe |
| `a` | in | 4 | word offset (CPU A4:A1) |
| `be` | in | 2 | byte enables `{D15-D8, D7-D0}` = 68000 `{UDS, LDS}` |
| `din` | in | 16 | write data |
| `dout` | out | 16 | read value of offset `a`, combinational, no side effects |
| `exck` | in | 1 | timer clock pin level, sampled on `clk`; each rising edge is one count |
| `irq` | out | 1 | timer interrupt (level, held until acknowledged) |
| `zrd` | in | 1 | one-clock strobe: the sound CPU reads `zq`; clears `zint` |
| `zq` | out | 8 | sound byte |
| `zint` | out | 1 | sound CPU interrupt (level, held until `zrd`) |

| Offset | Write | Read |
|---|---|---|
| 0 | bound 1 (byte lanes), then compare | bound 1 |
| 1 | bound 2, then compare | bound 2 |
| 2 | value, then compare and shift the result into the history | value |
| 3 | - | compare flag: `8000` value below the smaller bound, `4000` above the larger, `0000` inside |
| 4 | clear the history (data and lanes ignored) | history |
| 5 | - | bound 2 |
| 6 | value, then compare (history untouched) | value |
| 7 | - | the value clamped to [min, max] |
| 8 / C | reload value (bits 11-0 used) | `FFFF` |
| 9 / D | acknowledge `irq` (data ignored) | `FFFF`, and acknowledges `irq` |
| A / E | timer control: bit 0 = count enable | `FFFF` |
| B / F | sound byte = D7-D0 whatever `be` says; raises `zint` | `FFFF` |

Timer, per rising edge of `exck`: a counter at `FFF` reloads from the reload register and raises `irq` (also when
counting is disabled); otherwise it counts up while enabled.

## Timing contract

* Everything is synchronous to `clk`; `rd` / `wr` / `zrd` are one-clock strobes and their effects are visible after the
  clock edge. `dout` is combinational in `a` (valid in the same clock, also right after a write).
* Several events in one clock act in this order: `zrd`, then the bus access, then the `exck` edge. So a sound write in the
  same clock as `zrd` leaves `zint` set (and `zq` read in that clock is the old byte), an acknowledge in the same clock as
  a timer expiry leaves `irq` set, and an `exck` edge sees a reload / enable value written in the same clock.
* `rst` wins over everything in its clock except the `exck` edge detector, which keeps its state across `rst` (only
  power-up clears it): a pin that is high through a reset gives no count when the reset ends.
* `exck` needs no relation to `clk` beyond being synchronous to it (the board synchronises an external pin); a pulse
  must be high for >= 1 clock and low for >= 1 clock between counts.

### MAME behaviours reproduced (checked by the bench)

| | |
|---|---|
| read 5 / 6 | bound 2 / value (the chip mirrors them there); reads of 8-F return `FFFF` (9 / D acknowledge first) |
| writes to 3, 5, 7 | ignored |
| compare result (3 / 7) | recomputed on every write to 0 / 1 / 2 / 6, so it always matches the current bounds and value; bounds in either order |
| history | a position counter advances on every offset-2 write; results 16-31 are lost; MAME shifts by the position past 31, which is undefined in C++ and wraps mod 32 on x86 builds, so result 32 lands in bit 0 again: reproduced (5-bit position) |
| timer at `FFF` while disabled | still fires and reloads (`old_counter == 0xfff` is checked regardless of the enable) |
| `exck` detector | not cleared by the device reset (`m_exck` is only set in the constructor) |
| sound byte | `data & 0xff` regardless of `mem_mask` (a UDS-only byte write still gives the byte: the 68000 drives it on both lanes) |
| sound write timing | MAME defers it with `synchronize()` to the end of the writing CPU's slice; here it is immediate (nothing can read it in between) |

## Hookups

| Board | Chip | Connect |
|---|---|---|
| System 16B, 171-5797 | `cmptimer_1`: mapper region 1 handler (`rom_5797_bank_math_r/w`), word offset `& 0x1FFF`, `offset & 0x1800` = `0x800` | `a` = `offset & 15`; `rd` / `wr` per 68000 access |
| | `cmptimer_2`: mapper region 2 handler (`unknown_rgn2_r/w`, "for now treat as a second compare/timer chip") | `a` = `offset & 15` |
| | both | `irq`, `zint` not connected and `exck` not driven in MAME's 16B: tie `exck` = 0, `zrd` = 0 |
| X-board | main: `0x0E8000-0x0E801F` mirror `0x3FE0` | `a` = A4:A1 |
| | sub X: `0x2E8000-0x2E800F` mirror `0x3FF0` (the sub CPU's view decodes only A3:A1) | `a` = `{1'b0, A3:A1}` |
| | main chip `exck` | V0: `scanline & 1` of the video timing |
| | main chip `irq` | 68000 IRQ level 2 (level 6 when VBLANK is up at the same time: `update_main_irqs` ORs 2 and 4) |
| | main chip `zint` / `zrd` / `zq` | sound Z80 NMI (also the second sound CPU on the two-sound-CPU sets); Z80 I/O read at port `0x40` mirror `0x3F` = `zrd` + `zq` |

`rst` = the board's reset.

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (`rtl/sega_315_5250_fleet.sv` is linted against a scratch copy of the master package with it
appended):

```systemverilog
// Sega 315-5250 compare / timer (rtl/rodimus/sega_315_5250, ours). rst = device reset (on the bus: the board resets it
// with its CPU). rd / wr = one-clock strobes of a bus access to word offset a (CPU A4:A1; a board that decodes fewer
// address lines ties the missing ones low) with byte enables be ({UDS, LDS}) and din; dout = read value of offset a,
// combinational (rd only matters for its side effect: offsets 9 / D acknowledge irq). exck = timer clock pin level
// (each rising edge counts; X-board: V0). irq = timer interrupt level; zrd = one-clock read strobe of the sound byte zq,
// clears zint (the sound CPU interrupt level). In one clock: zrd, then the access, then the exck edge
typedef struct packed {
    logic        rst;
    logic        rd;
    logic        wr;
    logic  [3:0] a;
    logic  [1:0] be;
    logic [15:0] din;
    logic        exck;
    logic        zrd;
} sega_315_5250_i_t;
typedef struct packed {
    logic [15:0] dout;
    logic        irq;
    logic  [7:0] zq;
    logic        zint;
} sega_315_5250_o_t;
```

## Verification

Reference = MAME's own device code compiled standalone: `verify/gen_ref.py` cuts the class declaration out of
`segaic16_m.h` and all 10 member functions of `sega_315_5250_compare_timer_device` out of `segaic16_m.cpp` verbatim; the shim
provides types, `COMBINE_DATA`, `device_t`, `devcb_write_line` and `synchronize()` as a queue flushed after each access, and a
`side_effects_disabled()` flag the bench raises while it peeks at read values (MAME's debugger path). Every clock the
bench applies the clock's events to both in the documented order, compares the values returned by `rd` / `zrd`, then
after the edge all 16 read values, `irq`, `zint`, `zq` and the internal state (counter, history and its position,
reload, enable, bounds, value, compare result, `exck` level). `make -C verify` targets: `ref`, `selftest`, `lint`, `build`,
`quick`, `full`, `mutants`. Results: `REPORT.md`.
