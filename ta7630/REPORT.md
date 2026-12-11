# ta7630 — REPORT

Date 2026-12-02. Reference: MAME `ta7630_device` (`ta7630.cpp` md5 e29136b4..., `ta7630.h` md5 643a2846...),
extracted verbatim by `verify/gen_ref.py` (class + 4 member functions) behind a small shim. Tools: Verilator 4.204,
g++ 16.2. **Sim-verified, not yet in Quartus / HW.**

## Reference selftest (`make selftest`)

12 / 12 checks against values worked out by hand from the source (0 dB at 15, -1.5 / -3.125 / -4.875 / -15.5 /
-35.625 dB, `value & 0xf`, ALL_OUTPUTS vs one output, gain stored as float). `make tables-check`: the RTL's gain table
equals the one MAME's code produces.

## Lockstep (`make full`, one process at a time)

| | |
|---|---|
| configurations | a = CH 4 / W 18 (fleet wrapper), b = CH 1 / W 16, c = CH 3 / W 19 |
| runs | 15 (per configuration: exhaustive + 4 random x 20 M clocks), **0 failed** |
| clocks / channel samples | 253,631,623 / 253,150,519 (whole output vector + round-robin counter compared every clock) |
| exhaustive pairs | 13,631,488 = every volume 0-15 x every input value (2^18 + 2^16 + 2^19 per volume) |
| volume changes / resets | 24,895,915 (single channel via `set_channel_volume`, all via `set_device_volume`) / 481,104 |
| **mismatches** | **0** |

## Mutants (`make mutants`, configuration a)

16 single-point RTL bugs (truncation instead of rounding, unsigned multiply, a table mantissa LSB, a table shift, unity
shift, vol-0 mantissa, product slice / result slice off by one, power-of-two off by one, channel tag skipping a stage,
shift taken from the wrong stage, volume / input selected from the wrong stage, counter wrap, reset keeping outputs /
counter): **16 / 16 caught**, control passes. Log: `.../ta7630/mutants.txt`.

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/ta7630.sv` at CH / W = 4 / 18, 1 / 16, 3 / 19, 16 / 2; `verify/tb_top.sv`;
  `rtl/ta7630_fleet.sv` against `verify/scratch/chip_pool_pkg.sv` (master package + proposal): clean.
* `fwdref.py`: prints nothing. `q17_check.py`: 0 findings.

## Not measured

No Quartus run (owner compiles). Estimate for the fleet configuration (CH 4, W 18): 2 DSP blocks (18 x 25 product in
27 x 27 mode; 21 x 9 power-of-two multiply in 27 x 27 mode), ~70-100 ALMs (4:1 input / volume select, 16-entry table,
rounding adder, output enables), ~170 registers (72 of them the outputs), 0 M10K. One DSP-free alternative (variable
shift in logic) would cost ~40 more ALMs; the DSPs are the cheaper resource on the 5CSEBA6 for an ALM-tight core.

## MAME model incomplete (recorded, not blocking)

* The 16-step volume curve is MAME's estimate ("1.50 dB step (at least, maybe more)"); the real TA7630P has a
  continuous DC-controlled volume, driven on these boards by the 4-bit latch through a resistor network. Not verified
  against hardware or a datasheet.
* Balance, bass and treble are not modelled in MAME (TODO in its source); the boards' bass / treble writes
  (buggychl `port_b_w`, flstory `sound_control_3_w`) do nothing there, and nothing here.
* The chip follows MAME. A hardware-accurate curve / tone filter would be a later, owner-approved change.
