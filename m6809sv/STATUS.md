# m6809sv status

## E / Q inputs for the E models (2026-12-02)

MC6809E / KONAMI1 now follow the board's E and Q levels (`e_in` / `q_in`; core `EXT_EQ`): each edge is one enable
and names its phase (Q rise 0, E rise 1, Q fall 2, E fall 3); the internal reset ends at the first E fall after the
pin goes high (Figure 6 cycle boundary). MC6809 keeps `cen4`. Bench `make EQ=1` drives E / Q from a free-running
quadrature counter (random phase at reset release, random gaps = pauses at any quarter). New quarter-resolution
checks (both builds): LIC / AVMA / BUSY change only on a Q-rise enable; interrupt lines changed between E rise and
Q fall must be taken on time (sampling at Q fall). Battery (plain / gaps / IRQ / SYNC-CWAI / HALT / KONAMI1 / TFR on
E / Q; plain / DMA / MRDY on `cen4`): 0 errors; ~3.9 M LIC/AVMA/BUSY changes, all at Q rise; ~195 k line changes
between E rise and Q fall, all on time. Two phase-mapping mutants: the old per-cycle checks missed both, the quarter
checks catch both. `cen4` results identical to before. Quartus: not rebuilt since this change.

## MC6809 / MC6809E / KONAMI1 (sim-verified 2026-12-02)

RTL md5 at the time of the runs below:
```
42ce0860 rtl/m6809sv_core.sv
6c31afa0 rtl/m6809sv.sv
781c1d4f rtl/gen/expand_6809.py
```

| Check | Result |
|---|---|
| MAME reference selftest (`verify/ref_selftest.cpp`, 6 devices) | 22 776 PASS, 0 FAIL |
| Datasheet flowchart vs MAME per-cycle bus (`verify/dscmp/`, every documented opcode, 24 indexed forms, branches taken / not, PSH / PUL / TFR / EXG postbytes, RTI E 0 / 1, IRQ / FIRQ / NMI / SYNC / CWAI) | 2 065 + 7 cases, 15 096 cycles: every cycle count and every real access agree; dead-cycle address differences K1-K6 / M1 named (below) |
| Lockstep MC6809E, 500 seeds x 200 000 instructions: random code (documented ops, every postbyte, every TFR / EXG pair on half the seeds), IRQ / FIRQ / NMI, SYNC / CWAI woken by the bench, HALT, DMA / BREQ, MRDY stretches, `cen4` gaps 0-3 | 100 000 000 instructions, 0 errors |
| ... datasheet bus check (address, R/W, dead cycles; interrupt entries, SYNC / CWAI waits, HALT, reset Figure 6) | 752 071 503 cycles, 0 bad |
| ... pins every cycle: LIC, AVMA, BUSY, BA, BS | 752 068 503 cycles, 0 bad |
| ... MAME check: every non-dummy access (address, R/W, written data), cycle counts, registers at every fetch | 502 637 719 accesses, 0 bad |
| ... interrupt entries / HALTs / DMA cycles / MRDY-stretched enables | 20 837 873 / 852 874 / 38 776 614 / 71 287 544, 0 bad |
| Lockstep KONAMI1 vs MAME `konami1`, 100 seeds x 200 000, same options | 20 000 000 instructions, 0 errors (147 M datasheet cycles, 98 M MAME accesses, 4 M interrupt entries) |
| Mutants: ROL V flag; D,R second dead-cycle address; KONAMI RTL against a plain bench | caught (register compare; datasheet bus check only, MAME is a dummy there; immediately) |
| Verilator 4.204 lint (`-Wall`, MC6809 / MC6809E / KONAMI1) | clean |
| Quartus 17 (owner build 2026-12-02, 96 MHz constraint, slow 1100 mV 100 C) | MC6809E 1 457 ALM / 356 reg, 98.3 MHz, +0.248 ns; KONAMI1 1 459 / 336, 98.6 MHz, +0.270 ns; MC6809 1 466 / 372, 94.5 MHz, -0.165 ns (MRDY made the cycle-end enable depend on the combinational dead-cycle decode: now uses the dead flag registered at the cycle start, lockstep with DMA / MRDY re-run 0 errors). Rebuild with that fix: MC6809 1 433 ALM / 373 reg, 91.2 MHz, -0.553 ns on a new path (`ir` -> 16-bit register select -> adder -> V flag); the 16-bit add / compare now takes registered selects (`r16sel_q`, `a16_add_q`: ir / pg change only at a fetch cycle end, the result is taken >= 4 clk later), lockstep re-run in every mode (plain, gaps, IRQ, SYNC / CWAI, HALT, DMA / BREQ, MRDY, KONAMI1, all-register TFR / EXG): 0 errors. Rebuild 22:36-22:42: MC6809 1 484 ALM, 100.0 MHz, +0.416 ns; MC6809E 1 482, 101.1 MHz, +0.525 ns; KONAMI1 1 471, 99.3 MHz, +0.341 ns: all meet 96 MHz; **mc6809is reference 1 495 ALM / 426 reg, 77.8 MHz, -2.443 ns**. First tries: Quartus front-end crash on a nested `case` in a function (AVMA look-ahead) — rewritten as `always_comb` |
| Schwotzer `cputest` (real EF6809P), Williams emulator test | not run: needs a 6809 assembler (lwtools / asm6809), not installed |

Bugs the lockstep found and fixed: `,R` postbyte EA; DMA self-refresh counter cleared one cycle late. (Bench bugs found
on the way: patching on a stale fetch cycle, K5 keyed on an overwritten opcode byte, DMA pin changed in the E-fall race.)

## Where m6809sv and MAME differ (m6809sv follows the documents; #unverified on silicon)

Dead-cycle addresses (MAME's real accesses all agree): K1 RMW middle cycle `$FFFF` (MAME: PC); K2 16-bit arithmetic
last cycle `$FFFF` (PC); K3 n8,R second cycle `$FFFF` (PC); K4 JSR "DC @ EA" (PC); K5 RTS last cycle `$FFFF` (MAME reads
S); K6 TSTA / TSTB execute cycle NNNN+1 (`$FFFF`); M1 BSR / LBSR "DC @ Sub. Dest." on Motorola parts (MAME follows
Hitachi: `$FFFF`). Full table: `verify/dscmp/README.md`.
Flowchart error taken (all models): the "DC @ NNNN+4(5)" box of 16-bit / D / PC16 / [ext] indexed is `$FFFF` — Motorola's
own MC6809E Figure 12 prints `$FFFF` there, as do the Hitachi chart and MAME.
Timing MAME does not model: interrupt / HALT lines sampled at Q fall + one synchronising cycle (Figures 7-9, 16); SYNC
wake / last cycle (BA low, bus floating), Note 2; reset = three `$FFFE` cycles after release + vector (MAME: 4-cycle
fetch); LIC / AVMA / BUSY (6809E Figures 7-9, 11-12, 16); DMA / BREQ and MRDY (MC6809 Figures 12-14).
NMI arming: any write to S (Figure 14 "MPU write to SP") — LDS, LEAS, TFR / EXG to S, PULU S; MAME only LDS / LEAS / TFR.
BUSY on immediate 16-bit operands: off (pin text names memory operands; #unverified).

## Open

- MC6809 revision: recompile after the MRDY enable-path fix (expected to meet 96 MHz like MC6809E).
- `cputest` / Williams test: need an assembler (ask: lwtools or asm6809).
- Undocumented opcodes (MAME's XNC / XDEC / XCLR are in the ALU; $14 / $15 / $18 / $38 / $3E, store-immediate, $10 / $11 chains and
  illegal postbytes run but are not checked); RESET during a run; MRDY on the reset cycles.
- Fleet: Namco6809 (3 x MC6809E) HW-confirmed 2026-12-03. Qix (data + video MC6809E) swapped 2026-12-03, sim only:
  shadow clean in Qix / Kram; Zoo Keeper = the SYNC / CWAI wake one cycle sooner (as Gaplus). HW-accepted 2026-12-03.

## Next

HD6309 / HD6309E (emulation mode with the Hitachi chart, native mode, extra instructions, traps); m6800sv 6801 / 6803
(Irem1), 6301 / 63701 (Sky Kid).
