# m6809sv / verify / dscmp — datasheet flowchart vs MAME, cycle by cycle

Checks the transcription of the MC6809 cycle-by-cycle flowchart (`../datasheet/mc6809_cycles.txt`, machine form
`../../rtl/gen/expand_6809.py`) against MAME's per-cycle bus (`../m6809_ref.h`, MC6809E device), before any RTL.

| file | what |
|---|---|
| `mame_bus_dump.cpp` | runs cases (stdin, one per line: registers, memory, steps, input lines) on the MAME reference, prints every bus access with its cycle stamp |
| `ds_vs_mame.py` | builds the cases, expands the datasheet's symbolic cycles to concrete addresses with the same setup, runs the dumper, compares (address, R/W) per cycle; exits 1 on any difference that is not a named known one |

Run (also `make dscmp` in `..`):
```
g++ -std=c++20 -O2 -Wall -o $OUT/mame_bus_dump mame_bus_dump.cpp
python3 -B -I ds_vs_mame.py $OUT/mame_bus_dump [--style motorola|hitachi] [--show N] [--only MNEM]
```

Cases: every documented opcode of pages 0 / $10 / $11 (from `../cycles_6809.csv`); indexed opcodes with 24 postbyte
forms each (every form, direct and indirect, plus Y / U / S variants on LDA); Bcc / LBcc with all 16 NZVC values
(taken and not taken); PSH / PUL with 6 postbytes; TFR / EXG with 4; RTI with E clear / set; SWI / SWI2 / SWI3; plus
7 whole-sequence cases: IRQ, FIRQ, NMI entry, SYNC woken by IRQ / FIRQ / masked IRQ, CWAI.  Undocumented opcodes (40) are
not compared (MAME's own behaviour is the only source).

## Result 2026-12-02

`style motorola: 2065 cases, 2065 match, 0 FAIL; 15096 datasheet cycles; interrupt / SYNC / CWAI 7 / 7` — same for
`--style hitachi` and `--style flowchart`.  **Every cycle count and every real (non-dummy) access agree.**  Mutation check: moving one dead cycle
(ABX) and dropping one cycle (,R++) gives 234 FAIL, exit 1.

MAME's dummy-cycle addresses differ from **both** manufacturers' charts in these places (datasheet = what m6809sv does;
none verified on silicon, #unverified):

| | datasheet (Motorola and Hitachi) | MAME | cycles in the run |
|---|---|---|---|
| K1 | RMW (ASL..TST-less read-modify-write) middle cycle: DC @ FFFF | dummy read of PC | 312 |
| K2 | ADDD / SUBD / CMPx last cycle: DC @ FFFF | dummy read of PC | 189 |
| K3 | 8-bit offset,R second cycle: DC @ FFFF | dummy read of PC | 117 |
| K4 | JSR "DC @ EA" (subroutine address) | dummy read of PC | 26 |
| K5 | RTS last cycle: DC @ FFFF | real read at S | 1 |
| K6 | TSTA / TSTB execute cycle: DC @ NNNN+1 | dummy read of FFFF | 2 |

Where the two charts differ, MAME follows Hitachi:

| | Motorola MC6809 / MC6809E | Hitachi HD6309 (and MAME) | m6809sv |
|---|---|---|---|
| M1 | BSR / LBSR: DC @ subroutine address (flowchart AND the LBSR worked example) | DC @ FFFF (chart AND its LBSR example) | by MODEL: Motorola parts / KONAMI1 = Sub, HD6309 = FFFF |
| F1 | 16-bit offset / D,R / PC 16-bit / [extended]: flowchart box "DC @ NNNN+4(5)" | DC @ FFFF | FFFF for every MODEL: Motorola's own MC6809E **Figure 12** (BUSY timing, ASL [extended indirect], p. 3-278) prints `$FFFF` in that cycle -> flowchart box taken as a documentation error (#unverified) |

Figure 12 also prints `$FFFF` in the RMW middle cycle (supports the charts against MAME's K1).
`--style motorola` (default) / `hitachi` = what m6809sv implements; `--style flowchart` = Figure 18 exactly as printed
(F1 then counts 407 cycles of known difference).

Also known, not compared here: MAME's reset fetch is `FFFF, FFFE, FFFF, FFFF` (4 cycles) where Figure 6 gives three
`FFFE` cycles after RESET rises, then vector `FFFE`, `FFFF`, a VMA cycle; MAME has no interrupt-line timing (Q-fall
sampling, one-cycle synchroniser, IRQ held 3 cycles to be taken from SYNC: Figure 17 Note 2) — those come from the
datasheet only.

Sources: `../datasheet/mc6809_cycles.txt` (cross-checks section); Hitachi 1987 U70-B data book Figure 19 (HD6309),
in `Rodimus_Chips_MiSTer/Claude/m6809sv/docs/`.  Written 2026-12-02.
