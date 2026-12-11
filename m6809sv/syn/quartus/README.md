# m6809sv Quartus 17 test project

Compiles m6809sv alone (no MiSTer framework) for the MiSTer device to get ALMs, registers, M10K, fmax and slack, and
the fleet's `mc6809is` (Qix copy, `Arcade-Qix_MiSTer/rtl/cpu/MC6809/mc6809is.v`, md5 1f4b7447, read only) in the same
top as the size reference:

- `m6809sv_qtop.sv`: the CPU on 8 KB of M10K (mirrored), `cen4` = clk / 4 made inside (mc6809is: E / Q fall enables
  from the same divider), input pins registered, bus activity registered to output pins. No pin locations.
- `files.qip`: m6809sv sources, the top, the .sdc. `mc6809is.qip`: the reference (its revision only). The .qsf files
  list no source files; `m6809sv_qtop.qsf` = m6800sv's (Quartus 17.0.2 settings) with the top renamed.
- `m6809sv_qtop.sdc`: one clock, 96 MHz (10.417 ns).

| Revision | Configuration | Extra assignments |
|---|---|---|
| `m6809sv_qtop` | MODEL "MC6809E" | none |
| `m6809sv_qtop_6809` | MODEL "MC6809" (MRDY, DMA/BREQ) | `VERILOG_MACRO "M6809SV_SEL=1"` |
| `m6809sv_qtop_konami1` | MODEL "KONAMI1" | `VERILOG_MACRO "M6809SV_SEL=2"` |
| `m6809sv_qtop_mc6809is` | mc6809is (size reference) | `QIP_FILE mc6809is.qip`, `VERILOG_MACRO "M6809SV_QTOP_MC6809IS=1"` |

Results (owner build 2026-12-02, Quartus 17.0.2, slow 1100 mV 100 C corner; 8 KB test RAM = 8 M10K everywhere):

| Revision | ALMs | Registers | Fmax | Setup slack @ 96 MHz |
|---|---|---|---|---|
| `m6809sv_qtop` (MC6809E) | 1 457 | 356 | 98.3 MHz | +0.248 ns |
| `m6809sv_qtop_konami1` | 1 459 | 336 | 98.6 MHz | +0.270 ns |
| `m6809sv_qtop_6809` | 1 466 | 372 | 94.5 MHz | -0.165 ns (first build: MRDY enable path) |
| `m6809sv_qtop_6809` rebuild (2026-12-02, MRDY fix in) | 1 433 | 373 | 91.2 MHz | -0.553 ns: `ir` -> `r16sel` -> register mux -> 16-bit adder -> V -> `cc[2]` (STA); selects now registered |
| rebuild 22:36-22:42 (Claude, owner's instruction): `m6809sv_qtop_6809` | 1 484 | 379 | 100.0 MHz | +0.416 ns |
| same rebuild: `m6809sv_qtop` (MC6809E) | 1 482 | 361 | 101.1 MHz | +0.525 ns |
| same rebuild: `m6809sv_qtop_konami1` | 1 471 | 379 | 99.3 MHz | +0.341 ns |
| same rebuild: `m6809sv_qtop_mc6809is` (reference) | 1 495 | 426 | 77.8 MHz | -2.443 ns |
| `m6809sv_qtop_mc6809is` (reference) | 1 495 | 426 | 77.8 MHz | -2.443 ns |
