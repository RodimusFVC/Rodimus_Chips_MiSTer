# mc68705p3 — STATUS

**2026-12-10: P3 / R3 superset, md5 `c8b2cbb6`** (owner OK, for IremM75 Captain X). Parameter `R3` (default 0 = the
P3 / P5 exactly as `2da567a8`): 12-bit map, 8-bit port C, port D, MISC, ACR / ARR; inputs `pd_in` / `an_in` added
(ignored for P3). Master `mc68705p3_i_t` / `_o_t` widened as a superset (README "Superset note"). Verified:
* P3 regression: `make full` 108,280,327 steps, 0 mismatches, every opcode >= 192,830; `make mutants` 34 / 34
  (the 33 below with patterns moved to the AW form + MOR capture address), control passes.
* R3 vs MAME's own `m68705r3_device` (gen_ref.py now also cuts `m68705u_device` / `m68705r_device` /
  `m68705r3_device`): `make full-r3` 108,280,327 steps, 0 mismatches, every opcode >= 185,645; R3 mutants 11 / 11
  (port D, MISC, ACR bit 7, ARR channel, ARR MUX 4-7, $F39-$F7F hole, MOR at $F38, reset vector $FFE, port C upper
  half, MUX width, vector-fetch high bits); `make lint` clean for P3 and R3; selftest 59 / 59.
* Bench change: `power_on()` loads the image through `rom_wr` (MOR captured by the RTL) instead of poking the EPROM /
  MOR registers; it was the reason the MOR-address mutants could survive.
* In a core: IremM75 Captain X runs pixel-exact vs MAME in the full-board sim (the MCU builds the main CPU's
  decryption table). Not yet in Quartus / on HW.

Updated 2026-11-27. **Definition of done met in simulation** (lockstep vs MAME, mutants, lint); not yet compiled in
Quartus, not yet re-tested on hardware (Qix, Taito SJ).

## Done / verified
- `rtl/mc68705p3.sv` rewritten from MAME's 68705 model: HMOS cycle table, full timer (prescaler, sources, PGM / MOR
  option, timer interrupt $7F8), MAME's /IRQ edge latch and timer level request, 16-bit PC, 8-bit CC, MAME's I/O map.
  Port list unchanged; parameter `PB_LATCH_INIT` (default `$FF`) added.
- Reference `verify/m68705_ref.h` generated from the copied MAME files by `verify/gen_ref.py` (47 functions, the opcode /
  cycle tables, 6805ops.hxx and m6805defs.h whole); `ref_selftest` 59 / 59.
- Lockstep (`make -C verify full`): 108,280,327 steps, 0 mismatches, every opcode >= 198,842 executions; P3 and P5
  references; clock ratio 3..16 clk per oscillator period. Numbers below.
- Mutants (`make -C verify mutants`): 33 / 33 caught, control passes. Numbers below.
- `verilator --lint-only -Wall` (4.204) clean for the RTL and `verify/tb_top.sv`; `fwdref.py` prints nothing.

## Open (needs the owner)
1. Quartus 17 compile (area, Fmax at 48 MHz for Taito SJ). Expected: one 2K x 8 M10K (EPROM), a 128 x 8 RAM (MLAB /
   M10K / registers), a few hundred ALMs.
2. Copy `rtl/mc68705p3.sv` into Taito SJ (`rtl/rodimus/mc68705p3/`) and Qix (`rtl/cpu/`); Qix: instantiate with
   `.PB_LATCH_INIT(8'h00)` to match MAME's Qix driver, then the hardware re-test list in `README.md`.
3. Bootstrap bytes: check that each game's 2K MCU image carries MAME's bootstrap bytes at $785-$7F7 (P5 bootstrap CRC
   f70a8620, P3 696e1383). Only matters if a program reads that area; ROM files were not opened here.
4. Update the chips `README.md` row (proposed text in the hand-off report; not edited here).
5. Lineage question in the old LICENSE is moot: the new file keeps none of the old code; LICENSE now names MAME's
   holders.

## Findings worth keeping
- Gap 2 as briefed ("MAME treats /IRQ as a level") does not match MAME's source or its traces: `m6805_hmos_device::
  execute_set_input()` sets the /IRQ request on CLEAR->ASSERT and never clears it on CLEAR (only the timer input is
  level). Trace proof: `frontlin_mcu.trace` frame 401, host write $AD at 6793531.5 us, 68LRD at 6793552.0 us, then a
  $7FA vector fetch with no host write in between; `elevator_mcu.trace` frame 133 likewise. The core implements MAME's
  latch; the old core's extra interrupt has another cause (its +1 cycle timing, latch cleared 5 cycles into the entry,
  an edge made at reset release, or the glue).
- In MAME elevator's first boot (frames 0-130 of `elevator_mcu.trace`) the MCU stops after one exchange (no CLI, no
  timer setup, no further 68LRD) until the machine reset at frame 130 (cause not determined from the trace); after that
  it runs normally. Worth knowing when comparing the Taito SJ core's boot against MAME.

## Verification numbers (last run, 2026-11-27)
Full tables: `/Work/Projects/verilator_local_files/mc68705p3/build/full_results.txt`, `mutants.log`.

| | |
|---|---|
| steps | 108,280,327 (directed 5,880,327; every-opcode sweep 38,400,000; random programs 64,000,000); 27,070,075 on the P3 reference |
| mismatches | 0 (20 processes, 2 min) |
| compared at each step start | A X CC PC SP, 112 RAM bytes, port latches / DDRs, all output buses, TDR TCR prescaler divisor source option, PCR, /IRQ request + line, timer request + line |
| compared per step | cycle count; every bus write with its machine cycle (54,206,854 writes); `pa_wr_stb` count (873,446) |
| opcodes | all 256 (incl. illegal, $8E / $8F / $42) >= 198,842 (min $81), max 3,586,714 |
| /IRQ | 2,001,165 entries (716,287 taken after the line was released); 14,015,966 edges (2,363,178 steps with a 1-clk pulse, 1,087,075 on a step's first clk, 152,209 on its last), every oscillator phase; directed sweep of assert / release clk pairs; LATCH-mode (host write / 68LRD) scenario |
| timer | 1,450,438 timer entries; 1,211,682 zero crossings; every option (PGM / MOR) x prescaler x source with thousands to millions of counting steps each; TDR 0 / 1 / 2 / $80 / $FF; PSC |
| priority | /IRQ + timer pending together 425,611; SWI with a masked request 2,006,386; interrupt taken in place of an SWI 23,116; 5,652 resets (2,361 with the timer line kept over reset) |
| mutants | 33 / 33 (cycle counts x4, timer x9, interrupt / sampling x6, ALU / flags x7, stack / PC / CC x3, ports / registers x4); control passes |
| selftest | 59 / 59 |
| lint | Verilator 4.204 `-Wall` clean (RTL, tb_top); fwdref silent |

## Resume
`make -C verify build` then `/Work/Projects/verilator_local_files/mc68705p3/build/obj/Vtb_top directed 1 |
ops 0 255 2000 1 | rand 1000000 1` (append `p3` for the P3 reference; `VSTEP=n` traces step n per clk).
`make -C verify full | mutants | lint | selftest`; regenerate the reference with `make -C verify ref`.

## Bench notes (Verilator 4.204)
- Poking registers leaves flop-driven combinational nets stale (the input-dependent part re-evaluates on `eval()`, the
  rest only after an edge): the bench calls `Vtb_top::_eval_settle(top->__VlSymsp)` after every poke.
- The Verilator makefile forces gnu++14, so the C++20 bench is linked by hand (`Makefile`).
- Internal signals are reached as `top->tb_top__DOT__dut__DOT__<name>`.
- Never overwrite `verify/mame/*` or hand-edit `verify/m68705_ref.h` (generated by `gen_ref.py`).
