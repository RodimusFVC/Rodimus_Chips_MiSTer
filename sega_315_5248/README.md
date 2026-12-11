# sega_315_5248

Sega **315-5248** hardware multiplier (QFP100) in SystemVerilog: two 16-bit operand registers and their signed 32-bit
product. Own design, written from the behaviour of MAME's `sega_315_5248_multiplier_device` (`src/mame/sega/segaic16_m.cpp`,
BSD-3-Clause, copyright-holder Aaron Giles). `verify/` checks it in lockstep against MAME's own code (extracted, not retyped).
Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

Users: Sega System 16B with the 171-5797 ROM board (one), X-board (two), Y-board (three).

## Files

| File | |
|---|---|
| `rtl/sega_315_5248.sv` | the chip (one module) |
| `rtl/sega_315_5248_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::sega_315_5248_i_t` / `_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/` | `gen_ref.py` (builds `ref_5248.h` from `verify/mame/`), `ref_selftest.cpp`, `tb_top.sv`, `tb_5248.cpp`, `run_full.py`, `run_mutants.py`, `make_scratch_pkg.py`, `Makefile` |
| `verify/mame/` | the MAME files used: `segaic16_m.cpp/.h` (the device), `segas16b.cpp/.h`, `segaxbd.cpp`, `segaybd.cpp` (the users) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`sega_315_5248`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous device reset: both operands 0 |
| `wr` | in | 1 | one-clock write strobe |
| `a` | in | 2 | word offset (CPU A2:A1) |
| `be` | in | 2 | byte enables `{D15-D8, D7-D0}` = 68000 `{UDS, LDS}` |
| `din` | in | 16 | write data |
| `dout` | out | 16 | read value of offset `a`, combinational |

| Offset | Write | Read |
|---|---|---|
| 0 | operand X | X |
| 1 | operand Y | Y |
| 2 | operand X (only A1 selects the register) | `(X * Y) >> 16` (signed product, high word) |
| 3 | operand Y | `(X * Y) & FFFF` (low word) |

## Timing contract

* Everything is synchronous to `clk`. A write is one clock with `wr` = 1; the new operand is in place after that edge.
* There are no read side effects, so there is no read strobe: `dout` is a combinational function of `a` and the operands,
  valid in the same clock (also in the clock right after a write: it follows the new operand). The board samples it
  whenever its bus cycle wants the data.
* `rst` wins over a write in the same clock.

### MAME behaviours reproduced

| | |
|---|---|
| writes to offsets 2 / 3 | land in X / Y (`m_regs[offset & 1]`) |
| byte writes | merge per lane (`COMBINE_DATA`) |
| product | `s16 * s16` in `int`, `>> 16` arithmetic then truncated: offset 2 = bits 31-16 of the 32-bit signed product |
| `-32768 * -32768` | `0x40000000` (no overflow in 32 bits) |

## Multiplier: one DSP block

The product is a single signed 16 x 16 multiply, mapped by Quartus to one Cyclone V DSP block in 18 x 18 mode (no
pipeline registers; ~0 ALMs). Why not shift-add: a sequential multiplier would need a busy / ready contract the CPU bus
does not have (MAME's product is ready on the very next read), and a 16-step shift-add costs ~60-80 ALMs plus control,
while the 5CSEBA6 has 112 DSP blocks and the boards that use this chip need at most three (Y-board), i.e. 1.5 blocks
(each Cyclone V block holds two independent 18 x 18 multipliers). The combinational path is register -> DSP ->
4:1 mux -> the board's read register (~6 ns), comfortable at the fleet's clock rates.

## Hookups

| Board | MAME | Connect |
|---|---|---|
| System 16B, 171-5797 ROM board | `rom_5797_bank_math_r/w`: mapper region 1 (16 KB handler), word offset `& 0x1FFF`, `offset & 0x1800` = 0 | `wr` / `a` = `offset & 3` / `be` / `din` from the 68000 access; read data `dout` |
| X-board | `0x0E0000-0x0E0007` mirror `0x3FF8` (main CPU), `0x2E0000` / `0x0E0000` mirror `0x3FF8` (sub CPU) | `a` = A2:A1 |
| Y-board | `0x080000-0x080007` mirror `0x1FF8` (main, sub X, sub Y: three chips) | `a` = A2:A1 |

`rst` = the board's reset (MAME resets the device with the machine).

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (paste into `chip_pool_pkg`; `rtl/sega_315_5248_fleet.sv` is linted against a scratch copy of
the master package with it appended):

```systemverilog
// Sega 315-5248 multiplier (rtl/rodimus/sega_315_5248, ours). rst = device reset (operands 0, on the bus: the board
// resets it with its CPU). wr = one-clock write strobe of din to word offset a (CPU A2:A1) with byte enables be
// ({UDS, LDS}). dout = read value of offset a, combinational (0 / 1 = the operands, 2 / 3 = high / low word of their
// signed product); there are no read side effects, so no read strobe
typedef struct packed {
    logic        rst;
    logic        wr;
    logic  [1:0] a;
    logic  [1:0] be;
    logic [15:0] din;
} sega_315_5248_i_t;
typedef struct packed {
    logic [15:0] dout;
} sega_315_5248_o_t;
```

## Verification

Reference = MAME's own device code compiled standalone: `verify/gen_ref.py` cuts the class declaration out of
`segaic16_m.h` and every member function of `sega_315_5248_multiplier_device` out of `segaic16_m.cpp` verbatim; only a shim
(types, `COMBINE_DATA`, `device_t`) is hand-written. `make -C verify` targets: `ref`, `selftest`, `lint`, `build`, `quick`,
`full`, `mutants` (build output goes to `/Work/Projects/verilator_local_files/sega16b_chips/sega_315_5248/`).
After every clock the bench compares the read value of all four offsets. Results: `REPORT.md`.
