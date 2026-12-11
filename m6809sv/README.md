# m6809sv

Motorola **6809-family CPU** in SystemVerilog: one core for MC6809 / MC6809E and the Konami KONAMI-1, selected by the
parameter `MODEL`; HD6309 / HD6309E (native mode) follow in their own phase. Own clean-room design from the Motorola /
Hitachi datasheets and manuals (`Claude/m6809sv/docs/`, see `SOURCES.md` there). Every bus cycle follows the
transcribed cycle-by-cycle flowchart (`verify/datasheet/mc6809_cycles.txt`, encoded in `rtl/gen/expand_6809.py`);
MAME's 6809 code (extracted, not retyped) is the lockstep reference for behaviour.

Status: 🟡 MC6809 / MC6809E / KONAMI1 sim-verified 2026-12-02; not yet compiled in Quartus (test project in
`syn/quartus/`), not on hardware. Design: `DESIGN.md`; numbers and known differences: `STATUS.md`; plan and owner
decisions: `Claude/m680x_design_2026-12-02.md`; inventory of the mc6809 copies it replaces: `Claude/m680x_2026-12-02.md`.

First user (planned): Qix main + data CPUs (MC6809E), replacing `mc6809is`; then Williams, Konami82 (KONAMI1), ...

## Files

| File | |
|---|---|
| `rtl/m6809sv.sv` | top: `MODEL` -> localparams, reset synchroniser, per-package pins (6809: MRDY, DMA/BREQ; 6809E: LIC, AVMA, BUSY, TSC) |
| `rtl/m6809sv_core.sv` | CPU core: registers, ALUs, decoder, segment sequencer (one state per flowchart segment), bus / pin timing, DMA / BREQ |
| `rtl/gen/expand_6809.py` | the flowchart segments as data + the expansion of an instruction into its bus cycles (Motorola / Hitachi / as-printed) |
| `verify/datasheet/mc6809_cycles.txt` | transcription of record: Figure 18 segments, Figures 6-10 (reset, HALT, interrupts), rules, cross-checks |
| `verify/dscmp/` | datasheet flowchart vs MAME's per-cycle bus, every opcode / addressing form (`README.md` there) |
| `verify/` | MAME 6809-family reference: `mame/` (verbatim), `gen_ref.py` -> `m6809_ref.h`, `ref_selftest.cpp` (22 776 checks), `cycles_*.csv` |
| `verify/lockstep/` | Verilator lockstep bench RTL vs reference + per-cycle datasheet bus / pin check (`README.md` there) |
| `syn/quartus/` | Quartus 17 size / timing test project (revisions MC6809E, MC6809, KONAMI1, mc6809is reference) |

## Interface (`m6809sv.sv`)

| Port | Dir | |
|---|---|---|
| `clk`, `cen4` | in | one clock; `cen4` = MC6809 only: four enables per E cycle (the crystal); tie 0 on the E models |
| `e_in`, `q_in` | in | MC6809E / KONAMI1 only: the board's E and Q levels (Q leads E a quarter cycle); each edge is one enable, holding them stalls the CPU; tie 0 on the MC6809 |
| `reset_n`, `halt_n`, `nmi_n`, `firq_n`, `irq_n` | in | pins, active low; reset synchronised inside |
| `mrdy`, `dmabreq_n` | in | MC6809 only (tie 1 otherwise) |
| `tsc` | in | MC6809E / KONAMI1 three-state control (tie 0 when unused) |
| `d[7:0]` | in | data bus, latched at E fall |
| `a[15:0]`, `dout[7:0]`, `rw` | out | registered at the start of the bus cycle, valid for the whole cycle; dead cycles = `$FFFF`, R/W 1 |
| `ba`, `bs` | out | 00 run, 01 interrupt / reset acknowledge (vector fetch), 10 SYNC, 11 HALT / DMA bus grant |
| `e`, `q` | out | MC6809: E / Q made from `cen4`; E models: the input levels, one clk late |
| `lic`, `avma`, `busy` | out | MC6809E / KONAMI1 (0 on the MC6809), change at Q rise as on the part |
| `drive` | out | 1 when the CPU drives address / R/W / data (0: SYNC, HALT, DMA, TSC) |

Parameters: `MODEL` = `"MC6809"` / `"MC6809E"` / `"KONAMI1"` (others fail elaboration); `EN_DECRYPT` (KONAMI1, off
only: 0 = plain 6809E).
