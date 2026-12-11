# m6800sv Quartus 17 test project

Compiles m6800sv alone (no MiSTer framework) for the MiSTer device to get ALMs, registers, M10K, fmax and slack, and
jotego's jt680x (the 6802-microcode build in `Rodimus_Chips_MiSTer/jt680x_6802`) in the same top as the size reference:

- `m6800sv_qtop.sv`: the CPU on 8 KB of M10K (mirrored), `cen4` = clk / 4 made inside, input pins registered, bus
  activity registered to output pins (nothing optimised away). No pin locations.
- `files.qip`: m6800sv sources (incl. the 6801 sequencer and `m6800sv_mcu.sv`), the top, the .sdc.  `jt680x.qip`: jt680x sources (reference revision only); its
  `6801.vh` reads `6801.uc` relative to the project directory, so a byte-identical copy of the chips-repo
  `jt680x_6802/rtl/6801.uc` (our 6802 microcode) sits here.  The .qsf files list no source files.
- `m6800sv_qtop.sdc`: one clock, 96 MHz (10.417 ns).

Revisions (one project, `m6800sv_qtop.qpf`); each .qsf = `m6800sv_qtop.qsf` (m68ksv's Quartus 17.0.2 settings) plus:

| Revision | Configuration | Extra assignments |
|---|---|---|
| `m6800sv_qtop` | MODEL "MC6802" (128 B RAM) | none |
| `m6800sv_qtop_6800` | MODEL "MC6800" | `VERILOG_MACRO "M6800SV_SEL=1"` |
| `m6800sv_qtop_6808` | MODEL "MC6808" | `VERILOG_MACRO "M6800SV_SEL=2"` |
| `m6800sv_qtop_jt680x` | jt680x, 6802 microcode (size reference) | `QIP_FILE jt680x.qip`, `VERILOG_MACRO "M6800SV_QTOP_JT680X=1"` |
| `m6800sv_qtop_6801` | MODEL "MC6801" (ROM image = the test RAM's top 2 KB; ports from / to pins) | `VERILOG_MACRO "M6800SV_SEL=3"` |
| `m6800sv_qtop_6803` | MODEL "MC6803" (no ROM) | `VERILOG_MACRO "M6800SV_SEL=4"` |

Results (owner build 2026-12-02, Quartus 17.0.2, slow 1100 mV 100 C corner; the 8 KB test RAM = 8 M10K in every revision):

| Revision | ALMs | Registers | M10K | Fmax | Setup slack @ 96 MHz |
|---|---|---|---|---|---|
| `m6800sv_qtop` (MC6802) | 797 | 258 | 9 | 97.9 MHz | +0.207 ns |
| `m6800sv_qtop_6800` | 801 | 256 | 8 | 96.8 MHz | +0.081 ns |
| `m6800sv_qtop_6808` | 801 | 256 | 8 | 96.8 MHz | +0.081 ns |
| `m6800sv_qtop_jt680x` (reference) | 1 025 | 217 | 8 | 85.6 MHz | -1.264 ns |

Rebuild 2026-12-02 (6801 ISA + MCU sources in; the 6801 / 6803 test RAM gains a second read port for the ROM image):

| Revision | ALMs | Registers | M10K | Fmax | Setup slack @ 96 MHz |
|---|---|---|---|---|---|
| `m6800sv_qtop` (MC6802) | 813 | 267 | 9 | 96.75 MHz | +0.081 ns |
| `m6800sv_qtop_6800` / `_6808` | 816 | 263 | 8 | 97.3 MHz | +0.139 ns |
| `m6800sv_qtop_6801` (core + timer / SCI / ports / RAM) | 1 088 | 533 | 17 | 78.9 MHz | -2.260 ns |
| `m6800sv_qtop_6803` | 1 071 | 537 | 9 | 85.2 MHz | -1.321 ns |
| `m6800sv_qtop_jt680x` (reference, 6802 microcode, no peripherals) | 1 028 | 222 | 8 | 87.7 MHz | -0.981 ns |

6801 / 6803 critical paths (STA): an MCU register (or the address) -> combinational register-area read mux -> core
data-in -> 8-bit ALU -> B; and `cls` -> step-ROM `din` select -> operand mux -> ALU -> B. Fixed since: MCU read data,
the data-in source selects and the operand-low select are registered (all stable for the bus cycle; data still
taken at cycle end); benches re-run.

Rebuild 2026-12-02 22:36-22:42 with those fixes (compiled by Claude on the owner's instruction, same project / settings):

| Revision | ALMs | Registers | M10K | Fmax | Setup slack @ 96 MHz |
|---|---|---|---|---|---|
| `m6800sv_qtop` (MC6802) | 834 | 266 | 9 | 107.7 MHz | +1.129 ns |
| `m6800sv_qtop_6800` / `_6808` | 824 | 258 | 8 | 103.9 MHz | +0.794 ns |
| `m6800sv_qtop_6801` | 1 073 | 523 | 17 | 96.05 MHz | +0.006 ns |
| `m6800sv_qtop_6803` | 1 095 | 514 | 9 | 91.3 MHz | -0.531 ns |
| `m6800sv_qtop_jt680x` (reference) | 1 028 | 222 | 8 | 87.7 MHz | -0.981 ns |

Remaining 6801 / 6803 worst paths (STA): block-RAM read data (the test top's 8 KB RAM = board memory, or the on-chip
RAM) -> core data-in -> operand mux -> 8-bit ALU -> B / CC in one clock.

HD6301V family (revisions `m6800sv_qtop_6301` = `M6800SV_SEL=5` HD6301V1, `_63701` = `SEL=6` HD63701V0; ROM image =
the test RAM's top 4 KB), compiled by Claude on the owner's instruction 2026-12-03 13:15, same settings:

| Revision | ALMs | Registers | M10K | Fmax | Setup slack @ 96 MHz |
|---|---|---|---|---|---|
| `m6800sv_qtop_6301` (HD6301V1) | 1 196 | 551 | 17 | 99.0 MHz | +0.316 ns |
| `m6800sv_qtop_63701` (HD63701V0) | 1 198 | 549 | 17 | 91.41 MHz | -0.523 ns |

63701 worst paths (STA): the test top's 8 KB block RAM (port-B write-enable register) -> core data-in -> ALU -> A / B /
CC, one clock: the MC6803 class above (decision pending), not the 6301 additions (core 975 ALM, step ROM 177, MCU 190).
