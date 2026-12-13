# x86sv / verify / v35ref -- MAME NEC V25 / V35 lockstep reference

Standalone C++ model of MAME's NEC V25 and V35 (`v25.cpp`): the behavioural oracle for a future V35 extension of the
`x86sv` CPU. No RTL here. Same method as `m6800sv/verify`: MAME's files are copied **unmodified** into `mame/`;
`gen_ref.py` cuts MAME's text **verbatim** (class declarations minus framework-only lines, every function body, the two
opcode `.hxx` files whole, the macro / table files whole) into one generated header `v35_ref.h`, plus a hand-written shim for
MAME's framework types. Device logic is never retyped. Licence of the MAME code: BSD-3-Clause, copyright holders
Bryan McPhail, Alex W. Jackson (`v25.cpp`, `v25.h`, `v25instr.h`, `v25instr.hxx`, `v25priv.ipp`, `v25sfr.cpp`) and
Bryan McPhail (`necinstr.h`, `necinstr.hxx`, `necmacro.h`, `necmodrm.h`, `necea.h`).

| source (`mame/`) | md5 |
|---|---|
| `v25.cpp` | `a71564fbfe013d8b4c63332cf2d4e1b6` |
| `v25.h` | `2f83fa6420dc2d4c3ac768901a39b150` |
| `v25instr.h` | `02407f3a544551cce76de0d618a50f5d` |
| `v25instr.hxx` | `d63721c71326cc6f0bde10d5d2469ac6` |
| `v25priv.ipp` | `ed5314188272abd86c9c5d9c6fb3cbc4` |
| `v25sfr.cpp` | `c1f86278cdca5d2ea0b972971339c272` |
| `necinstr.h` | `c7512824229b2909078baa83da1ee1d4` (not cut: the V30 dispatch table; V25 / V35 use `v25instr.h`) |
| `necinstr.hxx` | `48871daf31e25d92e7aaf80e912b0360` |
| `necmacro.h` | `983550c7a04e7f123a8a2fcbb61b1e0c` |
| `necmodrm.h` | `69e1c07935c07a8a4b0746b4a057874a` |
| `necea.h` | `9a45560c3b9fe3e9fe7655dff135d6c0` |

`gen_ref.py` refuses to run if any md5 differs (a MAME update means: re-audit the cuts, then edit `EXPECT_MD5`). The same
md5s are written into the header comment. The disassembler (`necdasm.*`) is not used (`create_disassembler` dropped).
Generated header (this run): `v35_ref.h` md5 `06a1f5b2dabc168c7783ec36a4759281`.

## Files

| file | what |
|---|---|
| `gen_ref.py` | `python3 -B -I gen_ref.py mame v35_ref.h` -- asserts the shape of every cut (class declaration, function lists incl. "every declared function has a definition", `execute_run`, the 256-entry dispatch table, the 0F case list) |
| `v35_ref.h` | GENERATED, do not edit. Include in exactly ONE translation unit |
| `ref_selftest.cpp` | selftest; `--csv <dir>` writes the cycle CSVs |
| `cycles_v35.csv` `cycles_v25.csv` | one row per opcode: 256 one-byte rows (`0xNN`) + 256 rows of the 0F second table (`0f NN`). Columns: `opcode`, `handler` (MAME handler; `i_pre_v25` for every 0F row), `mnemonic`, `mame_cycles`, `legal`, `note` (6th column, extra). Generated, for diffing against NEC's manual; not interpreted |
| `Makefile` | `make ref`, `make selftest`, `make csv`, `make clean`; `OUT=` = build dir (default `/Work/Projects/verilator_local_files/x86sv/v35ref`) |

Regenerate: `make ref && make selftest && make csv`. g++ >= 11, `-std=c++20 -O2 -Wall`, no other dependency.

### CSV conventions
* `mame_cycles` = what `step()` returns for the opcode in its simplest form: bytes `op C0 01 00 00 ..` (ModRM `C0` = register
  form, reg field 0, so group opcodes `80-83 F6 F7 FE FF` measure sub-op 0), registers `AW=0405 CW=0003 DW=0000 BW=0007 BP=0300
  IX=0010 IY=0020`, `DS0=DS1=3000`, flags as after reset, **prefetch queue full** (`m_prefetch_count = m_prefetch_size`, so no
  refill stall: the number is the handler's own CLK charge, not "first instruction after a jump"). Conditional jumps are
  measured not-taken or taken as the reset flags dictate. V35 rows use MAME's V30 columns, V25 rows its V25 columns.
* `legal`: one-byte = handler is not `i_invalid`; 0F = the sub-opcode has a `case` in `i_pre_v25`. Decoded-but-unimplemented
  in MAME (`FPO` D8-DF, `INS` / `EXT` 0F 31 / 33, `STOP` 0F 9E) are `legal = 1` with the MAME log text in `note`;
  mnemonics of the 0F rows come from the case's comment / macro name (`test1.b.cl`, `brkcs`, ...), labels for the few without
  (`rol4 ror4 brkcs ins ext stop`) are in `gen_ref.py`.

## Models

`v25_ref<DEV>` with `DEV` = `v35_device` (required, typedef `v35_model`) or `v25_device` (free extra, typedef `v25_model`).
Same code; differences are only MAME's own: V35 = 16-bit program / I/O bus, `V30_TYPE` cycle column; V25 = 8-bit buses, `V25_TYPE`
column. (MAME's TODO: "the V35 is still on the V30's [counts]".)

## Bench API (`v35_model r;`)

```cpp
#include "v35_ref.h"
v35_model r;
r.power_up();                      // builds the three spaces + MAME's ida_sfr_map, device_start()
r.reset();                         // device_reset()  (set_decryption_table() BEFORE reset => starts in secure mode)
r.load(0xffff0, {0xb0, 0x5a});     // bench poke into prog[] (no log)
int cyc = r.step();                // one iteration of execute_run()'s loop, returns the CPU states it took
```

* **step()** = `ref_step_one()`, cut from `v25_common_device::execute_run()` (shape asserted): the halt / wake preamble plus ONE
  iteration of `while (m_icount>0)` with a one-state budget (`m_icount = 1`). A step is one of: an instruction (preceded, inside
  the same iteration, by an interrupt entry if one is pending and allowed -- **entry and the first handler instruction share
  one step**; the entry itself costs what its embedded `i_pushf()` charges), one resumed REP element, one DMA transfer, an I/O
  retry, or one idle state while halted. Returns 0 while a HALT / RESET line suspends the CPU. `r.cycles_total()` = states,
  `r.clk_total()` = CLKIN clocks (states x PCK).
* **Spaces** (all MAME accesses go through them):
  `r.prog` 1 MB program space (20-bit; 16-bit wide on V35, 8-bit on V25), `r.io` 64 KB I/O space (16-bit address; 16 / 8-bit wide),
  and the internal **data space** = MAME's `ida_sfr_map` (256 B internal RAM shared with the register banks + the SFRs, 9-bit address),
  owned by the shim (`r.iram()` bytes, `r.iram16()` words; `r.dpeek(a)` = side-effect-free SFR / RAM read). Optional byte hooks
  `prog_rd8/prog_wr8/io_rd8/io_wr8` replace the arrays. `r.poke/peek/load/poke16/peek16` = no-log access to `prog`.
* **Access log** `r.acc_log` (clear it yourself; `r.log_bus = false` stops it): every access, in order, as
  `{space (SP_PROG / SP_DATA / SP_IO), write, fetch, internal, width (1|2 bytes), be (byte enables on that space's bus: bit0 even
  / bit1 odd address byte), addr, data, cyc, live, seq}`. `cyc` = CPU states consumed before the step, `live` = `cyc` + states
  charged so far inside the step (MAME charges most CLKs at the END of a handler, so within one instruction `live` is mostly the
  start count -- MAME has no per-bus-cycle timing; a lockstep must treat accesses MAME does not make as don't-care). Data-space
  events are the internal RAM / SFR accesses (`internal = true`). Instruction fetches are logged as BYTE reads with `fetch = true`
  (MAME fetches opcode / operand bytes; a real V35 fetches words). 8-bit bus (V25): a word is two logged byte accesses; V35: one
  word access for an even address, two byte accesses for an odd one (MAME's own split in `v25_read_word`).
* **Ports / pins**: `r.port_in[4]` (P0 P1 P2 PT, default FF) or `r.port_in_cb[4]`; outputs in `r.port_log {port 0-2, data, clk}`
  (P1: only the upper nibble reaches the callback, as MAME does); serial `TxD0/1` level changes and `TC0/1` pulses in
  `r.pin_log {line 0,1 = TxD0/1, 2,3 = TC0/1, state, clk}`; DMA hooks `r.dma_rd[2]`, `r.dma_wr[2]` + `r.dma_log`. `r.rxd_w<N>(s)`,
  `r.dmarq_w<N>(s)`, `r.cts_w<N>(s)` are MAME's own members.
* **Input lines**: `r.set_input_line(line, state)` is queued and applied (in order) at the start of the next `step()`, like diexec.
  Lines: `0` (INT, maskable, level), `INPUT_LINE_NMI`, `NEC_INPUT_LINE_INTP0/1/2` (10-12, edge), `NEC_INPUT_LINE_POLL` (20),
  `INPUT_LINE_HALT`, `INPUT_LINE_RESET` (HALT / RESET suspend + resume the way diexec's `empty_event_queue` does). States:
  `ASSERT_LINE`, `CLEAR_LINE`, `HOLD_LINE` (cleared on acknowledge), `PULSE_LINE` (assert + clear). INT vector: `r.irq_ack = [](int line, offs_t pc){ return vec; }`
  (`standard_irq_callback`; default `0xff`).
* **Decryption**: `r.set_decryption_table(const uint8_t *t)` (MAME's own member; table must outlive the model).
* **State**: `r.ip() ps() ss() ds0() ds1() aw() cw() dw() bw() sp() bp() ix() iy() al() ah() cl() psw() rb()` (current bank),
  `r.wr(idx)/br(idx)` (word / byte register refs, indices = MAME's `AW CW ... / AL AH ...` enums), `r.set_cs_ip(cs, ip)`, `r.snap()`.
  Every MAME member is public (`protected:` / `private:` -> `public:` in the cut declarations): `r.m_pending_irq`, `r.m_ISPR`, `r.m_MF`, `r.m_IDB`, ...
* **Selftest hooks**: `r.redo_hook` (see "I/O retry" below).

## Shim notes

What is stubbed and how, and what the shim cannot reproduce:

1. **Timers / time base.** `attotime` is a count of **CLKIN clocks** (what MAME's `clocks_to_attotime()` of this device is: the V25 code
   builds its timer periods as `m_PCK * count * factor`); one CPU state (MAME's `m_icount` unit) = `m_PCK` clocks. `emu_timer` keeps an
   absolute expiry in clocks. `adjust()` is relative to "now" = start of the step + the states charged so far in the step
   (inside a timer callback: the timer's own expiry, so periodic and re-armed timers stay exact). **Granularity: timers expire
   *between* steps** -- after each step every timer with expiry <= the new time fires (earliest first, callbacks run at their own
   expiry time), so the effect (`m_pending_irq`, TxD edge, ...) becomes visible to the CPU at the START of the next step, i.e. up
   to one instruction late. TxD / TC edge timestamps in `pin_log` carry the exact expiry. `PCK` changes (PRC write) are applied from
   the next step (the clocks of a step are counted with the PCK at its start). Used by: timer 0 / 1 (`TMC0/1`, `MD0/1`), the time
   base (`PRC`, `TBIC`), serial bit timing (TX shift timer, RX sample timer).
2. **Spaces.** MAME's `ida_sfr_map()` runs verbatim against a recorder (`address_map`): handler signatures `u8()`, `u8(offs_t)`,
   `u16()`, `void(u8)`, `void(offs_t,u8)`, `void(u16)`, `void(offs_t,u16,u16)` are supported; `.ram().share("internal_ram")` hands
   MAME's `m_internal_ram` a shim-owned buffer. Unmapped data-space reads return 0; a byte write to a 16-bit SFR without a mask
   argument (`TM0 MD0 TM1 MD1`) reaches the handler as a lane-shifted word (other byte 0), as a mask-less MAME delegate would -- both
   from knowledge of MAME's memory system, not checkable here.
3. **Instruction fetch** goes through MAME's `m_cache8 / m_cache16` straight to the **program space**, never to the internal RAM /
   IDB window: code cannot run from internal RAM, and the reset vector at FFFF0 (inside the default IDB window FFE00-FFFFF) comes
   from external memory. Data accesses (`v25_read_byte` etc.) do use the IDB window, plus the fixed mirror of the IDB register at FFFFF.
4. **devcb**: `m_p0/p1/p2/pt_in`, `m_p0/p1/p2_out`, `m_dma_read/write[2]`, `m_txd_handler[2]`, `m_tc_handler[2]` are plain callbacks the
   wrapper hangs on (above). `.bind()` helpers are dropped.
5. **Register banks** are MAME's: `m_internal_ram` words, current bank `m_RBW`; every bank has its own segment registers (PS / SS / DS0 / DS1)
   -- BRKCS / TSKSW change PS too.
6. **access_to_be_redone() / _noclear()** (device bus-retry): shim = `r.redo_hook(acc_ev)` is called after every I/O access; returning true
   requests a redo of that access (MAME then restores IP, charges 4 states, and retries). Real MAME gets this from devices on the bus; the
   hook is only a way to exercise the same code path.
7. **Logging is off** (`logerror`, `LOG*`); `logerror()` arguments are still evaluated, as in MAME. `standard_irq_callback`, `debugger_*`,
   `save_item`, `state_add`, `notify_clock_changed` are stubs. `INPUT_LINE_NMI/RESET/HALT` numeric values (32 / 33 / 34) are the shim's labels.
8. The header must be included in one TU (anonymous namespace from `v25priv.ipp`, file-static tables); all other definitions are `inline`.
   Warning pragmas wrap only the verbatim region (`-Wunused-*`, `-Wparentheses`, ... inside MAME's text).
9. **One line group injected into MAME's class declaration** (`ref_step_one`, `ref_psw`, `ref_rb`, marked as injected): lets the cut
   `execute_run` body live inside the class so MAME's macros resolve unchanged. Nothing else in the declarations is altered besides
   dropping framework lines and `override` / `ATTR_COLD`, and `private/protected -> public`.

## MAME behaviour you must know (found while building this; none of it is changed here)

1. **One-state budget.** `step()` runs the loop body once with `m_icount = 1`. REP string ops therefore resume **one element per
   step** (each resume re-charges the `CLK(2)` start-up); a burst DMA moves one byte / word and releases (`dmamode == 0` ends the
   channel after every transfer), so the pattern is DMA, instruction, DMA, instruction, ...; DMA transfers cost 4 states.
2. **Interrupt entry has no CLK of its own**: the cost seen is the `CLKS` of the `i_pushf()` that `nec_interrupt()` calls, and the
   first handler instruction is executed in the same step. IRQ recognition is at the top of the loop iteration (before every instruction
   in `step()`; a long free-running slice does not check at every instruction boundary except through the loop).
3. **In-service logic**: a source whose priority bit is already in `ISPR` blocks itself and all lower priorities (the loop `break`s at the
   first set `ISPR` bit); the handler must `FINT` (0F 92) before the same priority can fire again. The time-base interrupt is priority 7
   and has no priority register. Macro service is not implemented (the request is just dropped with a log).
4. **Decryption**: only `fetchop()` decrypts -- first opcode bytes, the opcode after a segment / REP prefix. ModRM, displacements, immediates
   and the second byte of `0F xx` come from `fetch()` and are never decrypted. A table present at `device_reset()` starts the CPU in
   secure mode (`MF = 0`) and `m_mode_state` (the mode hardware interrupts / bank switches enter) stays at that reset value; BRKS forces
   secure, BRKN forces native, the stacked PSW carries `MF` (bit 15) so IRET returns to the interrupted mode.
5. **DMA word width test looks at the wrong width**: `dma_process()` compares `m_program->addr_width()` with 8 / 16. The shim's
   `addr_width()` is the address-bus width (20), as MAME's `address_space::addr_width()` is, so those tests are never true: 16-bit
   I/O<->memory DMA always takes the byte path (with MAME's own "Warning: V25 16-bit ..." log) and the extra 8 states for words on an
   8-bit bus never apply. Reproduced, not fixed (`data_width()` looks intended). *(From knowledge of MAME's `address_space`; the header is not among the local copies.)*
6. **DIV / DIVU on V25 / V35**: `m_has_div_quirk = true` ("TODO: unconfirmed for V25/V35") makes a *successful* DIV / DIVU leave `CF = OF = 1`
   and an overflow leave `CF = OF = 0`; registers are untouched on overflow. Flag quirks are not asserted in the selftest; for the NEC-manual diff.
7. **Serial**: asynchronous mode only; enabling the transmitter (`SCM.TxE` 0->1) requests the transmit-complete interrupt (MAME's reading of
   appendix A.3); the receiver samples at the middle of each bit from the `rxd_w` edge. I/O-interface mode is a log line only.
8. **Not implemented in MAME** (so absent from this oracle): `BTCLR`, `STOP` (0F 9E stops the step budget only), the `IBRK` flag trap,
   interrupt macro service, bitfield `INS / EXT` (0F 31 / 33: ModRM consumed, nothing else), I/O-interface serial mode, port mode registers
   (`PM*`, `PMC*` are log lines), `READY` / wait states (`WTC` is stored only), refresh (`RFM` stored only), FPU escapes (`D8-DF`: ModRM + 2 states).
9. **Prefetch** is MAME's coarse model (`m_prefetch_count`, `do_prefetch`): the first instruction after a reset / jump pays a refill stall of 2 states
   per missing byte when it has fewer CLKs than that; steady-state costs equal the CLK tables. The CSV avoids it (full queue).
10. `execute_default_irq_vector()` of this core is `0xff`; the bench's `irq_ack` replaces it.

## Selftest

`make selftest` runs the same checks on the V35 (required) and the V25 (extra): reset state (PS:IP, banks, PSW `F002`, IDB / PCK / TB,
first fetch from FFFF0 logged); register banks living in internal RAM (write a register, read it through the IDB address and vice versa,
no external bus access); SFR access through IDB and IDB relocation (the window moves, FFE00+ becomes plain memory, FFFFF still mirrors
the IDB register); INTP0 through the controller (EXIC0 mask / priority, masked source stays pending, vectored entry, stacked state,
ISPR / IRQS, FINT, IRET); timer 0 interval interrupt, timer 1, time-base interrupt (cycle windows measured against the arming step); BRKCS / RETRBI /
TSKSW / MOVSPA / MOVSPB; NMI (edge, P1 reflection), INT with bench-supplied vector, HLT + NMI wake, WAIT / POLL; REP MOVSW (8 steps, bus pattern
16 word cycles on the V35 / 32 byte cycles on the V25); MUL / MULU / DIV / DIVU (word + byte, divide-by-zero and overflow entries); decryption
(non-identity table `x ^ A5`: table-at-reset starts secure, BRKS enters secure mode with opcodes decrypted and ModRM / immediates not, BRKN leaves,
RETI returns to each interrupted mode); ports; I/O space + retry; DMA mem->mem burst + TC pin + INTD0; serial TX frame A5 sampled from the TxD
edge log at bit centres. The checks were mutation-tested (changing three expectations makes six checks FAIL).

Result of this run: `SELFTEST PASS: 188 PASS, 0 FAIL` (94 per model).

## Open

* `clang` (editor diagnostics only) rejects the header: nested `devcb_read16::array<N>` holds the enclosing, still incomplete type, which
  g++ accepts at instantiation. g++ >= 11 is the contract; nothing to do unless a clang build is wanted.
* The shim behaviours listed under shim notes 2, 6 and the `addr_width()` quirk (MAME 5) come from knowledge of MAME's memory system, not
  from the local copies; if a lockstep ever disagrees on SFR byte writes or unmapped reads, check those first.
* Cycle numbers are MAME's, which for the V35 are the V30's columns (MAME TODO); the CSVs exist to be diffed against NEC's manual, not to be trusted.
