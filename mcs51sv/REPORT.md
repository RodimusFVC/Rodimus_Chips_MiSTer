# mcs51sv — REPORT

Date 2026-11-26. Reference: MAME `mcs51_cpu_device` (i8051.cpp / i8051.h / mcs51ops.cpp, md5s in `verify/mcs51_ref.h`), extracted
verbatim by `verify/gen_ref.py` (184 functions, cycle table, opcode switch) behind a shim. Tools: Verilator 4.204, g++ 16.

## Lockstep (`make -C verify full`, 16 processes)

| | |
|---|---|
| steps compared | **156,337,480** (directed 177,480; every-opcode sweep 28,160,000; random programs 128,000,000) |
| **mismatches** | **0** (state after every step, event streams, cycle counts) |
| per-opcode executions | all 256 opcodes (incl. reserved 0xA5: 442,120) >= 100,000; min 138,272 (0x02), max 2,603,576; full table in `verify/build/full_results.txt` |
| events compared | MOVX 4,088,591; port-write 10,683,027 (address / data / machine-cycle stamp each) |
| stimulus | 639,162 interrupt entries; 20.2 M steps with both priority levels active; 38.7 M INT / T0 / T1 line edges, 21.0 M pulses; osc_ce period 1..12 clk; MOVX wait 0 / 0-3 / up to 420 clk |
| compared per step | PC, A, B, PSW, SP, DPTR, 128 B IRAM, every SFR, port latches + P3 callback value, UART state, IRQ active / delayed, T0 / T1 input counts, line states, JB-INTx hack state, cycle count |

Opcode sweep: random full state each execution (IRAM, SFRs, UART, interrupt bookkeeping, pins), operand bytes biased to SFR
addresses; interrupts diverted ~5 % of steps (the executed opcode is what is counted). Random programs: random 64 KB image, state
reseeded every 3-23 k steps, random reset mid-run, random INT0/INT1/T0/T1 edges and pulses, P0-P3 pins, MOVX waits.
Directed (3 osc_ce periods each): @Ri 0x80-0xFF clear loop (SP / P1 untouched, asserted), T0 counter by pulses (exactly 100 counted;
mode 2), interrupt priority + nesting + RETI (nesting and no-preemption asserted), MOVX with 3 wait modes, JB INT0 / INT1 latency hack,
serial mode 1.

`make selftest`: 30 checks of the reference against values worked out by hand from the source (SUBB / MUL OV quirks, DIV 0, DA, @Ri above
0x7F, LCALL stack order, PUSH SP, timer / counter timing, IE-write poll inhibit, RMW latch read, cycle table). All pass.

## Mutants (`make mutants`)

28 single-point RTL bugs (flags: ADDC carry, SUBB OV, MUL OV, DA; cycle count; timer modes 0 / 2 / 3, GATE; interrupt priority and order,
RETI / IE poll inhibit, edge vs level IE0; `@Ri` write / read above 0x7F; MOVX ack and P2 high address; RMW reading pins; POP; JB-INTx hack;
UART baud; T0 counting while stopped; DIV by 0; CJNE CY; DJNZ; CLR bit; MOVC): **28 / 28 caught**, control (unmodified) passes.
Log: `verify/build/mut` outputs, first failing line per mutant is printed by `run_mutants.py`.

## Lint

`verilator --lint-only -Wall` (4.204): `rtl/mcs51sv.sv` clean, `tb_top.sv` clean, `rtl/mcs51sv_fleet.sv` clean against
the master `chip_pool_pkg.sv` (scratch step removed 2026-12-01). Fleet checkers `q17_check.py`: 0 findings;
`declare_before_use.py`: only false positives (digits / hex-literal text such as `768'h2492...` and the package name).

## Not measured

No Quartus run (owner compiles): ALMs / M10K / Fmax unknown. Expected: one 128 x 8 M10K (or MLAB), timers' two 17-bit adders, one 8x8
multiplier (DSP or ~70 ALMs), serial block, 256-entry cycle / length tables; no per-opcode datapaths.
