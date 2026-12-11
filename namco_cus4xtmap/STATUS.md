# namco_cus4xtmap — STATUS

Updated 2026-12-03. **Bench-verified in simulation**; not in a core yet, not synthesised, not on hardware.

## Done / verified
- `rtl/namco_cus4xtmap.sv` (md5 482d2079). Lint clean (Verilator 4.204 `-Wall`, chip and tb_top); `fwdref.py` /
  `fwdref2.py` silent; `patkey.py` 0; t48sv `q17_check.py` 0.
- Bench (`verify/tb_cus4x.cpp`): reference = namco_cus4xtmap.cpp get_tile_info / init_scroll / set_offset ->
  tilemap.cpp effective_rowscroll / colscroll with the raw MAME `set_offset` numbers of namcos86 tilegen 0 / 1 and
  baraduke; the RTL gets the derived sx_n / sx_f / sy_n / sy_f. Per layer and pixel {rendered, pen, colour, priority}.
  Seeds 1-3 x 24 frames (each run = two of the three boards, a reset between): 0 mismatches, 0 late lines, 0 coverage
  holes (flipped and CRT-flipped frames, pen 7 pixels, all 8 priorities, ROM latency 6-60, writes to the missing
  registers 3 / 7 ignored).

- Mutants (`make mutants`, 12 frames seed 71 = baraduke + namcos86 tilegen 0): 26 / 26 caught, control passes. A first
  run was invalid: the control failed on coverage holes (the priority rotation reached only 6 of 8 values in 12 frames)
  -> the bench now steps both layers' priorities every frame (layer 1 four ahead). Left out (no real board shows them):
  sy_f / sy_n swapped (25 on every board), scanout line-tag checks (every pixel of a rendered line is written).

- Long seeds (the `make full` set, run one at a time): 8 x 60 frames, ROM latency 6-60 (seeds 1-5), 30-120 (6-7),
  6-200 (8): 0 mismatches, 0 late lines, 0 coverage holes each (7.6 M compares per seed).

## Open
- First user: NamcoSystem1's namcos86 board (2 instances, slots `cus4x_0` / `cus4x_1`); baraduke would be a third.
- Hardware.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos86_chips/namco_cus4xtmap/`).
