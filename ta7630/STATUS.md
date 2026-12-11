# ta7630 — STATUS

Updated 2026-12-02. **Definition of done met in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/ta7630.sv` (CH / W parameters, time-shared datapath), `rtl/ta7630_fleet.sv` (CH 4, W 18),
  `verify/pool_type_proposal.sv`.
- Reference `verify/ref_ta7630.h` (gen_ref.py, verbatim); `ref_selftest` 12 / 12; RTL table == MAME (`tables-check`).
- Lockstep (`make full`): 3 configurations, exhaustive (volume, input) + random, 0 mismatches. Mutants 16 / 16.
- Lint clean; fwdref silent; q17_check 0 findings.

## Open (owner)
1. Add `ta7630_i_t` / `_o_t` to the master `chip_pool_pkg.sv`.
2. Quartus 17 compile (expect 2 DSP, ~70-100 ALMs).
3. MAME's curve is an estimate and tone / balance are not modelled (REPORT "MAME model incomplete").

## Resume
`make -C verify selftest tables-check lint build quick full mutants`. Never edit `verify/mame/*`, `verify/ref_ta7630.h`
or the GENERATED table by hand (`make -C verify ref` / `tables` regenerate).
