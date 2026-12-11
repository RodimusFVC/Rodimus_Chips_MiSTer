# namcos1_sprite — STATUS

Updated 2026-12-03. **Done in simulation** (chip bench + core frames vs MAME); not synthesised on its own (first
Quartus run = NamcoSystem1's next build), not on hardware.

## Done / verified
- `rtl/namcos1_sprite.sv` (md5 3f549ab2). Lint clean (Verilator 4.204 `-Wall`); `fwdref.py` silent; t48sv `q17_check.py` 0.
- Bench (`make full`): 8 x 60 frames, ROM latency 6-60 / 30-120 / 6-200, 16 rows in flight; random lists (light /
  dense / all 32 x 32 / full 127), flip toggling, shadow_en on / off, shadow-heavy frames, random tile picture, a
  mid-run reset: 0 mismatches (3.7 M pixels), 0 copy errors, 0 late lines, 0 coverage holes.
- Worst case (`SPRPILE=1`: 127 sprites of 32 x 32 on the same 32 lines, ~140 ROM rows a line): 0 late lines at
  latency 6-60 / 30-120 / 6-200.
- crt_flip (CRT Flip): toggled in VBLANK; the bench feeds the mirrored tile pixel and compares with the reference at
  (287 - x, 223 - y); `make full` 8 / 8 PASS with mirrored frames on every seed.
- Mutants (`make mutants`): 36 / 36 caught (5 crt_flip mutants), control passes (one equivalent mutant found and its redundant test removed).
- NamcoSystem1 core, pacmania attract 1800 frames (every 30th) vs MAME with sprites: 59 / 60 pixel-identical; the
  other = a frame the game itself dropped in sim (CPU ROM stalls, below), not a drawing difference.

## Found on the way
- drawgfx's priority ops OR bit 31 into the mask: the first sprite pixel at a position wins (entry 126 is in front),
  shadows close only to shadows. Modelled exactly (per-pixel first-normal + shadow-max state).

## Open
- namcos86 / baraduke use: bank rule and priority mapping are board-side; not run.
- Hardware.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos1_chips/namcos1_sprite/`).
