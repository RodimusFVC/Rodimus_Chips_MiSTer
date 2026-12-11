# via6522 — verification report

Written 2026-11-24. Paths are relative to `verify/`. Build output lives outside the repo (`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/via6522/` by default, `OUT=` / `VIA_OUT=` override).

## Result

Run 2026-11-24 on the laptop (Verilator 4.204 at `/usr/local/bin`; Verilator 5.054 at `/usr/bin` for the second lint). Build output: `OUT=/Work/Projects/verilator_local_files/via6522/build2`. RTL md5 5338596f.

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, `via6522` + `tb_top` (no lint_off), 4.204 | clean, no warnings |
| same, 5.054 | clean |
| `ref_selftest` (reference vs hand-derived MAME values) | 200 checks, 0 failed |
| `fwdref.py rtl/via6522.sv` | prints nothing |
| Quartus 17 subset greps ([[Quartus 17.0 SystemVerilog subset]]) | no loops, size casts, assignment patterns, `inside`, expression bit-selects, `$clog2` |
| Lockstep, directed | **0 divergences**, 2,320,451 clocks × 2 instances |
| Lockstep, random | **0 divergences**, 8 seeds × 4 M clocks × 2 instances (with directed: 32,927,010 + 19,204,105 VIA cycles) |
| Lockstep, soak | **0 divergences**, seeds 1001-1032 × 8 M clocks × 2 instances (256 M clocks each) |
| Coverage | 132 gates × 2 instances, 0 holes; the 4 unreachable-branch counters 0 |
| Mutation controls (49 single-bug RTL copies) | 49 caught, 0 survivors; again 49 / 49 with the bench comparing only the chip's outside (`--ext-only`) |
| Quartus 17.0 standalone (5CSEBA6U23I7, registered test top, 96 MHz) | via6522: 466.9 ALMs, 829 ALUTs, 306 registers, 1 DSP (T2 8-bit delay multiply), 0 M10K; fmax 105.11 MHz slow 100C / 98.26 MHz slow -40C; setup slack +0.903 / +0.240 ns, hold positive; synthesis 0 warnings |
| Hardware | not yet |

## Method

1. **Reference.** `via_ref.h`: line-for-line transcription of MAME 0.289 `6522via.cpp` / `.h` (md5 434aa910…, 608c6a48…): every device function, MAME's member names, macros and control flow. Only the time base is replaced, mechanically:
   - `machine().time()` → an integer phi2 cycle count; `clocks_to_attotime(n)` → n; `clocks_since(t)` → now − t (MAME's `clocks_since()` exists to make exactly this integer exact).
   - `emu_timer` → an expiry cycle, NEVER after a one-shot fires unless the callback re-adjusts it (MAME `execute_timers` / `schedule_next_period`).
   - The scheduler → every timer due this cycle fires in MAME's list order (expiry, then adjust order) before the cycle's bus access.

   Read handlers are unset (pins come in through `write_pa` / `write_pb`, MAME's "real 6522" path). Write handlers record their value, and the bench checks they always equal the outputs it compares. Bench-only lines are marked `// bench`.
2. **Why timers fire before the access.** That is MAME's order for a 6502 at the VIA clock (System 1). A VIA write that arms a timer aborts the timeslice, and MAME's 6502 stops right after that access (`m6502make.py`: `icount--; if (icount <= 0) return` after every access). So the CPU never runs past an expiry. MAME's "hold at 0 until the tick" branches (`get_counter1_value`, `get_counter2_value`, `reanchor_counter1`) serve CPUs that overshoot; under this order they cannot run. The bench counts them and fails if any is non-zero (all 0).
3. **RTL encoding of MAME's closed forms.** MAME computes the T1 / T2 counters from the time since a write; the RTL keeps registers holding this cycle's value:
   - `c1`: 17 bits; 0x1FFFF is the $FFFF cycle after 0, then the latch (MAME's `m_t1_value == 0xffff` reads as −1).
   - `c2f`: T2 counting down from its last underflow (`m_time2`).
   - `hi8:lo9`: T2 in 8-bit mode (`m_t2_start` / `m_t2_load`).
   - `pcnt`: the PB6 counter (`m_t2ch:m_t2cl`).

   The T1 / T2 / shift / CA2-pulse / delayed-SR-IRQ timers are countdowns in ce cycles (fire at 1, 0 = never).
4. **Same-cycle order.** MAME has none between a CPU access and pins; both sides use this one: timers, bus access, pins PA, PB, CA2, CB2, CA1, CB1 (data before strobes), then `res` (bus ignored).
5. **Lockstep** (`tb_via.cpp`):
   - Instance 0 gets `ce` every clock. Instance 1 gets a random `ce` (phases of 15-100 %), with every bus / pin input randomised on its non-ce clocks.
   - Every ce clock: `dout` for the `rs` driven that clock, access or not, against the reference's side-effect-free read after the cycle's timers. On reads the reference's real read value must match too.
   - Every clock: all outputs, plus 38 internal state fields mapped from MAME's state.
6. **Directed:**
   - Every register read from power-on, then written and read back.
   - T1: 4 modes × latch 0 / 1 / 2 / 3 / 16 × 7 probes at every offset.
   - T1 latch $FFFF: the late start, latch writes at the −1 state and at the reload $FFFF, and one full period.
   - T2 one-shot: 4 latches × 6 probes at every offset, with PB6 pulses.
   - PB6 counting 0-3 × pulse spacing 1-3 × switch back at every phase; a PB6 underflow with T2 inactive.
   - T2 8-bit in modes 1 / 4 / 5 × latch × high byte × T2LL / ACR writes at every offset.
   - The SR: all 8 modes × T2LL 0 / 1 / 3 × 5 probes, with an external CB1 clock of period 1-4.
   - Every PCR CA / CB mode × CA1 / CB1 polarity.
   - Latching × DDR mixes × PB7.
   - RES at 40 offsets of a busy setup.
7. **Random:** per-instance phases with a focus (T1 / T2 / SR / handshake / mix / chaos), an external CB1 clock, a PB6 pulse train, RES pulses and rare power-on resets. Latch values are biased small; 15 % of phases use full-range values.
8. **Mutation controls:** 49 single-bug copies of the RTL (directed + 2 seeds × 0.5 M each). All caught, also with `--ext-only`.

## What the bench covers

Coverage gates, each non-zero per instance:
- **T1:** ticks in one-shot and free-run, each with and without PB7; T1CH write with PB7; latch 0 in free-run; latch writes at the post-0 $FFFF and at a reload $FFFF; latch write in the tick cycle; read in the tick cycle; T1CL read clearing the flag; ACR7-6 change while armed; a full $FFFF period.
- **T2:** 16-bit and 8-bit ticks; read in the tick cycle; T2CL read clearing the flag; reads while armed, free-running, and in 8-bit mode past the first underflow; PB6 counts; PB6 underflow active and inactive (smallest gate, 11 / 6); T2CH write in PB6 mode; ACR into PB6, and out of it active, inactive, and inactive at $FFFF; RULE-1 writes, and reads where they are visible; 8-bit mode changed while armed.
- **SR:** shifts in all 8 modes; mode-4 rotations; the SR interrupt in modes 1 / 2 / 3 / 5 / 6 / 7; SR reads with and without restart; SR writes in each mode; ACR mode change with the clock running; ACR into a T2 mode with the clock idle; ACR into mode 0 with CB1 low; the delayed IRQ; two shifts in one cycle; clock ticks blocked after the 8 bits.
- **Control lines:** CA1 / CB1 active edges of both polarities; CA2 / CB2 input interrupts in all 4 input modes; CA2 handshake low on read and on write, high on CA1; CA2 pulse and its end; CB2 handshake and "pulse"; fixed CA2 / CB2 levels; latching on CA1 / CB1 and latch capture on ACR enable; PA read of an output bit pulled low; IRB with PB7 from T1.
- **IRQ:** assert, and release by IFR write, IER write and read side effect; IFR write clearing several flags.
- **Reset:** RES with timers running; RES with a bus access; power-on reset with T1 armed.
- **Bus:** reads and writes of all 16 registers.

## The rig can fail

Columns: first divergence with the full compare, then with `--ext-only`. Every entry is instance 0 unless it says "inst 1".

| Mutant | Full compare | `--ext-only` |
|---|---|---|
| t1_start_period_n3 | cycle 31, t1tmr | cycle 51, irq_n |
| t1_freerun_period_n1 | cycle 1326, t1tmr | cycle 1327, dout |
| t1_oneshot_rearms | cycle 51, t1tmr | cycle 82, irq_n |
| t1_pb7_no_toggle | cycle 65950, pb_o | cycle 65950, pb_o |
| t1ch_pb7_stays_high | cycle 65948, pb_o | cycle 65948, pb_o |
| t1_anchor_ffff_kept | cycle 131848, c1 | cycle 131849, dout |
| t1_load_ffff_normal | cycle 131830, c1 | cycle 131849, dout |
| t1_reload_old_latch | cycle 90, c1 | cycle 92, dout |
| t1cl_read_no_clear | cycle 66, irq_n | cycle 66, irq_n |
| t1lh_write_no_clear | cycle 342, irq_n | cycle 342, irq_n |
| t2_period_n1 | cycle 39, t2tmr | cycle 197476, dout |
| t2_8bit_delay_n3 | cycle 478074, t2tmr | cycle 478076, irq_n |
| t2_armed_read_off1 | cycle 197476, dout | cycle 197476, dout |
| t2_after_tick_fffe | cycle 197477, dout | cycle 197477, dout |
| pb6_counts_rising | cycle 197963, pcnt | cycle 197964, dout |
| pb6_irq_when_inactive | cycle 281356, irq_n | cycle 281356, irq_n |
| acr_to_pb6_no_minus1 | cycle 197959, pcnt | cycle 197960, dout |
| acr_from_pb6_n1 | cycle 203220, t2tmr | cycle 203221, dout |
| t2_8bit_reload_old_ll | cycle 198302, lo9 | cycle 478098, dout |
| t2_8bit_no_borrow | cycle 132174, hi8 | cycle 198122, dout |
| sr_out_lsb_first | cycle 635726, cb2_o | cycle 635726, cb2_o |
| sr_irq_count_1 | cycle 635748, dout | cycle 635748, dout |
| sr_mode4_interrupts | cycle 636136, irq_n | cycle 636136, irq_n |
| sr_in_irq_at_once | cycle 630149, dout | cycle 630149, dout |
| sr_o2_every_2 | cycle 630134, shtmr | cycle 630135, cb1_o |
| sr_read_always_restarts | cycle 11, scnt | cycle 630280, cb1_o |
| sr_write_o2_start_3 | cycle 630132, shtmr | cycle 630134, cb1_o |
| acr_t2sr_first_edge_2 | cycle 198120, shtmr | cycle 927383, cb1_o |
| ext_out_on_rising | cycle 538491, scnt | cycle 538497, cb2_o |
| mode0_no_cb1_shift | cycle 532634, scnt | cycle 532765, dout |
| ext_in_old_cb2 | cycle 532634, sr | cycle 532897, dout |
| ca2_pulse_never_ends | cycle 923297, ca2_o | cycle 923297, ca2_o |
| cb2_datasheet_pulse | cycle 923336, cb2_o | cycle 923336, cb2_o |
| ca2_read_no_handshake | cycle 923272, ca2_o | cycle 923272, ca2_o |
| ca2_edge_polarity | cycle 922635, ifr | cycle 922643, irq_n |
| ca1_latch_old_pins | cycle 923917, lat_a | cycle 923918, dout |
| cb1_latch_no_pb7 | cycle 924315, lat_b | cycle 924316, dout |
| acr_latch_no_capture | cycle 923915, lat_a | cycle 927132, dout |
| pa_read_no_wired_and | cycle 923959, lat_a | cycle 923974, dout |
| pa_read_live_pins | cycle 923912, dout | cycle 923912, dout |
| ifr7_ignores_ier | cycle 532635, dout | cycle 532635, dout |
| read_before_timers | cycle 1579, dout | cycle 1579, dout |
| irq_ignores_ier | cycle 532634, irq_n | cycle 532634, irq_n |
| ier_write_no_set_clr | cycle 927359, irq_n | cycle 927359, irq_n |
| res_keeps_ier | cycle 924579, ier | cycle 924581, irq_n |
| res_bus_not_ignored | cycle 943450, t2ll | cycle 943481, dout |
| pb7_oe_ddr_only | cycle 65946, pb_oe | cycle 65946, pb_oe |
| ce_ignored | inst 1 cycle 1, c1 | inst 1 cycle 2, dout |
| rst_pins_not_tracked | cycle 1039678, in_a | inst 1 cycle 1497536, dout |

## MAME behaviour kept where a datasheet differs

There is no 6522 datasheet on this machine. The first two items are stated by MAME's own source; the rest are **#unverified** against a datasheet.
- **CB2 pulse mode (PCR7-5 = 101) works as handshake.** `m_cb2_timer` is allocated with an empty delegate, and the scheduler skips null callbacks, so CB2 stays low until a CB1 active edge (MAME's to-do: "Pulse mode handshake output"). CA2 pulse mode does end after one cycle.
- **T1 reloads after time-out in one-shot mode too** (MAME: "latch .. 1, 0, $ffff, latch"). Only the interrupt and the PB7 toggle are one-shot.
- Timers run N + 2 whole cycles.
- SR mode 0: CB1 rising edges still shift CB2 in and step the counter, with no interrupt.
- Enabling latching in ACR captures the current input.
- T2 in SR modes 1 / 4 / 5 is 8 bits wide. Its one interrupt comes lo + hi × (T2LL + 2) + 2 cycles after the T2CH write, fixed at the write.
- SR interrupt timing: on the 8th rising edge in modes 5 / 6; one cycle later in modes 1 / 2; at once on the 8th shifting CB1 edge in modes 3 / 7; never in mode 4.
- The first CB1 edge after an ACR write into a T2 mode comes T2-low + 3 cycles later. After an SR access with the clock idle it comes T2LL + 2 cycles later (T2 modes) or 2 cycles later (phi2 modes).

## Changes from MAME

1. **RULE-1:** a T2LL write re-anchors the 8-bit T2 closed form, as MAME's `reanchor_counter1()` does for T1. MAME's form uses the current T2LL for the whole history since T2CH; its comment states the intent, "the low byte reloads from T2LL via $ff". In the run, 148 k and 82 k reads were exercised where unmodified MAME differs, and the RTL matches the RULE-1 reference on all of them. The T2 interrupt time, the shift clock and every other mode follow MAME unchanged.
2. **One integer reading:** ACR leaving PB6 mode with T2 inactive and the count at $FFFF computes `clocks_to_attotime((u64)-1)`. MAME's result then has a clock-dependent offset (+$0BC6 at 1.789772 MHz, +$04F4 at 1.789773 MHz, none at 1 / 2 / 8 MHz). The reference and the RTL continue from $FFFF.
3. **Board conventions:** pins are sampled once per ce, and the power-on reset loads the pin trackers from the pins.

## Rerun
```
cd verify
make selftest OUT=<dir>
make lint
make build run OUT=<dir>
VIA_OUT=<dir> python3 -B -I run_mutants.py
VIA_OUT=<dir> python3 -B -I run_mutants.py --ext-only
```
