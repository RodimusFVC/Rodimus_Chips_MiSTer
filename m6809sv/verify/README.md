# m6809sv / verify -- MAME 6809-family lockstep reference

Standalone C++ model of MAME's 6809-family CPUs: the oracle for a future RTL CPU (`m6809sv`). No RTL here.
Same method as `m6800sv/verify`: MAME's files are copied **unmodified** into `mame/`; MAME's own `m6809make.py` turns the
`.lst` files into the `.hxx` state machines (`mame/gen/`); `gen_ref.py` cuts MAME's text **verbatim** (class
declarations minus framework-only lines, `m6809inl.h` whole, every member function, the generated `.hxx`) into one header
`m6809_ref.h`, plus a small hand-written shim for MAME's framework types. Device logic is never retyped. The only edit of
MAME's text is the instrumentation of two one-line helpers (`dummy_read_opcode_arg`, `dummy_vma`: a flag `m_dummy` around
their read, lines tagged `INSTRUMENTED`) so the bus log can tell a dummy / VMA read from a real operand fetch.
Licence of the MAME code: BSD-3-Clause; copyright holders Nathan Woods (`m6809.*`, `hd6309.*`), Tim Lindner
(`hd6309.cpp`), Olivier Galibert (`konami1.*`, `m6809make.py`). The disassembler (`6x09dasm.*`) and `konami.*` (KONAMI-2,
a different CPU) are not used.

| source (`mame/`) | origin under `Projects/Mame_Source/src/` | md5 |
|---|---|---|
| `m6809.cpp` | `devices/cpu/m6809/` | `3540a575352e939a98b026768988aed7` |
| `m6809.h` | `devices/cpu/m6809/` | `f2a4ef4f3203e68e7878b1c46b1eb304` |
| `m6809inl.h` | `devices/cpu/m6809/` | `3039cbd91757ff458883888a9eb827ee` |
| `m6809.lst` | `devices/cpu/m6809/` | `6e342a74e3faac4ab4610ebf5431345f` |
| `base6x09.lst` | `devices/cpu/m6809/` | `116d0c51a1935ec6cea185ba7e20683c` |
| `m6809make.py` | `devices/cpu/m6809/` | `ff342a2d4db568b754115a1df74d431a` |
| `hd6309.cpp` | `devices/cpu/m6809/` | `57ae7dda4c8bddc8a6d7e4cd368a6e9c` |
| `hd6309.h` | `devices/cpu/m6809/` | `4517daaa2cadb87e64b748ace677896c` |
| `hd6309.lst` | `devices/cpu/m6809/` | `c873c1c7f5217b35c48db901a278105e` |
| `konami1.cpp` | `mame/konami/` | `5711ceb32981aeda7785eadd4342eb9a` |
| `konami1.h` | `mame/konami/` | `d351212404a79348b62585d4a7a96209` |
| `gen/m6809.hxx` (generated) | | `9460e82d9625bcbed3dbcf38aed3d529` |
| `gen/hd6309.hxx` (generated) | | `4b4d5ba8561a99eb3b5d9d071373fb28` |

The same md5s are written into the header comment of `m6809_ref.h`.

Regenerate the `.hxx` (only if the `.lst` files change): `make hxx`, i.e.
`cd mame && python3 -B -I m6809make.py m6809.lst > gen/m6809.hxx` and the same for `hd6309.lst`
(`base6x09.lst` is `#include`d by both).

## Files

| file | what |
|---|---|
| `gen_ref.py` | `python3 -B -I gen_ref.py mame m6809_ref.h` -- asserts the shape of every cut |
| `m6809_ref.h` | GENERATED, do not edit |
| `ref_selftest.cpp` | selftest; `--csv <dir>` writes the cycle CSVs |
| `cycles_6809.csv` | `page,opcode,mnemonic,mode,mame_cycles,mame_cycles_cc0F,note`: one row per opcode per page (page `0`, `10`, `11`; MC6809 model). `mame_cycles` = the step's cycles with CC=$00, `_cc0F` with N Z V C set (shows taken / not-taken branches: LBcc 5 / 6). Operands: `,X` postbyte `$84` for idx, direct `$20`, extended `$0600`, immediate / rel zero, PSH/PUL/TFR/EXG postbyte `$00`; stack memory all zero (RTI = E clear frame). Pages `10` / `11` rows exist only for opcodes MAME has a case for (others fall back to page 0 + 1 fetch). The `$10` / `$11` prefixes have no row. MAME's 6809 has no unassigned page-0 opcode (aliases / undocumented ones are all handled), so there is no `ILLEGAL` row. Mnemonics / modes are derived mechanically from the `.lst` (handler name + register it is set up with, e.g. `LD8` + A -> `LDA`), `X...` = undocumented handler |
| `cycles_6309.csv` | same for the HD6309: `emu_cycles` / `native_cycles` (MD bit 0 clear / set) each with `_cc0F`. Undefined opcodes = illegal-instruction trap through `$FFF0` (20 / 22 cycles). TFM measured with W=0 (6 + 3 per byte moved). The `mode` column of the 6309-only bit ops (BAND...) / TFM reads `inh`: the `.lst` does their addressing inside the handler |
| `Makefile` | `make ref`, `make hxx`, `make selftest`, `make csv`, `make clean`; `OUT=` = build dir (default `/Work/Projects/verilator_local_files/m6809sv/build`) |
| `datasheet/`, `flexemu_cputest/`, `riddle_williams_emutest/` | not touched by this work |

Regenerate everything: `make ref && make selftest && make csv`. g++ >= 11, `-std=c++20 -O2 -Wall`, no warnings; python3.

## Models (`m6809_ref<DEV>`)

`mc6809_device` (MC6809), `mc6809e_device` (MC6809E), `m6809_device` (legacy M6809), `hd6309_device` (HD6309),
`hd6309e_device` (HD6309E), `konami1_device` (KONAMI-1). MC6809 / MC6809E / M6809 are the same code (they differ only in
an unused clock divider), likewise HD6309 / HD6309E.

## Bench API

```cpp
#include "m6809_ref.h"
m6809_ref<mc6809_device> r;
r.power_up();                        // device_start() + tags MAME's three memory paths (arg / opcode / data)
r.poke(0xfffe, 0x02); r.poke(0xffff, 0x00);
r.load(0x0200, {0x86, 0x12});        // r.mem[] is the 64 KB the bench owns; poke / load do not log
r.reset();                           // device_reset() + the reset-vector fetch (4 cycles); PC = vector afterwards
int cyc = r.step();                  // one step, returns its cycles
```

* **step()** = run to the next instruction boundary: one instruction, or one interrupt entry (`last_irq_entry`,
  `last_irq_line`), or the reset-vector fetch after a RESET release, or one idle cycle in the SYNC / CWAI wait loop
  (`last_wait`), or one idle cycle while HALT / RESET is asserted (`last_halted`, nothing executes, no bus access).
  `last_exception` = EXCEPTION_SWI / SWI2 / SWI3 / XFIRQ / XRES of the step (MAME's `debugger_exception_hook`).
  How: MAME's `execute_one()` runs one *segment* of the generated state machine (a `return` after `%DIRECT` / `%NEG8`
  resumes at the next pushed state on the next call); `step()` sets `m_icount` to 2^29 and calls it until the state stack
  is empty again, or until `eat_remaining()` (SYNC / CWAI wait; caught through `debugger_wait_hook`) is reached.
  `r.cycles_total()`, `r.last_cycles`.
* **Bus log** `r.bus_log` (`r.bus_log.clear()` per step; `r.log_bus = false` stops it): every access MAME makes, in order,
  `{addr, data, write, cyc, kind, dummy, lic, seq}`.
  * `cyc` = the **cycle number within the step (1-based)** at which MAME performs the access (MAME's `eat(1)` charges
    the cycle, then the access happens; read from `m_icount`). `seq` = order within the step.
  * `kind`: `BK_OPCODE` = MAME's `read_opcode()` (the opcode byte and `$10` / `$11` prefix bytes), `BK_ARG` =
    `read_opcode_arg()` (operand bytes **and** the dummy / VMA reads), `BK_DATA` = `read_memory` / `write_memory` (data,
    stack, **interrupt-vector fetches** -- these are plain data reads at `$FFxx`).
  * `dummy` = the access came from `dummy_read_opcode_arg(delta)` (address PC + delta) or `dummy_vma(n)` (address `$FFFF`).
  * `data` = the byte on the bus (for KONAMI-1 the raw, encrypted byte); `lic` = LIC level at the access.
* **LIC / SYNC-ack**: `r.pin_log` `{PIN_LIC | PIN_SYNCACK, state, cyc}` -- LIC is raised before and dropped after the
  page-0 opcode fetch (so the opcode-fetch access has `lic = 1`, cyc stamps 0 -> 1); SYNC-ack 1 on entering the wait, 0 on leaving.
* **Input lines**: `r.set_input_line(line, state)` queued, applied at the start of the next `step()`: `M6809_IRQ_LINE` (0),
  `M6809_FIRQ_LINE` (1), `INPUT_LINE_NMI`, `INPUT_LINE_HALT`, `INPUT_LINE_RESET` (HALT / RESET do what diexec's
  `empty_event_queue` does: suspend on assert; RESET release = `device_reset()` + vector fetch + resume, and that vector fetch
  is the step). `r.execute_set_input()` applies immediately.
* **State**: `a() b() d() e() f() w() q() x() y() u() s() dp() cc() pc()`, HD6309 `v() md()`, setters `set_*`; every MAME
  member (`m_q`, `m_md`, ...) is public.
* **KONAMI-1**: `r.set_encryption_boundary(addr)` (MAME's API; default 0 = every opcode fetch is decrypted).

## Selftest

`make selftest`: per device (all six): reset state + reset-vector bus shape; ~110 hand-computed instruction tests (flags,
results, cycles, memory); all 16 Bcc and 16 LBcc against all 16 NZVC values; **every legal indexed postbyte** (all register / indirect variants, two offsets each for the 8 / 16-bit forms: EA, register
update, data-read address, cycles incl. indirect); bus-log shape (kinds, dummy flags, LIC, stamps); IRQ / FIRQ / NMI / SWI /
SWI2 / SWI3 / CWAI / SYNC / RTI (E set and clear), HALT / RESET lines; an **opcode sweep** (every opcode of all three pages
in its natural mode: PC advance == bytes fetched, length vs mode column, for the 6809 also one bus access per cycle); HD6309
native-mode basics (LDMD, E F W Q, LDQ, ADDR..., MULD, DIVD / DIVQ, TFM, AIM / OIM / EIM / TIM, LDBT, illegal / div-0 trap
via `$FFF0` + MD flags, native SWI/RTI 14-byte frame, FIRQ entire-state bit); KONAMI-1 decryption (all four key classes,
prefix + opcode, boundary, operands / data not decrypted).
Result: `SELFTEST PASS: 22776 PASS, 0 FAIL`. Mutation-tested: changing the expected MUL cycle count 11 -> 12 makes all
affected devices FAIL (exit non-zero); restored.
Expected values are hand-derived (programming model + datasheet cycle counts), not read back from the model.

## MAME behaviour a bench must know (found while building this; none of it is changed here)

1. **6809 = one bus access per cycle.** Every documented opcode of the 6809 (and the undocumented ones except `$38`
   XANDCC, which has an internal `eat(1)`) makes exactly one bus access per cycle: `bus_log` stamps are 1..n with no gap.
   **The HD6309 `.lst` has internal cycles with no bus access** (`eat()`): stamps only increase, with gaps; its cycle counts
   equal the 6809's in emulation mode for the common instructions.
2. **Dummy / VMA reads are real bus reads**: `dummy_vma` reads `$FFFF` (BS=0 dead cycle of the datasheet), `dummy_read_opcode_arg`
   reads PC + delta. They are `kind = BK_ARG, dummy = 1`. A few MAME cycles are pure `eat()` (6309 only).
3. **LIC**: MAME raises it around the unprefixed opcode fetch (high *during* the fetch cycle). The real MC6809E drives LIC
   high during the **last cycle of the previous instruction**; a bench comparing LIC must allow for that one-cycle offset.
   The HD6309 `.lst` makes no LIC calls at all (no pin events); prefix bytes (`$10` / `$11`) also do not pulse LIC.
4. **Interrupts** are checked only at an instruction boundary (state stack empty, start of `MAIN`). IRQ / FIRQ are level,
   NMI is edge and **is ignored until S has been loaded** (`LDS`, `LEAS`, `TFR/EXG` to S set `m_lds_encountered`; cleared by
   reset). Entry cycles: IRQ / NMI 19, FIRQ 10 (E clear, 3-byte frame), priority NMI > FIRQ > IRQ. SWI 19, SWI2 / SWI3 20. RTI 15 (E set) / 6 (E clear).
5. **SYNC**: step 1 = 2 cycles (opcode + one dummy) then the wait loop; each further step = 1 idle cycle (`last_wait`); the
   wake step = 1 cycle (`eat(1)`), any of NMI / FIRQ / IRQ wakes it **even if masked** (no "held 3 cycles" rule); the interrupt
   itself is then a separate step. **CWAI**: step 1 = 16 cycles (up to the wait, everything pushed), idle steps 1 cycle, the
   wake step is the vector fetch (4 cycles: dummy, vector hi, lo, dummy) -- the datasheet's 20 = 16 + 1 + 3. `last_irq_entry`
   is set on the CWAI wake step. The whole-budget `eat_remaining()` is replaced by this 1-cycle idle in the shim.
6. **Reset**: `device_reset()` only sets I and F, clears DP, `m_free_run`, `m_lds_encountered`, NMI pending; the vector is
   fetched by the first state of the next `execute_one()` (4 cycles: dummy `$FFFF`, `$FFFE`, `$FFFF`, dummy). Registers are not touched
   (zero from `power_up()`; the HD6309 `V` starts `$FFFF`, MD cleared by reset). `reset()` runs that fetch.
7. **HALT / RESET** do not exist in the CPU classes (diexec); the shim suspends: no execution, `step()` returns 1 idle
   cycle (not MAME's 0), no bus access, `last_halted`. Releasing RESET = full reset incl. vector fetch (the step's cycles).
8. **Undocumented opcodes MAME implements** (named `X...` in the CSV): `$02` XNC, `$0B` XDEC, `$4E/$5E` XCLR, `$18` X18 (`CC =
   ((CC & imm) << 1) | ((CC & 4) >> 1)`, reads the operand at PC **without advancing it**), `$38` XANDCC (ANDCC + 1 cycle),
   `$3E` XRES (pushes everything, takes the reset vector `$FFFE`), `$10 $3E` XSWI2, `$11 $3E` XFIRQ, `$87/$C7/$8F/$CF` XST
   (store-immediate: **writes into the instruction stream**, PC advance != bytes fetched; flags are an approximation, MAME TODO),
   `$10 $C3` / `$11 $C3`... XADD16, `$14 / $15 / $CD` FREERUN (sets a flag; every later step is just an opcode fetch, 1 cycle, PC advancing, until reset).
   `$00 / $01` both NEG, `$04 / $05` both LSR, `$40 / $41`, `$50 / $51` likewise. Undefined opcodes on a page `$10` / `$11` re-dispatch as page 0.
9. **TFR / EXG** with undefined register numbers or mixed 8 / 16-bit: 6809 gives `$FF:reg` (MAME); the 6309 promotes
   (`reg:reg`) and has the extra registers W V E F 0. TFR/EXG cycle count differs native vs emulation.
10. **HD6309**: emulation vs native selected by MD bit 0 (`LDMD`), native shortens many cycle counts (NOP 1, INCA 1, MUL 10,
    ...); illegal opcode / divide-by-zero -> entire state pushed, vector `$FFF0`, MD bit 6 / 7 set, E set, no I/F change;
    FIRQ pushes the entire state if MD bit 1 is set; TFM is abortable (an interrupt pending -> PC -= 3, step ends) and costs
    6 + 3 per byte; `JSR` indexed has one cycle less natively.
    HD6309E = HD6309.
11. **KONAMI-1** = a 6809 whose `read_opcode()` (opcode byte **and** `$10` / `$11` prefix bytes, nothing else) is XOR-ed
    by address: `addr & 0xa` -> `0x0: ^$22, 0x2: ^$82, 0x8: ^$28, 0xa: ^$88`, for `addr >= boundary` (default 0). Operands,
    data, stack and vectors are plain. `bus_log.data` shows the raw byte the memory returned. It is *not* KONAMI-2 (`konami.cpp`).
12. **6809 has no illegal opcode in MAME**: of the 254 non-prefix page-0 opcodes every one has a handler (documented,
    alias, or undocumented `X...`); the `ILLEGAL` label (just `log_illegal()`) is unreachable on page 0. On pages `$10` / `$11`
    an undefined opcode is re-dispatched as the page-0 opcode (one extra fetch cycle). The HD6309 traps instead (item 10).
13. DIVD / DIVQ cycle formulas are in `hd6309.cpp` (comment: TJL fix based on XRoar / hoglet67); the sweep runs them with a
    zero divisor, i.e. the divide-by-zero trap.
