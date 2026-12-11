# mb14241

Fujitsu **MB14241** data shifter in SystemVerilog: a 15-bit window that takes one byte per data write from the top,
a 3-bit shift amount, and a read port that returns the window shifted right by that amount (the classic Midway / Taito
8080 bitmap shifter). Own design, written from the behaviour of MAME's `mb14241_device`
(`src/devices/machine/mb14241.cpp`, `.h`, BSD-3-Clause, copyright-holder Fabio Priuli). `verify/` checks it in lockstep
against MAME's own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in
`REPORT.md`).

## MAME users

| Driver | Machine configs / sets | Map |
|---|---|---|
| `midw8080/mw8080bw.cpp` (Midway 8080 B&W) | seawolf, gunfight, tornbase, zzzap, boothill, desertgu, dplay, gmissile, m4, clowns, spacwalk, shuffle, dogpatch, phantom2, bowler, invaders, blueshrk, invad2ct, ... (most configs; some games never use it) | I/O: count / data writes at various ports, result read at 03 (mirror 04); some boards add a reversed read (board logic: `mw8080bw_shift_result_rev_r`) |
| `midw8080/8080bw.cpp` (Taito / other 8080 B&W) | invadpt2, spcewars, invrvnge, lrescue, escmars, cosmicmo, schaser, sflush, lupin3, polaris, ballbomb, indianbt, steelwkr, vortex, attackfc, cane, orbite, ... | as mw8080bw |
| `taito/40love.cpp` | 40love / 40lovebl (`fortyl`), undoukai | `8801` / `a801` count write, `8803` / `a803` data write + result read (pixel layer) |
| `taito/fgoal.cpp` | fgoal, fgoala | `F4-F7` data write, `F6` result read, `F7` reversed result (board logic) |
| `taito/scyclone.cpp` | scyclone | I/O `00` result read / count write, `01` data write |

First user: **Arcade-TaitoZ80_MiSTer**, `ftl` (40love / undoukai), slot `mb14241_0`.

## Files

| File | |
|---|---|
| `rtl/mb14241.sv` | the chip (one module) |
| `rtl/mb14241_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::mb14241_i_t` / `_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/` | `gen_ref.py` (builds `ref_mb14241.h` from `verify/mame/`), `ref_selftest.cpp`, `tb_top.sv`, `tb_mb14241.cpp`, `run_full.py`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `mb14241.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

A core lists `rtl/mb14241.sv` (and the wrapper if it uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Interface (`mb14241`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous device reset: window and count 0 (MAME `device_reset`) |
| `cnt_wr` | in | 1 | one-clock strobe: `count = ~din[2:0]` (MAME `shift_count_w`) |
| `data_wr` | in | 1 | one-clock strobe: `window = {din, window[14:8]}` (MAME `shift_data_w`: `(data >> 8) \| (din << 7)`) |
| `din` | in | 8 | write data |
| `dout` | out | 8 | `(window >> count) & FF`, combinational (MAME `shift_result_r`) |

No parameters.

## Timing contract

* Synchronous to `clk`; a write is one clock with its strobe high, the new state is in place after that edge.
* No read side effects, so no read strobe: `dout` is valid in the same clock and follows a write from the next clock.
* `rst` wins over writes in the same clock. `cnt_wr` and `data_wr` in the same clock both apply (a CPU bus never does
  this; the bench checks it anyway).
* Board-side extras (bit-reversed result reads on fgoal / some mw8080bw boards, the shared count / data port of
  mw8080bw sets with one write port) stay board logic.

## Fleet pool types (in the master `chip_pool_pkg.sv` since 2026-12-03)

`verify/pool_type_proposal.sv` (added to the master `chip_pool_pkg.sv` 2026-12-03; `rtl/mb14241_fleet.sv` is linted
against the master package):

```systemverilog
typedef struct packed {
    logic        rst;
    logic        cnt_wr;
    logic        data_wr;
    logic  [7:0] din;
} mb14241_i_t;
typedef struct packed {
    logic  [7:0] dout;
} mb14241_o_t;
```

## Verification

Reference = MAME's own device code compiled standalone: `verify/gen_ref.py` cuts the class declaration out of
`mb14241.h` and every member function out of `mb14241.cpp` verbatim; only a shim (types, `device_t`) is hand-written.
After every clock the bench compares the whole state (window, count) and the read value. `make -C verify` targets:
`ref`, `selftest`, `lint`, `build`, `quick`, `full`, `mutants` (build output in
`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/mb14241/`). Results: `REPORT.md`.
