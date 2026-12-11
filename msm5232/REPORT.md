# msm5232 — REPORT

Date 2026-12-03. Reference: MAME `msm5232_device` (`msm5232.cpp` md5 385aabdc..., `msm5232.h` md5 a3e173c7...),
compiled unchanged behind `verify/shim/`. Tools: Verilator 4.204, g++ 16.2. **Sim-verified, not yet in Quartus / HW.**

## Reference selftest (`make selftest`)

33 / 33 checks against values worked out by hand from MAME's source: SR / update step / noise step, reset state
(pitch 0, ROM 506 / 7, release -> idle), first attack step from eg 0 (Q = 35,548,519, n = 285, counter 76,481), VT
transition (ARM 0), key off -> release / decay, ARM re-attack, EN masks, first LFSR step (0x12000, one level change),
noise mode keeps the pitch, GATE on / off, and the source's claim of exactly 440 Hz on 8' at 2,119,040 Hz, pitch 0x21.

`make tables-check`: the RTL's default parameters (2 MHz, 1 uF x 8) and the pitch ROM equal what MAME's code produces.
`gen_tables` proves every per-board constant exhaustively: for each voice, each of the 3 resistors and each of the 6
duty shifts, `floor(D * (K << (5 - k)) / 2^(FSH + 5)) == (int)(D / rate)` (MAME's own double division) for every D in
0..32768, and that every rate MAME can select is the base rate x 2^k exactly.

## Lockstep (`make full`, one process at a time)

| | |
|---|---|
| configurations | a = 2 MHz, 1 uF x 8 (RTL defaults, all Taito users); b = 6.144 MHz, 0.47 uF x 8 (NB 10, KW 42); c = 2,000,003 Hz, 1 uF / 2.2 uF per group (US 4095, per-voice constants) |
| runs | 33 (music / chaos / edge at clk / ce 14, 24 and 14-30 with jitter; env at 14 and 14-30 jitter; per configuration), **0 failed** |
| samples | 46,000,175 (11 outputs + whole state compared at every one) |
| clocks | 14,208,189,274 (GATE compared every clk) |
| writes / soft resets | 17,799,719 / 501,902 |
| envelope divisions taken | 251,759,219 |
| compares | 21,200,215,874 |
| **mismatches** | **0** |
| max computation (tick to `sample_ce`) | 210 clk (bound 8 x (17 + NB) + 3 = 211 at NB 9, 219 at NB 10) |
| coverage | 58 / 58 bins hit, **0 holes** |

Coverage bins (from MAME's side, so a hole = stimulus never reached that behaviour): attack steps at every attack
index 0-7, decay steps at every decay index 0-15, release steps, attack -> decay (VT), decay -> idle, release -> idle,
ARM re-attack, key on from idle / attack / decay / release, key off with ARM 0 / 1, eg reaching 32768 and 0, attack held
at full (ARM 1), 0 / 1 / 2 / 3 tone-counter steps in one sample, noise-mode voices sounding, LFSR level changes, GATE
toggles, writes to the ignored offsets E / F, soft reset with voices sounding, every output 0-9 non-zero, noise output 1.
The per-run counts are in `.../msm5232/full_results.txt`.

## Mutants (`make mutants`)

41 single-point RTL bugs over the envelope (duty map, resistor selection, release rate, K shift, quotient slice, the
`<= 0` test, divisor, n off by one up / down, counter reload, attack clamp, VT threshold, VT with ARM, idle
transition, decay clamp), keys / registers (key-off ARM, noise threshold, noise key keeping the pitch, ARM re-attack
source / span, soft reset section / LFSR, rate registers per group / width, power-on section), tone generator
(footage bit floor, 16' bit, loop condition, final subtract, period halving, noise-mode bit order), outputs (product
shift, solo shift, enable bits), noise LFSR (tap, level-change count), bus (GATE, last-clk latch, tick phase), and the
per-voice constant / update-step paths (configuration c): **40 / 41 caught**, both controls pass.
Log: `.../msm5232/mutants.txt`.

The survivor `decay_no_zero_clamp` (no clamp of `eg - n` at 0 in decay / release) is an **equivalent mutant for every
reachable board**: n > eg needs n >= 2, i.e. Q >= SR, i.e. eg >= SR x rate; then n is about eg / (SR x rate) + 1 <= eg
because the smallest decay / release rate x SR (R52 at duty 1) is 2,305 (config a) / 1,083 (config b), far above 1. It would
only be reachable with a capacitor around 0.1 nF. The clamp stays in the RTL (MAME has it).

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/msm5232.sv` with the a / b / c parameters (QLOG2 3 and 4),
  `verify/tb_top.sv`, `rtl/msm5232_fleet.sv` against `verify/scratch/chip_pool_pkg.sv` (master package + proposal):
  clean.
* `fwdref.py`: prints nothing. `q17_check.py`: 0 findings.

## Not measured

No Quartus run (owner compiles). Estimate (configuration a): **~600-800 ALMs**, ~600-800 registers (the largest
groups: TG accumulators 4 x 22, group sums 10 x 14, output registers 141, working voice copy ~75), 5 MLAB LABs (voice
RAM 8 x 72, event queue 8 x 15), 0 M10K, 3 DSP blocks (16 x 45 envelope product in two, 18 x 12 output product in
one). Optimisation candidates if the core is tight (each needs the campaign + mutants again): drop the output
registers (hold the group sums double-buffered), share the TG accumulators with the group sums, keep only the 26 used
product bits explicitly, serialise the four footage accumulations.

## Differences from the standard / MAME, and open points

* **Licence:** MAME's `msm5232.cpp` is GPL-2.0+. The folder is therefore GPL-2.0-or-later (`LICENSE`), unlike the
  BSD-3 chips. Owner decision whether that is acceptable for the fleet.
* **Run-time clock change** (`set_clock`, Alpha Denshi 59MC07 board only) is not supported: SR / US / NSTEP / K are
  per-board parameters. Supporting it would need the constants for every clock the adjuster can select.
* **MAME's envelope is a model**: resistor values are guesswork in MAME's source (870 / 17,400 / 101,000 Ohm chosen to
  give 2 / 40 / 250 ms at 1 uF); the capacitors are "1 uF, not verified" on most boards (verified on flstory / 40love).
  The chip follows MAME exactly, including its double-precision arithmetic.
* **`noise_clocks`**: MAME's counter is a full `int`; only bits 3..0 are ever read, so the chip keeps 4 bits and the
  bench compares `& 15`. The voices' GF bits 0-6 are kept and compared although MAME never reads them.
* **Bus contract**: >= 32 clk between writes (queue of 8); clk / ce >= 14. Met by every fleet user (Taito: 24).
