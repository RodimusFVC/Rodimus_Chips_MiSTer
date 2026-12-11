# namco_c123 — STATUS

Updated 2026-12-03. **Done in simulation** (chip bench + core frames vs MAME); not synthesised on its own (first
Quartus run = NamcoSystem1's next build), not on hardware.

## Done / verified
- `rtl/namco_c123.sv` (md5 34c7ba6c). Lint clean (Verilator 4.204 `-Wall`); `fwdref.py` silent; t48sv `q17_check.py` 0.
- Bench (`make full`): 8 x 60 frames, ROM latency 6-60 / 30-120 / 6-200, 16 reads in flight, flip on / off at random,
  a mid-run ROM reload + reset, every layer regularly on top: 0 mismatches, 0 late lines, 0 coverage holes.
- Late lines vs ROM path: 8 reads in flight keep up to ~75 clocks average latency, 16 to 6-200 (the core runs 16).
- crt_flip (CRT Flip: OSD Flip Screen / ROT180 sets): the bench toggles it between frames and compares the RTL pixel at
  (x, y) with the reference at (287 - x, 223 - y); `make full` 8 / 8 PASS with 22-38 mirrored frames per seed.
- Mutants (`make mutants`): 36 / 36 caught (incl. 7 flip and 5 crt_flip mutants), control passes.
- NamcoSystem1 core (pacmania attract, frames 60-900 every 60, sprites hidden in MAME by Lua): 15 / 15 frames
  pixel-identical to MAME's (11 with pictures, flipped screen).
- Found on the way: frame start at VBLANK rendered lines 0-3 before the game's VBLANK handler changed the scroll
  (MAME: whole frame with the new values) -> the frame now starts NL lines before the first visible line.

## Open
- 16-bit register form (namcos2 / namcofl / namconb1): not implemented.
- Hardware.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos1_chips/namco_c123/`).
