# m6809sv lockstep bench

Verilator 4.204 bench: `m6809sv_core` (RTL) against MAME's `mc6809e_device` / `konami1_device` (`../m6809_ref.h`), and
every RTL bus cycle against the datasheet flowchart.

```
make build [KON=1]                 # build dir /Work/Projects/verilator_local_files/m6809sv/lockstep[_konami1]
Vtb_top <seed> <instructions> <gap 0-3> <irq 0/1/2> <halt 0/1>
   env: TBTFRALL=1 every TFR / EXG postbyte; TBDMA=1 DMA / BREQ requests; TBMRDY=1 MRDY stretches;
        TBKONAMI=1 (with the KON=1 build) KONAMI-1 against MAME konami1
```

How it works:
- Memory random. At the start of every RTL opcode-fetch cycle the instruction about to run is made documented
  (opcode, page-2 opcode, indexed postbyte, TFR / EXG pair); the patch goes to the reference after it has run the
  previous instruction. Tight loops are broken; 1 in 6 replaced opcodes is a page-2 / page-3 one; with interrupts an
  ANDCC clearing I / F is planted now and then.
- At every RTL fetch the reference runs the previous instruction (+ the interrupt entry the RTL made) and is compared:
  PC, A B X Y U S DP CC, cycle count, every non-dummy MAME access (address, R/W, data).
- Datasheet check: `expect_insn()` / `expect_int()` are a C++ port of `rtl/gen/expand_6809.py` (Motorola chart + the
  F1 decision); every RTL cycle's address, R/W and dead flag, plus LIC / AVMA / BUSY / BA / BS, against it. Reset
  sequence against Figure 6.
- Interrupt lines: new levels chosen at an instruction's fetch are driven at the start of its second-to-last cycle (Q-fall
  sample + one synchronising cycle = taken at that instruction's end) and given to the reference after it ran it.
- SYNC / CWAI (irq 2): all lines inactive at the fetch, one waking line asserted at the start of the w-th wait cycle;
  expected wait = w + 1 cycles (SYNC: + last cycle with BA low; CWAI: then the vector). The reference waits, gets the
  line, wakes. HALT: asserted with the lines, released after h halted cycles: h + 2 halted cycles + one release cycle.
- DMA / BREQ: random requests (pin changed after the E-fall edge); an independent model of the protocol checks every
  DMA cycle; DMA cycles are taken out before the instruction checks. MRDY: every ph3 enable must end the cycle unless
  MRDY is low and the cycle is not a dead one.
- MAME differences the bench allows: dummy accesses are not compared with MAME (the datasheet check covers them); K5 (RTS
  last cycle is a real read at S in MAME).

Results: `../../STATUS.md`.
