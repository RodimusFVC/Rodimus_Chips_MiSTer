# pic8259sv

Intel **8259A** / NEC **uPD71059** programmable interrupt controller in SystemVerilog. Own design, written from the
behaviour of MAME's `pic8259_device` (`src/devices/machine/pic8259.cpp`, `.h`, BSD-3-Clause, copyright-holder Wilbert
Pol): ICW1-4, OCW1-3 (priority rotation, specific / non-specific EOI, polling, ISR / IRR read), edge / level
triggering, auto EOI, cascade (master / slave, `ack_slave` routing), x86 (two-pulse INTA) and 8080 (CALL, three-pulse
INTA) modes. `FORCE_X86` = MAME's `v5x_icu` / `mk98pic` (always x86). `verify/` checks it in lockstep against MAME's
own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

## MAME users

`src/mame` has 92 drivers with a PIC8259. First fleet user: **Arcade-IremM72_MiSTer** (`m72.cpp`, uPD71059C on the V30:
IR0 VBLANK, IR2 raster compare; ports 40 / 42, init 17 / 20 / 0F = x86, auto EOI). Next planned: `m92.cpp`, `m107.cpp`.

## Files

| File | |
|---|---|
| `rtl/pic8259sv.sv` | the chip (one module) |
| `rtl/pic8259sv_fleet.sv` | wrapper on `chip_pool_pkg::pic8259_i_t` / `_o_t` (master since 2026-12-09) |
| `verify/` | `gen_ref.py` (builds `ref_pic8259.h` from `verify/mame/`), `tb_top.sv` (plain + FORCE_X86 instance), `tb_pic8259.cpp`, `run_full.py`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `pic8259.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

A core lists `rtl/pic8259sv.sv` (+ the wrapper if it uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Interface (`pic8259sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous device reset (MAME `device_reset`; INT also cleared, see Differences); `sp` sampled |
| `sp` | in | 1 | SP/EN: 1 = master, 0 = slave |
| `ir` | in | 8 | IR0-IR7 levels |
| `wr`, `rd` | in | 1 | one-clock strobes (CS with WR / RD); `rd` only matters for the polled-read side effects |
| `a0`, `din` | in | 1, 8 | register select, write data |
| `dout` | out | 8 | read data for `a0`, combinational |
| `inta` | in | 1 | one-clock strobe per INTA bus cycle |
| `inta_d` | out | 8 | data for this INTA cycle, combinational |
| `ack_slave`, `ack_level` | out | 1, 3 | cascade master: the slave on IR `ack_level` drives this cycle (board muxes it) |
| `int_o` | out | 1 | INT, registered |

## Timing contract

MAME re-evaluates INT in a zero-delay timer that writes, acknowledges, polled reads and (outside an 8080 INTA
sequence) IR changes schedule. Here: the `pend` flag; the tick runs at the start of the next clock, before that clock's
IR changes and operation. Per clock, in MAME's order: 1. tick, 2. IR0..IR7 changes, 3. one operation. `int_o` shows INT
after the clock (registered). IR edge -> `int_o`: 2 clocks. x86 INTA: first pulse = MAME `acknowledge()` (ISR / IRR
update, vector latched), second pulse returns the latched vector. 8080: three pulses = three `acknowledge()` calls.

**Cycle-exactness on a board:** the real 8259A is asynchronous (no clock pin); its IR -> INT and INTA -> data delays
are datasheet propagation delays. The 2-clock response is far below one CPU clock at fleet clocks (64 MHz fabric vs
8 MHz V30: 31 ns vs 125 ns). No 8259A / uPD71059 datasheet is on disk yet: checking the chip's own propagation
delays against it is open.

## Differences from MAME (deliberate)

- `rst` also clears INT (MAME's `device_reset` leaves the output line where it was). The bench models this.
