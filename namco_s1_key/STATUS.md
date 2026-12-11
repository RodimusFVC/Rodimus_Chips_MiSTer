# namco_s1_key — STATUS

Updated 2026-12-02. **Done in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/namco_s1_key.sv`. Lint clean (Verilator 4.204 `-Wall`); `fwdref.py` silent; t48sv `q17_check.py` 0 findings
  (a size cast it flagged was removed).
- Reference `verify/ref_key.h` from `verify/mame/namcos1_m.cpp`: the six key handlers, `machine_reset`, `driver_init`,
  `key_type_1/2/3_init` and all 22 `init_<game>()`, verbatim.
- Lockstep (`make full`, final RTL): 8 seeds x (22 game configs x 1 M accesses + 64 synthetic type-3 configs through
  MAME's own `key_type_3_init` x 125 k) = 240 M accesses, 7.08 G clocks, 60.3 G compares, 0 mismatches, 0 / 17
  coverage holes. CPU-like access spacing 17-40 clocks, resets; busy low at every read.
- Mutants: 27 / 27 caught, control passes.

## Open (owner)
1. Type-3 RNG value on the real chip (MAME: `machine().rand()`).
2. Chips README row; Quartus 17 compile.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos1_chips/namco_s1_key/`).
Never edit `verify/mame/*` or `verify/ref_key.h` by hand.
