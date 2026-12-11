# m6800sv / verify -- MAME 6800-family lockstep reference

Standalone C++ model of MAME's 6800-family CPUs: the oracle for a future RTL CPU (`m6800sv`). No RTL here.
Same method as `mc68705p3/verify`: MAME's files are copied **unmodified** into `mame/`; `gen_ref.py` cuts MAME's text
**verbatim** (class declarations minus framework-only lines, every function body, the ops `.hxx` whole, the macro /
cycle / opcode tables) into one generated header `m6800_ref.h`, plus a small hand-written shim for MAME's framework types.
Device logic is never retyped. Licence of the MAME code: BSD-3-Clause, copyright holders Aaron Giles
(`m6800.cpp`, `m6800.h`, `6800ops.hxx`, `m6801.cpp`, `m6801.h`).

| source (`mame/`, from `Projects/Mame_Source/src/devices/cpu/m6800/`) | md5 |
|---|---|
| `m6800.cpp` | `8a702b68cc3ef7e373b06294f15e7a1b` |
| `m6800.h` | `dc20499dcef083501fdb0eeae8f3139e` |
| `6800ops.hxx` | `2d3403c80e2d5bbed132ff1a9e9eba0d` |
| `m6801.cpp` | `0e1cc2adc69b8e20a011b556e6072c1d` |
| `m6801.h` | `d0b10caf01cc435c596f63e05a8e6f48` |

The disassembler (`6800dasm.*`) is not used. The same md5s are written into the header comment.

## Files

| file | what |
|---|---|
| `gen_ref.py` | `python3 -B -I gen_ref.py mame m6800_ref.h` -- asserts the shape of every cut (execute_run, function lists) |
| `m6800_ref.h` | GENERATED, do not edit |
| `ref_selftest.cpp` | selftest; `--csv <dir>` writes the cycle CSVs |
| `cycles_6800.csv` `cycles_nsc8105.csv` `cycles_6801.csv` `cycles_6301.csv` | one per distinct MAME cycle table (`cycles_6800`, `cycles_nsc8105`, `cycles_6803` -> "6801", `cycles_63701` -> "6301"). Columns: opcode, MAME handler name, mnemonic (handler name minus mode suffix), mode (inh/imm/dir/idx/ext/rel), `mame_cycles` (read from the running model's `m_cycles`), legal (0 = `illegl*` / `trap`). Generated, for diffing against the datasheets |
| `Makefile` | `make ref`, `make selftest`, `make csv`, `make clean`; `OUT=` = build dir (default `/Work/Projects/verilator_local_files/m6800sv/build`) |

Regenerate: `make ref && make selftest && make csv`. g++ >= 11, `-std=c++20 -O2 -Wall`, no other dependency.

## Models (`m6800_ref<DEV>`)

M6800, M6802, M6808, M6801, M6801U4, M6803, HD6301V1, HD6301X0, HD6301Y0, HD6303R, HD6303X, HD6303Y, HD63701V0,
HD63701X0, HD63701Y0 (all required) plus the free extras NSC8105, HD6801V0, M6803E, MC68120, MC68121.
`DEV` = `m6800_cpu_device`, `m6802_cpu_device`, `m6808_cpu_device`, `nsc8105_cpu_device`, `m6801_cpu_device`,
`m6801u4_cpu_device`, `hd6801v0_cpu_device`, `m6803_cpu_device`, `m6803e_cpu_device`, `mc68120_device`, `mc68121_device`,
`hd6301v1_cpu_device`, `hd63701v0_cpu_device`, `hd6303r_cpu_device`, `hd6301x0_cpu_device`, `hd63701x0_cpu_device`,
`hd6303x_cpu_device`, `hd6301y0_cpu_device`, `hd63701y0_cpu_device`, `hd6303y_cpu_device`.

## Bench API (`m6800_ref<DEV> r;`)

```cpp
#include "m6800_ref.h"
m6800_ref<hd6301y0_cpu_device> r;
r.power_up();                       // builds MAME's internal map, device_start()
r.load(0x0200, {0x86, 0x12});       // poke: internal ROM span if the address is in one, else r.mem[] (no bus log)
r.poke(0xfffe, 0x02); r.poke(0xffff, 0x00);
r.reset();                          // device_reset(): reads the reset vector over the (logged) bus
int cyc = r.step();                 // one iteration, returns the cycles it took
```

* **step()** = one iteration of `m6800_cpu_device::execute_run()` with a 1-cycle budget (`m_icount = 1`): the queued
  input-line events are applied first (diexec order), then `check_irq_lines(); cleanup_counters();` (cut verbatim from
  `execute_run`). If that consumed cycles it was an interrupt entry and is the whole step (`r.last_irq_entry == true`);
  otherwise the loop body runs once: one instruction (`execute_one()`) or one idle cycle in WAI / SLP. Returns cycles
  (`r.last_cycles`; 0 while HALT / RESET / standby suspends the CPU). `r.cycles_total()` = running total.
* **Memory**: `r.mem` (64 KB `std::vector<u8>`, bench-owned) is everything outside MAME's internal map (on-chip
  registers, RAM, ROM exactly as MAME maps them). Optional `r.ext_rd / r.ext_wr` hooks replace `mem[]` access.
  Internal ROM image: `r.rom()` (sized from the map, e.g. 2 KB at $F800 for the M6801; `load()` / `poke()` fill it).
  `r.iram()` = first on-chip RAM block. `r.peek(addr)` = no-side-effect, no-log read.
* **Bus log**: `r.bus_log` = every access MAME's code makes, in order: `{addr, data, write, internal, cyc, seq}`;
  `cyc` is the cycle count at the START of the step (MAME has no per-cycle timing, see below), `seq` the order within
  the step. `internal` = served by the on-chip map. `r.log_bus = false` stops logging; `r.bus_log.clear()` per step.
* **Ports**: output writes are logged in `r.port_log` `{port, data, mask, cyc}` (port 0-3 = P1-P4, 4-6 = P5-P7;
  `data` and `mask` (= DDR) exactly as MAME's callbacks get them). Input: `r.port_in[7]` (default $FF) or
  `r.port_in_cb[7]`. Pins (SC2/OS3, SCI TX, standby) in `r.pin_log` `{PIN_SC2|PIN_SERTX|PIN_STBY, state, cyc}`.
* **Input lines**: `r.set_input_line(line, state)` is queued and applied at the start of the next `step()`.
  Lines: `M6800_IRQ_LINE` (0), `INPUT_LINE_NMI`, `M6801_TIN_LINE` (timer input / P20), `M6801_IS3_LINE`,
  `M6801_STBY_LINE`, `HD6301_IRQ2_LINE` (6301X/Y), `INPUT_LINE_HALT`, `INPUT_LINE_RESET`. HALT / RESET do what
  diexec's `empty_event_queue` does (suspend on assert; RESET release = `device_reset()` + resume; HALT release =
  resume). `r.reset()` = power-on style `device_reset()` and clears suspension.
  `r.execute_set_input(line, state)` applies a line change immediately (no queue).
* **State**: `r.a() b() d() x() sp() pc() cc()`, `r.cycles_total()`, `r.snap()` (registers + the peripheral registers of
  the model: ports DDR/data, P3CSR, TCSR, counter, OCR, ICR, TRCSR, RMCR, RDR, TDR, RSR, TSHR, RAM control, 6301X/Y
  TCSR2/T2CNT/TCONR/TCSR3/ports 5-7, 6801U4 TCR/TSR, 6301Y P6CSR). Every MAME member (`m_tcsr`, `m_counter`, ...) is public
  (`protected:` / `private:` -> `public:` in the cut declarations).
* The SCI is clocked by MAME's `emu_timer`, shimmed in CPU cycles: it fires after the step in which the CPU cycle count
  reaches the due time (reference = start of the step that programmed it). `clock_serial()` (external clock) is
  available as in MAME.

## Selftest

`make selftest` -> per model: reset (PC, CC, reset vector from ROM or `mem`), bus log, internal-map / ROM behaviour, an
**opcode sweep** (all 256 opcodes of the model's own table: cycles == MAME's table, PC advance == instruction length),
hand-assembled programs (6800 core arithmetic / flags / DAA / shifts / stack / JSR-RTS / loops / indexed + extended,
6801 additions LDD ADDD SUBD LSRD ASLD STD MUL ABX PSHX PULX, 6301 extras AIM OIM EIM TIM (direct + indexed) XGDX
SLP TRAP), interrupts (IRQ, NMI, SWI, WAI, RTI, HALT / RESET lines), the 6801 timer (free-run counter, TOF, OCF, OCI
interrupt, ICF + clear sequences), SCI transmit (frame decoded from the TX pin), port DDR / data (P1, or P6 on 6301X/Y),
6301X timer 2, RAM control register. The checks were mutation-tested (changing expectations makes it FAIL).
Result: `SELFTEST PASS: 28401 PASS, 0 FAIL`, all 20 models.

## MAME behaviour you must know (found while building this; none of it is changed here)

1. **No dead cycles, no per-cycle bus.** MAME runs a handler (its own sequence of reads / writes), then charges the
   table cycle count in one go. Real chips make bus cycles MAME never makes: e.g. dead / VMA-low cycles, the
   dummy read on read-modify-write and indexed stores, the SP fetch of RTS / RTI order, interrupt-entry dummy
   reads. `bus_log` is therefore the *set and order of accesses MAME makes*, not a cycle-accurate trace; all
   accesses of a step carry the same `cyc`. A bus-level lockstep must treat accesses MAME doesn't make as "don't care".
2. **TAP and CLI (when I was set) run the NEXT instruction inside their own handler** (`execute_one()` in
   `6800ops.hxx`), then check interrupts. One `step()` is then two instructions (`cycles` = both), and an IRQ pending at
   the CLI is taken inside the same step (CLI + next insn + 12 cycles, `last_irq_entry == false`). RTI, CLI, TAP, WAI,
   SLP, timer events (`check_timer_event`), SCI events and RCR writes also call `check_irq_lines()` / `check_irq2()`
   from inside the instruction, so interrupt entry can land at the end of an instruction's own step.
3. **IRQ recognition point.** MAME checks the lines at the start of each `execute_run()` timeslice (and in the places
   above), not at every instruction boundary of a long slice. `step()` makes every instruction its own slice, i.e. the
   check happens before every instruction -- what the hardware does, but not what a free-running MAME does.
4. **WAI / SLP idle**: `eat_cycles()` burns the whole remaining budget; with the 1-cycle budget an idle step is 1 cycle
   (0 if a timer event is already due), and the WAI / SLP instruction's own step may report the table value + 1.
5. **Illegal opcodes**: `illegl1/2/3` charge the table value (4, "XX = unknown") and skip 0 / 1 / 2 bytes. Their
   `logerror()` arguments include `M_RDOP_ARG(PC-1)`, so MAME makes an **extra bus read** of the opcode address
   (visible in `bus_log`; present in real MAME too, arguments are evaluated even with logging off).
   The 6301 table has `trap` (-> vector $FFEE, stacked PC = the opcode address, cycles = table 4 + 12) for illegal
   opcodes; only illegal-opcode TRAP exists, no address-error TRAP. `undoc1/2` ($12/$13) do `X += mem[S+1]`.
6. **HD6303R uses the 6301 opcode / cycle tables** (`hd6301_cpu_device`'s ctor ignores the tables it is passed and
   always uses `hd63701_insn` / `cycles_63701`), so it has AIM/OIM/EIM/TIM/SLP/XGDX and TRAP like the 6301.
7. **6801-family timer**: writing CH forces the counter to $FFF8 and the written value is latched for the CL write (the
   code comment says "6301 only" but it applies to every model). Overflow / output-compare events are detected when
   the counter *passes* the compare point at instruction granularity (the flag appears in the step that crosses it).
   TOF / OCF / ICF clear sequences use MAME's `m_pending_*` flags (read TCSR, then CH / OCR / ICRH).
8. **Single-chip mode only**: no mode pins read at reset (TODO in MAME), no external-bus modes; RAM control register
   is stored but the RAM stays mapped regardless of RAME; 6301X/Y need RCR bit 0 set before IRQ1 is recognised
   (`hd6301x::check_irq1_enabled`); the SCI receiver samples at 1x rate (MAME TODO); `MC68120` IPC registers are
   not modelled beyond the dual-port RAM accessors.
9. **HALT does not exist in the CPU classes** (MAME handles it in `diexec`); the shim reproduces diexec's behaviour
   (no execution, no cycles, counters / timers do not advance while halted). Same for RESET.
10. NMI is edge-triggered on assert (`m_nmi_pending`); IRQ is level. IS3 / TIN edges as in MAME's
    `execute_set_input` (TIN with IEDG = 0 captures on the falling edge = `CLEAR_LINE`).
