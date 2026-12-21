# mm5837 — verification report

Written 2026-12-18. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/mm5837/`). Verilator 4.204.

**"Exact" here means:** after every clock, `out` equals the value MAME's `mm5837_source::clock()` last returned (1 after
reset) and the low 17 bits of `m_shift` equal the RTL's shift register, for any pattern of `ce` and `rst`. The shift
*rate* (VDD dependence) is outside the chip: `ce` is the core's.

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall` (SELRANGE / WIDTH not suppressed, no lint_off) | clean, no warnings |
| `fwdref.py rtl/mm5837.sv` | prints nothing |
| `grep -rnE 'for *\( *genvar\|\+\+' rtl`, `grep -rn SYNTHESIS rtl` | print nothing |
| Lockstep (period walk + 8 seeds x 25 M random clocks) | **0 divergences**, 201,487,225 clocks, 66,194,220 shifts, 3,200 resets (2026-12-18) |
| Mutation controls (11 single-bug RTL copies) | 11 caught, 0 survivors |

## Method

1. **Reference.** `mm5837_ref.h` is a line-for-line transcription of `mm5837_source` (`reset`, `clock`, `frequency`) from
   `mm5837.h` (md5 68fc8833; `mm5837.cpp` 6efb0ab5 only wraps it in a timer / stream device). `m_shift` is a `u32` that
   is never masked, as in MAME; the bench compares its low 17 bits.
2. **Lockstep.** `tb_mm5837.cpp` drives `rst` / `ce` identically into both, compares `out` and the shift register every clk.
3. **Stimulus.** (a) period walk: from reset `ce` every clk until the reference is back at `0x1ffff` and three more full
   sequences; (b) random: blocks of 10 k - 410 k clks with `ce` every clk / every N / random density p / 50 % / 0.1 %,
   random resets (also with `ce` on the reset clk: reset wins, mutant `ce_priority`).

## What is covered

Period walk: back at `0x1ffff` after **131071** shifts through **131071 distinct states, none all-zero** (bitmap over the whole
sequence), then 3 more sequences. Random: 66 M shifts, output ones 50.0 %, 316 returns to the reset state, 3.2 k resets, all-zero
state visited 0 times.

## The rig can fail

`run_mutants.py` (single-bug copies under the build dir, directed + 2 M random clocks): tap 14 moved / dropped, tap 17 moved /
dropped, reset value, output bit, `ce` ignored, `rst` ignored, shift direction, reset-vs-ce priority, feedback inverted.
11 caught, 0 survive.

## Divergences

Target 0, result **0**. Random seeds 1..8.

## Not reproduced / differences from MAME

- **`zero` term not implemented** (`zero = (m_shift == 0)` XORed into the feedback). MAME's `m_shift` is a never-masked `u32` (so
  `== 0` needs 32 zero bits) and the LFSR's 17-bit window is never all-zero from the reset state; the period walk proves the
  17-bit sequence from `0x1ffff` visits 131071 distinct non-zero states. The term is dead logic in MAME and omitted here
  (a 17-input NOR saved). MAME's remark of a 131072-clock cycle in the `frequency()` comment is the loose version of 131071.
- **Rate** (`frequency()`), `set_vdd`, the timer and stream wrappers, `emu_fatalerror` range checks: not in the RTL; table in the
  README. The output polarity is MAME's (`BIT(m_shift, 16)`, 1 / 0; the stream device maps it to 1.0 / 0.0).
- No datasheet in the repo: no datasheet rule applied.

## Proposed pool structs (for the master; not added by this run)

```systemverilog
typedef struct packed {
    logic ce;                         // one pulse per shift clock
} mm5837_i_t;

typedef struct packed {
    logic out;
} mm5837_o_t;
```

## Resource notes

Not synthesised (no Quartus here). 17 flip-flops, one 2-input XOR, no RAM.

## Run

```
make -C verify            # lint, build, run all suites (about 3 s)
python3 -B -I verify/run_mutants.py
$OUT/obj/Vmm5837 [all|period|random|freq] [--seed S] [--cycles N] [--seeds K]
```
