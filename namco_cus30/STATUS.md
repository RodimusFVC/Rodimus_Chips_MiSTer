# namco_cus30 — STATUS

Updated 2026-12-02. **Done in simulation**; not synthesised on its own (first Quartus run = NamcoSystem1's next build),
not on hardware.

## Done / verified
- `rtl/namco_cus30.sv` (md5 d32c5c20). Lint clean (Verilator 4.204 `-Wall`); `fwdref.py` / `fwdref2.py` silent; t48sv
  `q17_check.py` 0 findings.
- Reference `verify/ref_cus30.h` from `gen_ref.py` (INTERNAL_RATE, device_clock_changed, waveform_r,
  namco_update_one, cus30_w, cus30_r, sound_stream_update + the header's struct / members, verbatim).
- Lockstep (`make full`): directed 162 k clocks (4 modes: stereo / mono x 12 / 24 kHz), 8 x 3 M random samples =
  24 M samples, 3.53 G clocks, 30.3 M compares, 0 mismatches, 0 / 19 coverage holes per run (noise steps / flips /
  output, mono right-only hold, register +5 reads, every memory region read and written, power cycles, cen spacing
  3-40 clocks).
- Mutants (`make mutants`): 28 / 28 caught, control passes.
- Bus writes are applied between samples in the bench (the reference applies a write at a sample boundary); in a core
  a write landing mid-sample reaches the not-yet-stepped voices of that sample (at most one 5.2 us sample earlier).

## Open
- Hardware: the ghost-eaten noise in Pac-Mania (NamcoSystem1) is the first HW check.

## Resume
`make -C verify lint build quick full mutants` (build output `/Work/Projects/verilator_local_files/namcos1_chips/namco_cus30/`).
Never edit `verify/mame/*` or `verify/ref_cus30.h` by hand.
