# rstbuf

RST interrupt buffer: three interrupt request lines become an 8080 / Z80 IM 0 `RST` opcode on the data bus at INTA,
as MAME's `rst_neg_buffer_device` / `rst_pos_buffer_device` model it (one chip, run-time `pos`). Own design from the
behaviour of MAME's `devices/machine/rstbuf.cpp` (AJR, BSD-3-Clause).

## MAME users

`RST_NEG_BUFFER` / `RST_POS_BUFFER` in 10 drivers: irem m72, m78, m80, m90, vigilant; dynax, ddenlovr; dec vt100,
falco falcots, success kurukuru. Fleet users: IremM75 (slot `rstbuf_0`, sound Z80), IremM78 (slot `rstbuf_0`, sound Z80), IremM72 (planned).

## Files

| File | |
|---|---|
| `rtl/rstbuf.sv` | the chip (one module) |
| `rtl/rstbuf_fleet.sv` | wrapper on `chip_pool_pkg::rstbuf_i_t` / `_o_t` (master since 2026-12-10) |
| `verify/` | `gen_ref.py` (builds `ref_rstbuf.h` from `verify/mame/`), `tb_rstbuf.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `rstbuf.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`rstbuf`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous, buffer cleared (MAME: 0 at construction, no reset) |
| `pos` | in | 1 | 0 = negative modification, 1 = positive |
| `in` | in | 3 | request lines, high = asserted: bit 0 / 1 / 2 = buffer bit 0x08 / 0x10 / 0x20 |
| `int_o` | out | 1 | any buffer bit set |
| `vec` | out | 8 | negative: `0xFF ^ buffer` (in[2] RST 18, in[1] RST 28, in[0] RST 30); positive: `0xC7 \| buffer` |

The buffer latches the lines one clock after they change (MAME's `synchronize()`: the end of the current timeslice).
MAME's set / clear callbacks reduce to the line levels, so the latch is exact for any sequence of line writes,
repeats included.
