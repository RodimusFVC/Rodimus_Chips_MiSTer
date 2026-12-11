# sega68k_decrypt — verification report

Run 2026-11-26 on the laptop, Verilator 4.204, g++. No Quartus run, no hardware.
`rtl/sega68k_decrypt.sv` md5 `8adf49f0`. The wrapper instances `fd1089` and `fd1094` from their own folders (nothing
copied). Bench output: `/Work/Projects/verilator_local_files/sega68k_decrypt/` (scratch).

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, wrapper at EXTRA_STAGE 0 and 1, and `tb_top` | clean |
| `fwdref.py` on the wrapper | silent |
| Equivalence, EXTRA_STAGE 0 (LATENCY 2) | **0 mismatches**, 96 M clocks, 83,561,472 outputs compared |
| Equivalence, EXTRA_STAGE 1 (LATENCY 3) | **0 mismatches**, 96 M clocks, 83,561,430 outputs compared |
| Mutation controls (14 single-point bugs × both latencies where the code is live) | **27 / 27 builds caught** |
| Quartus 17 compile / hardware | not yet |

### Outputs compared (both latencies together)

| Chip value | Compared |
|---|---:|
| 0 (none, pass-through) | 21,146,154 |
| 1 / 2 (FD1089A / B) | 29,808,982 |
| 3 (FD1094) | 32,606,336 |

Skipped by the contract checker (accesses the caller rules forbid): op-rule 11,424,286, not-ready 1,014,098.
3.58 M FD1094 events; 11.99 M chip changes in the per-clock job.

## Method

The reference is the two chips themselves, instanced directly and each driven exactly per its own README contract:
one `fd1094` plus two ping-pong `fd1089`s, each with its own key port. Every clock the bench compares the wrapper's
`dout`, `key_a`, `ready`, FD1094 `state` and `irq` against them.

Six jobs: random traffic; a new `chip` value every clock; dense events (160 k clocks with all three FD1094 events at
once); `op` toggling every clock; 68000-like held bus cycles; frequent resets with new keys.

Mutants not built because they are equivalent by construction: FD1094 `enable` stuck at 1, and chip 3 reaching the
FD1089 as 3.

## Rerun

`make -C verify lint run0 run1 mutants` (about 70 s per latency).
