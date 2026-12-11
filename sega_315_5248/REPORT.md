# sega_315_5248 — REPORT

Date 2026-11-27. Reference: MAME `sega_315_5248_multiplier_device` (`segaic16_m.cpp` md5 a6d952a7..., `segaic16_m.h`
md5 b6bf54d0...), extracted verbatim by `verify/gen_ref.py` (class + 5 member functions) behind a small shim.
Tools: Verilator 4.204, g++ 16.2.

## Reference selftest (`make selftest`)

18 / 18 checks of the generated reference against values worked out by hand from the source (reset, `min * min`,
`-1 * 1`, `max * min`, `max * max`, offset 2 / 3 aliasing, byte lanes, offset wrap, reset).

## Lockstep (`make full`, 16 processes, ~2 min)

| | |
|---|---|
| runs | 82 (directed x 2, exhaustive x 64 chunks, random x 16), **0 failed** |
| clocks | 4,359,064,404 |
| writes | 4,339,736,058 |
| resets | 128,376 |
| operand pairs | 4,294,976,512 (all **4,294,967,296** X / Y pairs exhaustively, plus directed) |
| read values compared | 8,846,323,024 (offsets 2 and 3 for every exhaustive pair; all four offsets after every directed / random clock) |
| **mismatches** | **0** |

Directed: every pair of 48 edge values (`0000`, `0001`, `7FFF`, `8000`, `8001`, `FFFF`, `00FF`, `FF00`, `4000`, `C000`, ...)
written through offsets 0 / 1 and again through the aliases 2 / 3, random byte-lane writes, resets (also with a write in
the same clock), back-to-back write-then-read. Random: 4 M clocks x 16 seeds, 70 % writes (offset 0-3, word or single
byte lane, edge-biased data), idle clocks, resets.

## Mutants (`make mutants`)

14 single-point RTL bugs (unsigned multiply, X zero-extended, high word shifted by 15, low word shifted by 1, offset 2
returning the low word, offset 1 returning X, offset 2 writing Y, X upper lane on LDS, Y upper lane ignoring `be`,
X lower lane from D15-D8, reset keeping Y, reset ignored, write without strobe, high word rounding negatives):
**14 / 14 caught**, control (unmodified) passes. Log: `.../sega_315_5248/mutants.txt`.

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/sega_315_5248.sv`, `verify/tb_top.sv`, `rtl/sega_315_5248_fleet.sv` (against
  `verify/scratch/chip_pool_pkg.sv` = master package + `pool_type_proposal.sv`): clean.
* `python3 -B -I RodimusCoresMaster_MiSTer/tools/fwdref.py` on the RTL and wrapper: prints nothing.
* The master `tools/` has no Quartus-17 checker; `t48sv/verify/lint/q17_check.py` (fleet experience list): 0 findings.

## Not measured

No Quartus run (owner compiles). Expected: 1 DSP block (18 x 18 signed), 32 registers, ~20 ALMs for the 4:1 x 16 read
mux and the write enables.
