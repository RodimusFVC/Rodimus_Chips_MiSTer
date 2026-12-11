# m6800sv

Motorola / Hitachi **6800-family CPU** in SystemVerilog: one core for MC6800 / MC6802 / MC6802NS / MC6808 (checkpoint
1), MC6801 / MC68701 / MC6803 / MC6803NR (checkpoint 2) and HD6301V1 / HD6303R / HD63701V0 (checkpoint 3), selected by
the parameter `MODEL`; MC6801U4 and the HD6301X / Y families come later. Own clean-room design from the Motorola / Hitachi datasheets and manuals
(`Claude/m6800sv/docs/`, see `SOURCES.md` there). Every bus cycle comes from the transcribed datasheet cycle tables
(`verify/datasheet/`); MAME's 6800 code (extracted, not retyped) is the lockstep reference for behaviour.

Status: checkpoints 1-3 sim-verified (`STATUS.md`); on hardware in Qix (MC6802) and Irem1 (MC6803); HD6301V family
not yet compiled in Quartus (revisions `_6301` / `_63701` ready in `syn/quartus/`). Design: `DESIGN.md`; plan and owner decisions:
`Claude/m680x_design_2026-12-02.md`; inventory of the jt680x / mc6809 copies it replaces: `Claude/m680x_2026-12-02.md`.

Fleet: Qix sound (MC6802), Irem1 sound (MC6803); next Sky Kid (HD63701V0, Namco6809).

## Files

| File | |
|---|---|
| `rtl/m6800sv.sv` | top: `MODEL` -> localparams, reset synchroniser, 6802 on-chip RAM (128 B at $0000, `re`), `x_cs` |
| `rtl/m6800sv_core.sv` | CPU core: registers, ALU, decoder, sequencer driven by the step ROM |
| `rtl/m6800sv_mcu.sv` | MC6801 / HD6301V on-chip blocks: register area, RAM, ports, timer, SCI, mode maps, IRQ2, address error |
| `rtl/m6800sv_seq_6800.sv` `_6801.sv` `_6301.sv` | GENERATED step ROMs: one row per datasheet bus cycle (`rtl/gen/gen_steps.py`; 6301 = Hitachi prefetch framing) |
| `rtl/gen/gen_steps.py` | `python3 -B -I rtl/gen/gen_steps.py 6800 verify/datasheet/mc6800_cycles.txt verify/datasheet/mc6800_undoc_mame.txt rtl/m6800sv_seq_6800.sv`; `... 6801 verify/datasheet/mc6801_cycles.txt rtl/m6800sv_seq_6801.sv`; `... 6301 verify/datasheet/hd6301_cycles.txt rtl/m6800sv_seq_6301.sv` |
| `verify/datasheet/` | transcribed cycle tables (MC6800 / 6802 Tables 6-11 + timing figures, MC6801 Appendix F / Table 14, HD6301V1 Table 3-3-1), MAME's undocumented 6800 op codes, `check_tables.py`, `cmp_mame_cycles.py`, `gen_bus_expect.py` |
| `verify/` | MAME 6800-family reference: `mame/` (verbatim), `gen_ref.py` -> `m6800_ref.h`, `ref_selftest.cpp` (28 401 checks), `cycles_*.csv` |
| `verify/lockstep/` | Verilator lockstep bench RTL vs reference + per-cycle datasheet bus check (`README.md` there) |
| `verify/top6802/` | directed test of the 6802 on-chip RAM / RE through the top |
| `verify/pool_type_proposal.sv` | the superset `m6800_i_t` / `m6800_o_t` for the master (goes in with the first swap) |
| `syn/quartus/` | Quartus 17 size / timing test project (revisions MC6802, MC6800, MC6808, MC6801, MC6803, HD6301V1, HD63701V0, jt680x reference) |

## Interface (checkpoint 1)

| Port | Dir | |
|---|---|---|
| `clk`, `cen4` | in | one clock; `cen4` = four enables per E cycle (6802 / 6808: the crystal rate) |
| `reset_n`, `halt_n`, `irq_n`, `nmi_n` | in | pins, active low (reset synchronised inside) |
| `mr`, `re` | in | memory ready (1 = ready; 0 stretches E high), RAM enable (6802) |
| `d` / `dout`, `a`, `rw`, `vma`, `ba`, `e`, `q` | | bus: address / R/W / VMA valid for the whole E cycle, data sampled at E fall |
| `x_cs` | out | external bus cycle (VMA and not an on-chip location) |
| `rom_a[13:0]` / `rom_d`, `p1..p4`, `is3_n`, `os3_n`, `mode` | | 6801 / 6301 families: on-chip ROM image outside (dispatcher ROM block), ports, strobes, latched mode |

Parameters: `MODEL` (see top; anything else fails elaboration), `EN_RAM`, `EN_TIMER`, `EN_SCI`, `EN_PORTS`.

## Verification (checkpoint 1, 2026-12-02)

See `STATUS.md`.
