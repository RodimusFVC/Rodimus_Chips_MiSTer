# mb8421sv

Fujitsu **MB8421 / MB8431** dual-port SRAM **mailbox interrupts** (also IDT7130 / IDT71321 / CY7C131) in
SystemVerilog. Own design from the behaviour of MAME's `dual_port_mailbox_ram_base` (`src/devices/machine/mb8421.h`,
BSD-3-Clause, copyright-holders hap, AJR). The 2K x 8 (or 2K x 16 pair) storage is **not** in the module: a board keeps
it in its RAM pool blocks and reports each access; the module holds the two mailbox flags. `verify/` checks it in
lockstep against MAME's own template (pasted verbatim). Status: 🟡 sim-verified, not yet in Quartus / on hardware.

## MAME users

14 drivers use the device family. First fleet user: **Arcade-IremM72_MiSTer** (m72.cpp MCU sets: MB8421 + MB8431 pair
at B0000 on the V30 = left, C000 on the i8751 = right; INTR -> i8751 INT0).

## Interface (`mb8421sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; device reset (both flags clear) |
| `l_acc`, `l_we`, `l_addr` | in | 1, 1, AW | left-side access strobe (one clock per access), write, word address |
| `r_acc`, `r_we`, `r_addr` | in | 1, 1, AW | right-side access |
| `intl`, `intr` | out | 1 | mailbox interrupts (registered) to the left / right CPU |

Parameter `AW` = 11 (MB8421, IDT71321) or 10 (IDT7130, CY7C131). Left write to word 2^AW - 1 sets INTR, right read of
it clears INTR; right write to word 2^AW - 2 sets INTL, left read of it clears INTL. Both sides in one clock: left
first. The flags change on the clock after the strobe (MAME: at the access).

## Files

`rtl/mb8421sv.sv`, `rtl/mb8421sv_fleet.sv` (pool types `mb8421_i_t` / `_o_t`, master 2026-12-10), `verify/` (gen_ref.py,
ref_mb8421.h, tb_top.sv, tb_mb8421.cpp, run_mutants.py, `mame/` unchanged copies), `REPORT.md`, `LICENSE`.
