# namco_c116 — STATUS

Updated 2026-12-02. **Done in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/namco_c116.sv`. Lint clean (Verilator 4.204 `-Wall`); `fwdref.py` silent; t48sv `q17_check.py` 0 findings.
- Reference `verify/ref_c116.h` from `verify/mame/` (`device_start` / `read` / `write` + `get_reg` +
  `namcos1_state::screen_update`, verbatim; the tilemap draw shim records the clip rectangle).
- Lockstep (`make full`): directed 65,161 clocks (every RAM / register lane, mirrors, full-screen window sweep, empty
  and inverted windows); 4 x 25 M window-heavy + 4 x 25 M random clocks = 200 M clocks, 3.17 G compares, 0 mismatches,
  0 coverage holes (16 bins; the 4 window-edge bins are the window runs' job).
- Mutants (`make mutants`): 21 / 21 caught, control passes.

## Open (owner)
1. x / y in MAME bitmap coordinates: the board maps its CUS27 counters onto them (CUS27 counters not traced yet).
2. Raster IRQ (reg 5 → /FIRQ): timing not traced; MAME has none.
3. Chips README row; Quartus 17 compile.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos1_chips/namco_c116/`).
Never edit `verify/mame/*` or `verify/ref_c116.h` by hand.
