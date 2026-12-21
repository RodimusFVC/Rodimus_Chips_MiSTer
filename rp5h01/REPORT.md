# rp5h01 — REPORT

Date 2026-12-19. Reference: MAME `rp5h01_device` (`rp5h01.cpp` md5 f41fb258..., `rp5h01.h` md5 79d2b82e...), extracted
verbatim by `verify/gen_ref.py` (class + 10 member functions + `s_initial_data`) behind a small shim. Tools: Verilator
4.204, g++. **Sim-verified, not yet in Quartus / HW.** RTL md5 `rp5h01.sv` d1c5bcbb, `rp5h01_fleet.sv` c97358b1;
generated `ref_rp5h01.h` df333c28.

## Reference selftest (`make selftest`)

13 / 13 checks of the generated reference against values worked out by hand from the source (disabled outputs, first
bit, falling-edge count, rising edge ignored, COUNTER OUT at 32, 6- vs 7-bit byte select at 64, RESET edge vs level,
CS clear, CLOCK ignored while disabled).

## Lockstep (`make full`, one process at a time)

| | |
|---|---|
| runs | 9 (exhaustive x 1, random x 8 seeds of 20 M clocks), **0 failed** |
| clocks | 164,800,521 (whole state + both outputs compared after every clock) |
| power-on resets / PROM writes | 352,965 / 2,121,769 |
| exhaustive transitions | 32,768 = every state (counter 0-127 x mode x old RESET x old CLOCK = 1,024) x every pin combination (/CE, TEST, CLOCK, RESET, CS = 32), each with a fresh random PROM |
| **mismatches** | **0** |

Every state is reached through the chip's own pins (power-on, RESET edge, CLOCK pulses, final levels) before each
transition. Bench rule: each clock calls `enable_w`, `test_w`, `clock_w`, `reset_w`, `cs_w` with the pin levels (a
level-sampled pin); a power-on is `device_reset()` + `enable_w(level)` (MAME's playch10 `machine_reset` does the same).

## Mutants (`make mutants`)

15 single-point RTL bugs (count on the rising edge, 6-bit counter wrap, RESET on the falling edge / as a level, CLOCK
beating RESET, CS ignored, TEST ignored, pins processed while disabled, DATA bit order, byte select ignoring the mode,
COUNTER OUT from bit 6, disabled DATA low, power-on keeping the mode / the CLOCK level, PROM writes ignored):
**15 / 15 caught**, control passes. Log: `/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/rp5h01/mutants.txt`.

## Not covered

* Quartus 17 compile (16 x 8 PROM registers + 7-bit counter: a few dozen ALMs expected, no M10K).
* The real chip's internal "dummy" byte replication (MAME's header: in 7-bit mode bits 64-127 repeat the 8 dummy bits
  with a mask). MAME, and so this chip, expects the 128-bit overdump instead; the PC-10 dumps are in that form.
