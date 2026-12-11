# mc68705p3

Motorola **MC68705P3 / MC68705P5** microcontroller (HMOS 6805 CPU, 112 bytes RAM, 2K EPROM, ports A / B / C, 8-bit
timer with 7-bit prescaler) in SystemVerilog; with parameter `R3` = 1 the **MC68705R3** (4K EPROM map, 8-bit port C,
port D, MISC, A/D registers ACR / ARR). Own design, written from the behaviour of MAME's 68705 model
(`src/devices/cpu/m6805/m6805.cpp`, `m68705.cpp`, `6805ops.hxx`; BSD-3-Clause, copyright-holders Aaron Giles,
Vas Crabb). MAME is the reference for every instruction, flag, cycle count, the timer and the interrupt logic;
`verify/` holds a lockstep bench against MAME's own code (extracted, not retyped).

Status: 🟡 sim-verified (lockstep vs MAME, mutants, lint), not yet compiled in Quartus or re-tested on hardware.
Numbers and open items in `STATUS.md`; the full tables of the last run in
`/Work/Projects/verilator_local_files/mc68705p3/build/full_results.txt` and `mutants.log`.

Users (P3 / P5, copies md5 `2da567a8` = before the R3 superset): Qix, Taito SJ, Technos6502, TaitoZ80 (pool slot
`mc68705p3_0` in each). R3: IremM75 (Captain X decryption MCU, slot `mc68705p3_0`, `.R3(1'b1)`). With `R3` = 0 the
superset RTL behaves exactly as `2da567a8` (same port list at the default parameters, P3 lockstep + mutants rerun).

**Superset note for the P3 cores (when they next take the chip or sync `chip_pool_pkg`):** the master
`mc68705p3_i_t` / `_o_t` grew for the R3: `pc_in` / `pc_out` / `pc_ddr` 8 bits (P3 uses [3:0]), `rom_addr` 12 bits,
new `pd_in` / `an_in`. Tie `pd_in` = `8'hFF`, `an_in` = `32'hFFFFFFFF` (field-by-field `assign` styles leave them
undriven otherwise); the module's P3 ports are unchanged, so the instances need no edit.

## Files

| File | |
|---|---|
| `rtl/mc68705p3.sv` | the core (one module; EPROM = one 2K x 8 M10K, RAM = 128 x 8 synchronous-read memory) |
| `verify/mame/` | the MAME files used (copied verbatim: `m6805.cpp`, `m6805.h`, `m6805defs.h`, `6805ops.hxx`, `m68705.cpp`, `m68705.h`, `taitosjsec.cpp/.h`, `emu/diexec.cpp`) |
| `verify/gen_ref.py` | builds `verify/m68705_ref.h` (MAME's classes and functions cut out of `verify/mame/`, plus a small shim) |
| `verify/ref_selftest.cpp` | 59 checks of the reference against values worked out by hand from MAME's source |
| `verify/tb_top.sv`, `verify/tb_m68705.cpp` | Verilator lockstep bench (modes `directed`, `ops`, `rand`; `p3` selects the P3 reference) |
| `verify/run_full.py`, `verify/run_mutants.py`, `verify/Makefile` | full run, mutant run, build / lint / selftest targets |
| `STATUS.md`, `LICENSE` | verification numbers, open items, resume notes; BSD-3 + upstream attribution |

Build output goes to `/Work/Projects/verilator_local_files/mc68705p3/` (not part of the chip).

## Interface

Port list unchanged from md5 `80eaf616` at the default parameters (same names, widths, order) plus two R3-only inputs
(`pd_in`, `an_in`, ignored when `R3` = 0). `PB_LATCH_INIT` and `R3` were added; their defaults keep today's
instantiations valid. `AW` / `PCW` are derived from `R3` (do not set).

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; everything is synchronous to it |
| `ce_4m` | in | 1 | oscillator enable: one clk-wide pulse per oscillator period (name kept; any oscillator frequency) |
| `reset` | in | 1 | synchronous, active high (the MCU `/RESET` pin) |
| `irq_n` | in | 1 | `/INT` pin, active low, synchronous to `clk`; a pulse of one clk is seen |
| `pa_in` / `pa_out` | in / out | 8 | port A pins in; out = `latch \| ~DDR` (open drain, the value MAME passes to its port A callback) |
| `pa_latch_out` | out | 8 | port A latch |
| `pa_wr_stb` | out | 1 | high for one clk, together with the new `pa_latch_out`, after every write to $000 (same as before) |
| `pb_in` / `pb_out` / `pb_ddr` | in / out / out | 8 | port B pins in; latch; DDR |
| `pc_in` / `pc_out` / `pc_ddr` | in / out / out | 4 (R3: 8) | port C (P3: 4 bits, reads `$F` in the upper nibble) |
| `rom_wr` / `rom_addr` / `rom_data` | in | 1 / 11 (R3: 12) / 8 | EPROM load port (whole 2K / 4K image, incl. MOR at $784 / $F38 and the vectors); load while `reset` is high |
| `pd_in` | in | 8 | R3: port D pins (input only, `$003`) |
| `an_in` | in | 32 | R3: A/D inputs AN3..AN0 (`an_in[31:24]` .. `[7:0]`); ARR (`$00F`) returns the one ACR MUX selects (MUX 4-7: `$FF`) |

| Parameter | Default | |
|---|---|---|
| `R3` | `1'b0` | 1 = MC68705R3: 12-bit map (user EPROM $080-$F38, MOR $F38, $F39-$F7F unused = `$FF`, bootstrap area $F80-$FF7 served from the image, vectors $FF8-$FFF), 8-bit port C, port D `$003`, MISC `$00A` (read / write, power-up 0, kept through reset), ACR `$00E` (reads `{5'b11111, MUX}`: conversion always complete, as MAME), ARR `$00F`. The A/D converter is not modelled beyond MAME's (`an_in` is read directly) |
| `PB_LATCH_INIT` | `8'hFF` | power-up value of the port B latch. `$FF` is the chip as MAME models it (Taito SJ). MAME's Qix driver forces latch B to `$00` at machine start (it avoids a spurious coin-counter pulse because Qix's MCU program writes DDRB before the latch): Qix should instantiate with `.PB_LATCH_INIT(8'h00)` |

## Clock and timing contract

* **Machine cycle** = 4 oscillator periods (4 `ce_4m` pulses; the divider restarts at reset). Taito SJ: 3 MHz XTAL ->
  750 kHz; Qix: 4 MHz -> 1 MHz.
* **Fabric clock**: any `clk` with **at least 3 clk per oscillator period** (12 clk per machine cycle). Qix: 20 MHz /
  4 MHz = 5; Taito SJ: 48 MHz / 3 MHz = 16. `ce_4m` may jitter as long as every gap is >= 3 clk. The bench runs
  3..16 clk per period, fixed and jittered. Below 3 the core still works but bus accesses may slip into the next
  machine cycle.
* **Step** = what MAME's `execute_run()` does per loop iteration: take an interrupt if one is pending and `I` = 0
  (11 cycles: push PCL, PCH, X, A, CC; set `I`; load the vector), then fetch and run one instruction (HMOS cycle table of
  `m6805.cpp`; illegal opcodes, incl. `$8E` / `$8F` / `$42`, are 4-cycle no-ops), then update the timer.
* **Bus accesses** of a step happen inside its first machine cycle (MAME does them at the start of the instruction);
  after an interrupt entry, the first handler instruction accesses the bus in the first machine cycle after the entry's
  11 cycles. All port reads, port writes, RAM / register writes therefore carry MAME's cycle stamp.
* **/IRQ** is edge-latched exactly like MAME's `m6805_hmos_device::execute_set_input()`: a high-to-low change of
  `irq_n` sets the request, even if `irq_n` goes high again before the step starts; going high never clears it; it is
  cleared when the interrupt is taken and by reset. The request and the level seen by `BIL` / `BIH` are sampled once per
  step, at its start (none between an interrupt entry and the first handler instruction, as in MAME). The line level
  itself survives reset (MAME keeps `m_irq_state`): `irq_n` already low at reset release is not a new edge.
* **Timer request** is level-sensitive: it follows `TCR7 & ~TCR6` as last signalled (TCR write, or the counter reaching
  zero with `TCR6` = 0); taking the interrupt does not clear it (the handler must clear `TCR7`). Its line state also
  survives reset while the request is cleared (so after a reset with the line high, a new zero crossing does not request
  until a TCR write has signalled the line low again; MAME behaves the same).
* **Priority**: reset > /IRQ ($7FA) > timer ($7F8); SWI ($7FC) is an instruction, so a pending unmasked interrupt is
  taken before an SWI at the current PC.

## Behaviour (all from MAME)

* **Registers**: A, X, CC (8 bits: bits 7-5 are whatever RTI loaded, 0 after reset), PC (16 bits; the bus uses PC[10:0];
  JSR / BSR / interrupts push all 16 bits), SP = $60-$7F wrapping within that range. Reset: A = X = 0, CC = $08, SP = $7F,
  PC = word at $7FE.
* **Memory map**: $000 port A, $001 port B, $002 port C, $004-$006 DDR A / B / C (write only, read $FF), $008 TDR,
  $009 TCR, $00B PCR, other $00x read $FF; $010-$07F RAM (power-up 0, not touched by reset); $080-$7FF the loaded
  image. The CPU can not write the EPROM (no programming voltage input: MAME's `/VPON` stays high), so writes there do
  nothing; PCR reads `$FC | PCR1-0`, a PCR write sets `PCR1 = d1 | d0`, `PCR0 = d0`, reset sets both.
* **Ports**: DDR reset to 0; latches power up as $FF (port B: `PB_LATCH_INIT`) and are **not** changed by reset.
  Reads: `(latch & DDR) | (pin & ~DDR)`, port C upper nibble 1.
* **Timer**: TDR, TCR, 7-bit prescaler. Reset: TDR $FF, TCR $7F, prescaler $7F; the prescaler divisor and source are
  not reset (power-up /128 from the internal clock). Updated after every instruction and every interrupt entry by
  that part's cycle count: `ps = (prescaler & (2^div - 1)) + count; dec = ps >> div; prescaler = ps[6:0];` an interrupt
  request (`TCR7` set) when `TDR != 0` and `TDR <= dec`; `TDR -= dec`. Source (TCR5-4 or MOR5-4): internal clock,
  internal clock AND TIMER pin, off (frozen), TIMER pin. The TIMER pin is held high (no pin on this module; neither
  board drives it), so "pin" counts nothing (only masks the prescaler) and "clock AND pin" counts the clock.
  `MOR6` = 0 (programmable): TCR writes set divisor (TCR2-0) and source; TCR3 reads 0. `MOR6` = 1: divisor and source
  from MOR, TCR writes force TCR4, TCR3 reads 1. Writing TCR3 = 1 clears the prescaler. A TCR write keeps TCR7 only if it
  was 1 and the written bit 7 is 1. MOR is captured from the load port at $784.
* **Bootstrap area** $785-$7F7: MAME maps its own bootstrap ROM there; this core serves the loaded image (see
  "MAME relationship").

## MAME relationship

* Reference: MAME as of the copied files (md5 prefixes: m6805.cpp 0e922f20, m6805.h 662bcef5, m6805defs.h 45d2ce32,
  6805ops.hxx 6b821ac5, m68705.cpp 74795893, m68705.h 67f00ee6; the same files the Taito SJ core records).
* **P3 vs P5** (Taito SJ instantiates `M68705P5`, the boards say MC68705P3; Qix instantiates `M68705P3`): both are
  `m68705p_device` in MAME, same opcode / cycle tables, ports, timer and interrupt code. They differ in two places only:
  `get_mask_options()` (P3 masks MOR bit 3, SNM; MAME never uses bit 3, so no behavioural difference) and the contents of
  the bootstrap ROM region at $785-$7F7 (P3 CRC 696e1383, P5 CRC f70a8620), which is only executed in bootstrap mode
  (VIHTP at reset, not wired on either board) or read if the user program reads that area. One RTL serves both; the bench
  runs both references.
* **Bootstrap bytes**: a program that reads $785-$7F7 (e.g. an EPROM checksum over the full range) sees MAME's bootstrap
  bytes in MAME and the loaded image's bytes here. They agree if the game's 2K dump carries the bootstrap bytes at
  those addresses (normal for full-device dumps). Not checked here (ROM files were not opened): see `STATUS.md`.
* **Hardware vs MAME**: where they differ, MAME was followed: (1) MAME pushes CC with bits 7-5 = 0 (the chip pushes 1s);
  only visible to a program that inspects the stacked CC byte. (2) MAME times the TDR / prescaler update per
  instruction, not per machine cycle (a TDR read sees the value after the previous instruction). No datasheet was at
  hand to check further.
* **Scheduler**: MAME applies `/IRQ` changes coming from other devices at its timeslice boundaries (with Taito SJ's
  `perfect_quantum(10 us)`, within ~7 machine cycles); this core samples at every step start. Changes the MCU causes on
  itself (timer request, TCR writes) take effect before the next step in both.

## What changed vs md5 `80eaf616`

| Area | md5 `80eaf616` | now (MAME) |
|---|---|---|
| Cycle counts | every instruction 1 machine cycle long (LDA # 3, STA dir 6, DECX 5, BNE 5 ...); interrupt entry 12 | HMOS table (LDA # 2, STA dir 5, DECX 4, BNE 4, ...); entry 11; illegal 4 |
| Timer | TDR / TCR plain registers, no counting, no interrupt | prescaler, sources, PGM / MOR option, TIR / TIM, PSC, timer interrupt $7F8 (level request) |
| /IRQ | edge latch cleared 5 cycles into the entry (edges in those cycles lost); a low `irq_n` at reset release made an edge; BIL used the live pin | MAME's latch: cleared at the start of the entry; no edge from reset; BIL / BIH sampled at step start |
| PC / CC | PC 11 bits (PCH pushed as `{5'b0, PC[10:8]}`); CC 5 bits (RTI dropped bits 7-5) | PC 16 bits, CC 8 bits |
| Stack | SP 7 bits, no wrap (33rd push went below $60) | wraps within $60-$7F |
| I/O reads | DDRs read back their value; unmapped I/O read $00; PCR plain 8-bit register | DDRs / unmapped read $FF; PCR as MAME |
| Port latches | reset to PA $FF / PB $00 / PC $0 on every reset | power-up $FF (PB parameter), kept through reset |
| Clock | written for 20 MHz / 4 MHz enable | any ratio >= 3 clk per oscillator period |
| Lint | `wr_req` / `wr_addr` used before declaration, dated DIAG tags | Verilator `-Wall` clean, fwdref silent |

## Qix re-test notes (owner, after the desktop sync)

Qix is not on this laptop and was not touched. Things Qix's MCU program could notice:

1. **Speed**: instructions now take MAME's HMOS cycle counts; the old core was one cycle longer per instruction and per
   interrupt entry, so the MCU runs ~20-25 % faster. Any software delay loop or polling race with the main CPU (coin
   command handshake over port A / `pa_wr_stb`, the coin control /IRQ) changes timing.
2. **Timer counts now**: after reset TDR counts down from $FF (prescaler /128, internal clock), so a program using TDR as
   a scratch byte sees it change; if the program clears TCR6, zero crossings raise a timer interrupt through $7F8.
3. **/IRQ**: an edge during the first 5 cycles of an interrupt entry is no longer lost (it is taken after the RTI); an
   `irq_n` already low when reset is released no longer raises an interrupt; BIL / BIH see the level at the step start.
4. **Port latches** keep their value through reset and power up as $FF (old: PA $FF / PB $00 / PC $0 at every reset).
   Instantiate with `.PB_LATCH_INIT(8'h00)` to match MAME's Qix (coin lockout / counter on PB6 / PB7 at power-up); PC
   latch powers up $F (old $0, visible on `pc_out` regardless of DDR).
5. **Reads**: DDRs and unmapped I/O read $FF (old: DDR value / $00); PCR reads $FC-$FF.
6. Stack deeper than 32 bytes wraps (old: ran into RAM below $60); PC / CC widths only matter to unusual code.
7. Resources: + timer (8-bit adder, barrel shift, compare), 16-bit PC, 8-bit CC; RAM now synchronous-read (MLAB / M10K
   or registers, Quartus decides), EPROM M10K (the old `ramstyle = "M9K"` was not a Cyclone V block).
8. Clock: Qix's 20 MHz with a 4 MHz enable is within the contract (5 clk per period).

## Fleet copies

- Qix: old version md5 `80eaf616` (to be replaced by the owner after a hardware re-test).
- Taito SJ: `rtl/rodimus/mc68705p3/mc68705p3.sv`, still the old md5 `80eaf616` (instantiated by the dispatcher in
  pool slot `mc68705p3_0`; the Taito SJ owner copies the new file in, nothing else changes).

## License

BSD-3-Clause, see `LICENSE` (Rodimus; upstream attribution to MAME's copyright holders).
