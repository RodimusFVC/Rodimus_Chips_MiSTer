# ym2203sv — REPORT

Date 2026-12-03. Reference: MAME `ym2203_device` (`ymopn.cpp` md5 1e626660..., `ymopn.h`, `ymfm_mame.h`) on ymfm
(`ymfm_opn.cpp`, `ymfm_fm.ipp`, `ymfm_ssg.cpp`, `ymfm_adpcm.cpp` + headers), all compiled unchanged from `verify/mame/`
behind `verify/shim/` (exact half-chip-clock timer schedule, stream brought up to date every output sample, port
callbacks recorded). Fidelity: MAME's own `SSG_FIDELITY` = `OPN_FIDELITY_MED`. Tools: Verilator 4.204, g++ 16.2.
**Sim-verified, not yet in Quartus / HW.**

## Reference selftest (`make selftest`)

32 / 32 checks against values worked out by hand from the source: stream rate clock / 12 and 4 outputs, prescale
2D / 2E (only from 6) / 2F and the FM divisor, busy 32 x prescale clocks, timer A period (1024 - TA) x 12 x 6, flag
needs the enable bit, IRQ on / off, flag reset by 27 bit 4, load bit 0 stops the timer, SSG read-back of all 8 bits,
port A input / output / callback, data read above 0x0F = 0, SSG fixed volume 15 = 16382 after the averaging, key on /
attack at rate 62+. `make tables-check`: the RTL's sine / power / increment / detune tables equal ymfm's source.

## Lockstep (`make full`, one process at a time)

| | |
|---|---|
| runs | 24 (music, chaos, timers, ssg, edge, quiet x clk / ce 8, 12, 16 and 8-24 with jitter), **0 failed** |
| output samples | 32,000,020 (4 outputs + whole state compared at every one) |
| clocks | 4,992,249,603 (bus side compared every clk) |
| clock rates | 4 / 3 / 3.579545 / 1.5 MHz per power-on segment |
| **mismatches** | **0** |
| max tick-to-`sample_ce` | 172 clk (incl. queued events; at clk / ce 8 a tick has 96 clk, the queue absorbs the FM ticks) |
| coverage | **97 / 97 required bins hit, 0 holes** (103 bins seen) |

Compared every clk: `dout` for the current A0 and address latch (status incl. busy and flags; SSG registers; port
pins), `/IRQ` vs MAME's IRQ line and state, timer registers 24-27, address latch, prescaler, FM sample count & 15,
output sample index mod 12, both timers (running, chip clocks left), busy chip clocks left, port write callbacks
(count) and registers 14 / 15, port directions. Compared every output sample: SSG A / B / C and FM outputs; FM
registers as the RTL keeps them (operator RAMs, 6 frequencies incl. the channel 3 set, B0-B2, latches B8 / B9, mode
bits); key-on sources (normal, CSM; none at non-operator offsets); envelope counter, prepare counter, modified flag,
active mask; every operator's phase (20 bits), attenuation, envelope state, key, SSG-EG inversion; every channel's
feedback pipe; the 16 SSG registers, tone counters / states, envelope counter / state (mod 64), noise counter / LFSR,
the resampler's held values.

Required coverage bins (from MAME's side): all 8 algorithms with the channel active, feedback, all 8 SSG-EG modes
changing the inversion, SSG-EG restart, FM ticks at prescale 6 / 3 / 2, every resampler phase (4:3 steps 0-3, 2:3
even / odd, 1:3), every SSG envelope shape stepping and every holding shape at its end, noise period 0 and > 0, tone
period 0, envelope-driven and fixed SSG outputs, envelope transitions (attack -> decay / release, decay -> sustain /
release, sustain -> release / attack, release -> attack, ...), busy and status flags seen, SSG / port data reads,
IRQ rise / fall, timer A / B expiries, timer B loads, CSM expiries incl. in a tick's clk, CSM source pending,
channel 3 special mode active, key on / off, the periodic prepare (4097 samples), FM output clamped by roundtrip_fp,
prescale changes to 6 / 3 / 2, port A / B write callbacks, `/IC` resets incl. with running timers, power-on resets,
events in a tick's clk, prescale address writes. Per-run counts: `.../ym2203sv/full_results.txt`.

## Mutants (`make mutants`)

65 single-point RTL bugs over the bus side (prescaler rule, busy time, tick period, FM tick phase at prescale 6 / 3,
data read above 0x0F, port read / callback directions, timer A units, timer B phase, prescale-3 timer multiplier, flag
enable, CSM decode, reset keeping a timer), registers (key-on bit map, channel 3 key-on, special frequency latch, slot
map, special mode in CSM), phase (key code bit, fnum shift, detune sign, multiple 0), CSM channel, feedback shift,
algorithm 4 sum, active mask without prepare, CSM source never cleared, periodic prepare at 4095, envelope divider,
SSG (register 13 resetting the envelope, resampler 4:3 / 2:3 scales and held value, / 3, tone / envelope compares,
noise period 0 rule, LFSR tap, hold clamp, alternate, fixed-volume odd bit, mixer noise, amplitude table, reset of
noise / registers), SSG-EG / envelope (start inversion, release snap, hold levels, repeat phase reset, release forced
max, x4 increment, no change above 0x200, attack rounding, sustain 15, KSR, inversion cleared when off), operator
(inversion, quiet threshold, total-level scale):
**60 / 60 non-equivalent mutants caught, control passes; 5 survivors proven equivalent**
(log `.../ym2203sv/mutants.txt` = the 61-mutant run; the 4 replacement mutants and the 2 re-run ones are in the
`YM_MUT_ONLY` subset run, all caught):

| survivor | why it is equivalent |
|---|---|
| `inactive_channel_output` (inactive channels added to the sum) | a channel is inactive only if all four operators are in release at attenuation >= 0x380 at its prepare; release attenuation never falls, nothing but a key-on (which forces a prepare) restarts it, and at >= 0x380 the operator value is 0 (attenuation + level >= 0xE00 shifts the 13-bit power value to 0; above 0x380 ymfm returns 0 directly) |
| `feedback_in_when_inactive` (feedback input written while inactive) | by the same argument operator 1's value was already 0 in the last active sample, so feedback_in is 0 when the channel goes inactive, and writing 0 changes nothing |
| `csm_cleared_without_prepare` | the CSM source is only ever set together with the modified flag, so the next FM sample always prepares |
| `ssgeg_start_inv_without_enable` | with SSG-EG off, clock() clears the inversion in the same sample, right after start_attack |
| `quiet_threshold` (> vs >= 0x380) | at exactly 0x380 the operator value is 0 anyway (see the first row) |

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/ym2203sv.sv` + submodules at QLOG2 4 and 3, `verify/tb_top.sv`,
  `rtl/ym2203sv_fleet.sv` against `verify/scratch/chip_pool_pkg.sv` (master package + proposal): clean.
* `fwdref.py`: prints nothing. `q17_check.py`: 0 findings.

## Not measured: footprint estimate (no Quartus run)

Per instance, estimate **~1,000-1,300 ALMs**, ~950 registers, **4 M10K** (operator registers x 2, operator state,
sine / power ROM), ~6 MLAB LABs (event queue 16 x 25, frequencies 8 x 14, feedback 4 x 28, SSG engine copy and SSG
read-back 16 x 8 each), 0-2 DSP (17 x 4 multiple, 16 x 17 / 3; Quartus may build them in logic). For scale: ym2151sv
(32 operators, LFO, noise, stereo) is 1,187 ALMs in Quartus 17; this chip has 12 operators and no LFO but adds the SSG,
the resampler, SSG-EG and the prescaler-dependent timers. **lkage needs two instances (~2,000-2,600 ALMs).**

Reduction options if the TaitoZ80 fit needs them (each needs the campaign + mutants again):
1. **One engine for both lkage chips**: a dual-chip build (two register / state sets in the same M10Ks / MLABs, one
   sequencer and datapath; per FM sample 2 x ~49 clk, still far inside the budget at clk / ce 12) — estimated ~1.3 x one
   instance instead of 2 x. The largest single saving.
2. Registers into M10K instead of flops where they are wide and slow: the SSG counters and sums (~180 flops), the
   operator working copy.
3. `QLOG2` 3 (a smaller queue; any Z80 still meets the contract).
4. The SSG read-back copy could be dropped by reading the engine copy when the sequencer is idle (needs a read
   contract: `dout` valid from the read's 2nd clk).

## Differences from the standard / MAME, and open points

* **SSG = ymfm's, not ay8910.cpp**: MAME's YM2203 device uses ymfm's SSG (`ymfm_ssg_device_base`, no override), so
  `ay8910sv` is not reused; the SSG is always inside the chip (decided by the coordinator, 2026-12-03).
* **Fidelity locked to MAME's default (`OPN_FIDELITY_MED`)**: output rate clock / 12 with ymfm's resampler. MIN / MAX are
  not provided.
* **`m_sampindex` is a 32-bit counter in ymfm; the chip keeps it mod 12** (all its uses are mod 6 / 3 / 2 / 4). They
  would part after 2^32 output samples (3.6 hours at 4 MHz) because 2^32 is not a multiple of 3: from then on MAME's
  FM / resampler phase is shifted, which is a MAME artefact, not chip behaviour. Not reachable in the bench.
* SSG envelope state: ymfm's is a 32-bit counter; only bits 5..0 are ever read (the chip keeps 6 bits, the bench
  compares mod 64). Operator phase: ymfm keeps 32 bits, only bits 19..0 are ever read.
* Busy flag, prescaler, address latch, FM output, envelope / prepare counters are kept by `/IC`, as in MAME.
* Not modelled because MAME does not: the test register 0x21, the analog mix of SSG and FM.
