# ym2151sv — REPORT

2026-12-02. Yamaha YM2151 (OPM), own design, behaviour-exact to MAME's `ym2151_device` (ymopm.cpp + ymfm). Status:
🟢 round 2 (block RAM for ALMs, this report's RTL) on hardware in SegaSystem16, Atari68K, Williams (owner 2026-12-03:
"sound perfect"); lockstep vs MAME's own code 0 mismatches, 0 coverage holes, 102 / 102 mutants. About 1,050 ALMs
(jt51 ~1,170), 585 registers (jt51 ~1,400), 7 M10K (jt51 8), 0 DSP (jt51 1).

## Quartus 17.0.2 (Arcade-SegaSystem16, 5CSEBA6U23I7, core clock 50.35 MHz, next to jt51 for the A/B)

| | ALMs needed | registers | block memory bits | M10K | DSP | worst internal setup slack |
|---|---|---|---|---|---|---|
| jt51 (for scale) | 1,174 | 1,406 | 2,616 | 8 | 1 | - |
| ym2151sv round 0 | 1,502 (top 754, eg 162, lfo 167, op 121, pg 124, MLABs 140) | 890 | 17,728 | 5 | 0 | +0.031 ns (register RAM -> key-scaled rates -> envelope step -> w_att) |
| ym2151sv round 1 | 1,411 (top 760, eg 111, lfo 164, op 119, pg 108, MLABs 140) | 1,202 | 17,408 | 4 | 0 | **+4.337 ns** (pg phase table -> w_ph) |
| ym2151sv round 1b | **1,187** (top 493, eg 123, lfo 166, op 120, pg 118, MLABs 150 incl. the queue) | **565** | 17,408 | **4** | **0** | **+3.622 ns** (noise-waveform RAM -> LFO PM) |
| ym2151sv round 2 | **1,058** (top 514, eg 124, lfo 162, op 73, pg 119; SegaSystem16) / 1,047 (Atari68K) / 1,036 (Williams) | 588 | 22,032 | 7 | **0** | all three cores meet timing |

Round 1: the envelope split over S_A (key state, rates, sustain level, registered) and S_B (envelope
step) for that path; the 264 per-entry reset flags and their 32:1 read muxes replaced by a 32-clk clear sweep (`rst`,
`/IC`); the event queue (now 32 entries) in an MLAB instead of an M10K. Not done (would add an adder on the S_B phase
path): the phase table in 1 M10K instead of 2 (10-bit offsets from two bases).

Round 1 result: core clock back to +0.765 ns setup slack (round 0's -1.537 was the A/B mux in front of the s16b
mixer, fixed in the dispatcher); the chip's own worst path +4.337 ns. Registers rose because Quartus built the 32 x 20
queue from flops (plain `ramstyle = "MLAB"` with an asynchronous read is not inferred; ~640 registers). Round 1b: the
queue's ramstyle is `"MLAB, no_rw_check"` like the other MLABs (attribute only; the read and write addresses meet only
when the queue is empty or full, and a read in the write clk returns the old entry). Expected about 350 fewer ALMs and
640 fewer registers. Compiled: 1,187 ALMs / 565 registers, queue in one MLAB (core clock +1.024 ns).

Round 2 (owner: trade a few M10K for ALMs): the power table joins the sine table in one dual-port M10K ROM (512 x 12,
initialized from a generated function; the power read is one clk later, so the operator value lands in the next
operator's S_B and operator 4 takes an extra state S_D2: 115 -> 123 clk per sample); the operator registers move from
six MLABs into two M10Ks with byte enables (lanes 40 / 60 / 80 / A0 and C0 / E0) and the channel registers from four
MLABs into one (lanes 20 / 28 / 30 / 38). Compiled 2026-12-03 in all three cores: 130-150 fewer ALMs for 3 more M10K,
as expected. Inference confirmed in the RAM summary: the three register RAMs as simple dual-port M10Ks with byte
enables, sine + power as one true dual-port M10K ROM, the queue / operator state / channel RAM as MLABs. Core results:
SegaSystem16 35,036 ALMs, 547 / 553 RAM blocks, core +0.665 ns, HDMI +0.019 ns (sys/ placement); Atari68K 40,114 ALMs,
489 blocks, core +3.361 ns, HDMI +0.239 ns; Williams 17,601 ALMs, 433 blocks, core +1.893 ns, HDMI +0.465 ns.

## Summary

| | |
|---|---|
| Lockstep campaign | 19 / 19 runs (4 directed + 15 random), **40,347,816 samples**, 22,181,122,130 clk, **0 mismatches** |
| Clock ratios | clk / ce picked per segment from 2-16 (+ jitter), fixed 2 (the minimum), 14 (50 MHz / 3.58 MHz), 12 with jitter 3 (48 MHz / 4 MHz) |
| Bus side (every clk) | `dout` for the current A0, `irq_n`, busy time left, timers (running, chip clocks left), flags, regs 0x10-0x14, address latch, reset-line state, CT pins, sample count |
| Synthesizer (every sample) | both outputs + stream divisor / floats, every register bit ymfm reads, key-on sources, envelope counter, LFO counter / AM, noise LFSR / counter / state, written noise-waveform entries, modified flag, prepare counter, active mask, all 32 operators (phase, attenuation, state, key), all 8 channels (feedback pipe) |
| Stimulus volume | 126 power-ons, 974 `/IC` resets, 2,101,302 data writes |
| Coverage | **0 holes** over the campaign (bins: 8 algorithms, 8 feedbacks, DT1 0-7, DT2 0-3, MUL 0-15, KS 0-3, 8 blocks, 16 key codes, LFO waveform x AM / PM, PMS 1-7, AMS 1-3, AM enable, L / R 0-3, noise at all 32 frequencies, noise LFO waveform, LFO reset, high LFO rates, the 5 phase-table branches (normal, octave down, lowest step, one / two octaves up, highest step), key on / instant attack / key off / attack -> decay / -> sustain, every envelope state, 4097-sample prepare, frozen feedback of inactive channels, channel output off, both output clamps, `/IC` reset with timers running and writes while `/IC` is low, events in / before / after a tick clk and during a computation, timer A / B expiries, expiry without enable, flag resets, IRQ edges, CSM between samples and in a tick clk, expiry + write in one clk, timer stops, timer B loads at all 16 phases, busy reads, CT pin changes) |
| Invariants | operator-RAM same-address read + write outside the clear sweep: 0; register RAM written while computing: 0 |
| Timing | worst sample computation **123 clk** (contract <= 123); queue peak **15 / 32** |
| Mutants | **102 / 102 caught**, control passes (one equivalent and one weak mutant replaced; one test gap closed, see below) |
| Reference selftest | **86 / 86** |
| Lint | Verilator 4.204 `-Wall` clean: `ym2151sv` (QLOG2 5 and 3), `tb_top`, `ym2151sv_fleet` vs the master `chip_pool_pkg.sv`; fwdref silent; q17_check 0; `gen_tables.py --check` match |
| Toolchain | Verilator 4.204, g++ 16.2.1; no Quartus compile (owner's tool) |

Campaign results: `$OUT/full_results.txt` (md5 8422808c); mutants: `$OUT/mutants_results.txt` (md5 4ca264af);
`$OUT` = `/Work/Projects/verilator_local_files/ym2151sv/build`.

## Mutants

102 single-point bugs over all seven RTL files (bus side, timers / status / busy / CT, register decode and byte lanes, clear sweep, prepare /
key sources / CSM, algorithms and modulation, envelope, phase generator, operator output, LFO / noise, output format), each
built and run on directed + 4 random tests until the first mismatch. All caught; most by the directed run, a few by
the random runs (`/IC` clearing the CT pins, timer B re-arm phase, CSM after the tick, attack rate 62 stepping, register
20 reset value). Equivalent mutant found in the first round and replaced: "inactive channel updates its feedback input"
(a channel only goes inactive when operator 1 has been silent since the sample before, so its feedback input is 0
either way); replacement "active mask from operator 1 only" is caught. Weak mutant found in round 1 and replaced:
"/IC pops without waiting for the clear" still clears right after the pop, so it differs only when the `/IC` queue
entry also carries a write or a tick (none in the mutant tests); the direct bug "the clear sweep skipped" is caught.
Test gap closed in round 2: "timer B re-arm with the phase" survived once (round 2's longer computation shifted the
random interleaving). Timer B's period is a multiple of 16 samples, so the re-arm phase only matters when the load
lands in the clk right after a tick (the expiry then shares a tick's clk); the directed run now loads timer B exactly
there four times and catches it.

## Files (md5)

| File | md5 |
|---|---|
| `rtl/ym2151sv.sv` | 79ec31f1b057e5087805fbcb28f5f78f |
| `rtl/ym2151sv_eg.sv` | 61c1ce8180da462525877a20f7d65646 |
| `rtl/ym2151sv_op.sv` | 55924618189aec3cdc2e1813c184eb54 |
| `rtl/ym2151sv_pg.sv` | db305156b4b8e476f058a828bc333f4c |
| `rtl/ym2151sv_lfo.sv` | 03f43d31714865945849c32f3e572ad2 |
| `rtl/ym2151sv_fp.sv` | 98600ac127c627f4bde2a54e6f6d5254 |
| `rtl/ym2151sv_tables.sv` | 40ceaf4b3ebada755c30e653212f6f85 |
| `rtl/ym2151sv_fleet.sv` | f677a2bce83181028a89486f1456680e |
| `verify/pool_type_proposal.sv` | 3218d87b5597b01719401e7a2f5fdaa1 |
| `verify/tb_ym2151.cpp` | bf3b71dc9c865a23050fc7e299532b93 |
| `verify/tb_top.sv` | cb2f65c853374be4f489061b792912d4 |
| `verify/ref_api.cpp` | 9ea044efd66b14fc0d6ee4163aa54e0e |
| `verify/ref_api.h` | 1cf376926cd1ff60aca1821fd1bbfc51 |
| `verify/ref_selftest.cpp` | daa933e603dd56d435c4354f716cf3ba |
| `verify/gen_tables.py` | c38b0bc031cd6a032c8febfb8732b22a |
| `verify/run_full.py` | 5425118b784ebe0a2cd9300db4f70dd3 |
| `verify/run_mutants.py` | 9d6f1adb637bae17fe34057e96e0ac7a |
| `verify/Makefile` | 108862cb42ece77554b0132ff7593655 |
| `verify/shim/emu.h` | ac77ed9dbb2b84c43f36208390c4a1b4 |
| `verify/shim/opm_access.h` | 327cc95b793e9d12385782f75b8cf917 |

`verify/mame/*`: copied unchanged from the MAME tree (`cmp` clean); `ymfm.h`, `ymfm_fm.h`, `ymfm_fm.ipp`, `ymfm_ssg.h`
and `ymfm_mame.h` are also identical to ym3526sv's copies.

## Not done / open
- Round 2 compiled and on hardware in the three cores (owner 2026-12-03).
- Master pool types (`verify/pool_type_proposal.sv`) not added; per-core jt51 swaps not started (see `STATUS.md`).
