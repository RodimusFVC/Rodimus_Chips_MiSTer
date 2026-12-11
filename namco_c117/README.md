# namco_c117

Namco **CUS117** (C117) in SystemVerilog: the MMU, interrupt controller and reset generator of Namco System 1. Own
design, written from the behaviour of MAME's `namco_c117_device` (`src/mame/namco/c117.cpp`, BSD-3-Clause,
copyright-holder Alex W. Jackson) and the board wiring in Namco's SP-315 schematics (CPU p1). `verify/` checks it in
lockstep against MAME's own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in Quartus / on hardware.

Users: Namco System 1 (`Arcade-NamcoSystem1_MiSTer`, board `namcos1`). One user, so no pool type proposed: whether it is
pooled or board logic is the owner's call.

## Files

| File | |
|---|---|
| `rtl/namco_c117.sv` | the chip (one module) |
| `verify/` | `gen_ref.py` (builds `ref_c117.h` from `verify/mame/`), `tb_top.sv`, `tb_c117.cpp`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | unmodified MAME files: `c117.cpp/.h` (the device), `namcos1_v.cpp` (`screen_vblank`, which raises the IRQs C117 acknowledges), `namcos1.h`, `namcos1_m.cpp` (the driver's subres / watchdog callbacks, for reading) |
| `STATUS.md`, `LICENSE` | numbers + resume notes, BSD-3 + upstream attribution |

## Interface

| Port | Dir | Width | |
|---|---|---|---|
| `clk`, `rst` | in | 1 | fabric clock; synchronous power-up / system reset |
| `m_wr`, `m_a`, `m_din` | in | 1, 16, 8 | main CPU write strobe (one clock per bus write), address, data |
| `m_va` | out | 23 | main CPU virtual address `{bank[a15:13], a[12:0]}`, combinational |
| `m_we` | out | 1 | main write into the virtual space (`m_wr` and a < E000), combinational |
| `s_wr`, `s_a`, `s_din`, `s_va`, `s_we` | | | the same for the sub CPU |
| `vblank` | in | 1 | VBLANK level; rising edge sets main + sub IRQ |
| `firq_in` | in | 1 | raster interrupt from CUS116 (board wiring, SP-315); rising edge sets main FIRQ. **Not in MAME: tie 0 for MAME parity.** Routing / edge is `#unverified` |
| `m_irq`, `m_firq`, `s_irq`, `s_firq` | out | 1 | interrupt levels, active high (invert for the 6809 pins) |
| `main_reset` | out | 1 | = `rst` (MAME pulses the main CPU reset at C117 reset) |
| `sub_reset` | out | 1 | SUBRES inverted: high holds sub, sound CPU and MCU in reset |
| `wdog_kick` | out | 2 | registered one-clock strobes: [0] main wrote F200, [1] sub wrote F200; `01` in the clock after `rst` (MAME's `device_reset` calls the watchdog callback with 0). The watchdog itself is board logic (MAME: input merger of the three CPUs + `watchdog_timer_device`) |

| Address (CPU) | Write |
|---|---|
| E000-EFFF | bank `A11-A9`: A0 = 0 sets va 22-21 = D1-D0, A0 = 1 sets va 20-13 = D7-D0 (each CPU its own 8 banks) |
| F000 | main only: SUBRES = D0 |
| F200 | watchdog kick |
| F600 / F800 | IRQ / FIRQ acknowledge for the writing CPU |
| FA00 | main only: assert sub FIRQ |
| FC00 | main only: sub bank 7 = page `0x300 | D` |
| F400, FE00 | no effect (MAME: unknown) |

Reset values: main banks 0 / 1 = page 0x180 (RAM), bank 7 = 0x3FF; sub bank 0 = 0x180, bank 7 = 0x3FF; others 0;
SUBRES 0; interrupts clear. Same-clock order: main write, sub write, vblank edge, firq_in edge.

## Differences from MAME

- `rst` clears banks 2-6 and the interrupt latches (power-up). MAME's soft reset (`device_reset`) keeps banks 2-6 and
  leaves the CPU input lines alone. The bench treats every reset as a power cycle on both sides.
- `firq_in` exists (CUS116 /FIRQ → CUS117 on SP-315); MAME has no raster interrupt on System 1.
