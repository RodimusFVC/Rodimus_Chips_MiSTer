# pic8259sv — report (2026-12-09)

Lockstep vs MAME's own `pic8259_device` / `v5x_icu_device` (`verify/ref_pic8259.h`: the class declarations and the
whole `pic8259.cpp` body pasted verbatim by `gen_ref.py`; only the logmacro, `ALLOW_SAVE_TYPE` and device-registry
lines dropped; MAME md5 in the header). Shim: `emu_timer::adjust()` sets `pend` (= MAME's zero-delay irq timer), the
bench fires `irq_timer_tick()` at the start of the next clock, exactly where the RTL ticks.

Per clock the bench compares, for both instances (plain = `pic8259_device`, `FORCE_X86` = `v5x_icu_device`): init
state, ISR, IRR, IMR, IRQ lines, priority, OCW3, master, ICW1 fields (level mode, interval, cascade, ICW4 needed, vector
low), ICW2 (base, vector high), ICW3, ICW4 fields (nested, mode, auto EOI, x86), current level, 8080 INTA sequence,
timer pending, INT; read data on every read, INTA data on every pulse (cascade: the bench's slave answers by level).

| Run | Clocks | Writes | Reads | INTA pulses | x86 acks (spurious) | 8080 acks | slave-routed | Result |
|---|---|---|---|---|---|---|---|---|
| quick (seed 1) | 2 M | 267,547 | 114,282 | 199,515 | 140,923 (103,520) | 134,356 | 14,597 | 0 mismatches |
| full, seeds 1-5 | 5 x 20 M | 13.36 M | 5.72 M | 10.0 M | 7.05 M (5.18 M) | 6.76 M | 0.71 M | 0 mismatches |

Mutants (`run_mutants.py`, 2 M clocks seed 1 each): **15 / 15 caught** (tick in-service stop, IMR, IR falling edge,
x86 vector base, spurious vector, auto EOI, OCW2 rotate, specific EOI, OCW3 poll clear, ICW1 level mode, ICW2 -> ICW3,
8080 interval, IR change during 8080 INTA, read-before-IR order, cascade routing).

Lint: Verilator 4.204 `-Wall` clean on the chip, `tb_top` and the fleet wrapper against the master package.

Bugs the rig found while writing (fixed): 8080 vector for a spurious INTA (MAME: level -1 & 7 = 7).
2026-12-10: Quartus 17 form only (casts after an operator parenthesised, blocks with local variables named; vault pitfalls
"Quartus 17 rejects unary minus on a size cast"): quick lockstep 0 mismatches, mutants 15 / 15 re-run. md5 bf6d0ec7.
Open: Quartus / HW; datasheet propagation delays (no datasheet on disk).
