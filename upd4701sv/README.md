# upd4701sv

NEC **uPD4701A** 2-axis incremental encoder counter (trackball / spinner interface) in SystemVerilog. Own design from
the behaviour of MAME's `upd4701_device` (`src/devices/machine/upd4701.cpp`, BSD-3-Clause, copyright-holders smf,
AJR). `verify/` checks it in lockstep against MAME's own class (declaration and member functions pasted verbatim).
Status: 🟡 sim-verified, not yet in Quartus / on hardware.

## MAME users

Many drivers (Irem M72 poundfor, Konami, Taito, Namco, ...). First fleet user: **Arcade-IremM72_MiSTer** (M85 Pound for
Pound: two chips, read at V30 I/O 08-0F, D7-0 = player 1, D15-8 = player 2; counter resets on port 02 bit 6).

## Interface (`upd4701sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; power-on state |
| `cs_n`, `xy`, `ul` | in | 1 | /CS (falling edge latches X, Y, switches), counter select (0 X, 1 Y), byte select (1 upper) |
| `resetx`, `resety` | in | 1 | counter reset levels: rising = start := count; counts ignored while high |
| `x_stb`, `x_d` / `y_stb`, `y_d` | in | 1, 12 | one count per strobe, two's-complement delta (replaces the Xa / Xb / Ya / Yb quadrature pins) |
| `left_n`, `right_n`, `middle_n` | in | 1 | switches, active low |
| `d` | out | 8 | {switch latch (bit 3 = any), 12-bit latch}, byte by `ul`; valid while `cs_n` is low |
| `cf_n`, `sf_n` | out | 1 | counter flag (low: counted since the last latch, while /CS high), switch flag (low: a switch down) |

Inputs within one clock apply in the order switches, resets, counts, /CS, X/Y, U/L; `d` / flags are registered
results (one clock after the pins). A bus read as MAME's `read_xy` = drive `cs_n` low with `xy` / `ul` from the
address for the access and sample `d` the clock after.

## Files

`rtl/upd4701sv.sv`, `rtl/upd4701sv_fleet.sv` (pool types `upd4701_i_t` / `_o_t`, master 2026-12-10), `verify/`
(gen_ref.py, ref_upd4701.h, tb_upd4701.cpp, run_mutants.py, `mame/` unchanged copies), `REPORT.md`, `LICENSE`.
