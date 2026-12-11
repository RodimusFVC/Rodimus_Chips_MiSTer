# mc68705p3 — REPORT

## 2026-12-10: R3 superset (md5 `c8b2cbb6`)

| Run | Reference | Steps | Mismatches | Opcode executions (min) | Mutants |
|---|---|---|---|---|---|
| `make full` (P3 / P5 regression) | `m68705p5_device`, `m68705p3_device` | 108,280,327 | 0 | 192,830 | 34 / 34 |
| `make full-r3` | `m68705r3_device` | 108,280,327 | 0 | 185,645 | 11 / 11 (R3 set) |

The R3 bench drives port D and the four A/D inputs at random and spreads direct-page operands over $00-$0F (P3 $00-$0B)
so random programs hit $003 / $00A / $00E / $00F; MISC and the ACR MUX are compared at every step start. Bootstrap
area ($F80-$FF7): MAME's region is filled from the loaded image, as for the P3.

## 2026-11-27

Date 2026-11-27. RTL `rtl/mc68705p3.sv` md5 `2da567a8` (replaces `80eaf616`; none of its code kept).

Reference: MAME `m68705p5_device` / `m68705p3_device`:

| File | md5 |
|---|---|
| m6805.cpp | 0e922f20 |
| m6805.h | 662bcef5 |
| m6805defs.h | 45d2ce32 |
| 6805ops.hxx | 6b821ac5 |
| m68705.cpp | 74795893 |
| m68705.h | 67f00ee6 |

`verify/gen_ref.py` extracts these verbatim (class declarations, 47 functions: 8 from m6805.cpp, 39 from m68705.cpp;
the opcode and cycle tables; all of 6805ops.hxx and m6805defs.h) behind a shim: an address-map recorder, devcb stubs,
and a `set_input_line` queue applied after each iteration as in `diexec.cpp`. MAME's own `internal_map()` builds the
reference bus. Tools: Verilator 4.204, g++ 16.

## Lockstep (`make -C verify full`, 20 processes, 2 min)

- **Steps:** 108,280,327 (directed 5,880,327; every-opcode sweep 38,400,000; random programs 64,000,000);
  27,070,075 against the P3 reference, the rest P5.
- **Mismatches: 0.**
- **Compared at every step start:** A, X, CC (8 bits), PC (16 bits), SP, all 112 RAM bytes, port latches and DDRs, the
  7 output buses, TDR, TCR, prescaler, divisor, source, timer option, PCR, /IRQ request and line, timer request and line.
- **Compared per step:** the cycle count; every bus write with address, data and machine cycle (54,206,854 writes);
  the `pa_wr_stb` count (873,446).
- **Opcodes:** all 256 (illegal ones and $8E / $8F / $42 included) at least 198,842 times (min $81), max 3,586,714.
  Per-opcode table: `build/full_results.txt`.
- **Clock:** 3..16 clk per oscillator period, fixed and jittered; 17.4 G clk simulated.

## Interrupt coverage

- /IRQ entries 2,001,165, of which 716,287 taken after the line was already released; masked /IRQ requests with the
  line already released: 19,211,904 steps; timer entries 1,450,438.
- Priority: /IRQ and timer pending together 425,611; SWI executed with a masked request pending 2,006,386; interrupt
  taken in place of the SWI at PC 23,116.
- /IRQ edges 14,015,966; steps with a 1-clk pulse 2,363,178; steps with two or more edges 3,338,199; edges on a step's
  first clk 1,087,075, on its last clk 152,209; all 4 oscillator phases, on both ce and non-ce clks.
- Directed: /IRQ asserted at every clk of an entry-length window and released at every later clk, for P = 3..6.
- Taito SJ-shaped scenario: TCR $07, TDR $80, LATCH-mode /IRQ (a host write asserts it, the 68LRD PB1 rising edge
  releases it), including the MCU reading via 68LRD before taking the interrupt.
- BIL / BIH: 286,947 executions with the line asserted, 639,403 released. Resets 5,652 (2,361 with the timer line
  asserted across the reset).

## Timer coverage

Both TCR-programmed and MOR-fixed timers, every prescaler (/1 to /128) and every source (internal clock, clock and pin,
pin, off), each combination 0.6 M to 9.0 M steps. Zero crossings 1,211,682 (388,627 at /1 down to 1,586 at MOR /128;
table in `full_results.txt`). Directed D1: every setup x TIM with TDR 1 / 2 / $80 / $FF / 0 and the prescaler-clear bit.

## Selftest

59 / 59 checks against values worked out by hand from MAME's source: cycle counts (incl. the 20-cycle copy loop), reset
state, illegal opcodes, the /IRQ latch after release, no re-entry on a held line, the timer carry after reset, TCR in
both setup modes, the level timer request, TDR 0 = 256, DDR and PCR reads, the 16-bit PC push, RTI loading CC, BRCLR's
C flag, SBC, ADD's half carry, BIL / BIH, priority, line state over reset, port C.

## Mutants (`make -C verify mutants`)

33 / 33 caught; the unmodified control passes.

| Group | Mutants |
|---|---|
| Cycle counts | BSET 6; JSR -1; interrupt entry 10; +1 on everything (the old core) |
| Timer | prescaler not masked; strict hit; TDR 0 treated as 0; pin source counts; disabled source counts; prescaler clear ignored; TIR set by writing 1; timer line state ignored; TCR3 read in MOR mode |
| Interrupt / sampling | level-sensitive /IRQ; timer priority; no SEI on entry; BIL on the live line; BIL re-sampled after the entry; events sampled between entry and the first handler instruction |
| ALU / flags | ADC half carry from bit 3; SBC ignores carry; NEG carry inverted; ROR shifts in 0; CMP loses carry; BRCLR C inverted; BCLR acts as BSET |
| Stack / PC / CC | 11-bit PCH push; 5-bit CC on RTI; RSP wrong |
| Ports / registers | DDR reads back its value; port C upper nibble 0; PA not open drain; PA strobe on any I/O write |

## Lint

`verilator --lint-only -Wall` clean for `rtl/mc68705p3.sv` and `verify/tb_top.sv`. `fwdref.py` prints nothing.

## Not measured

No Quartus run, no hardware run.
