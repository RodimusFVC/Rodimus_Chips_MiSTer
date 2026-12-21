# cem3394 -- verification report (2026-12-18)

Chip: Curtis CEM3394 voice (VCO + wave shaper + VCF + VCA), one module for 1..6 voices (SAC-1 uses 6), time-multiplexed.
Oracle: MAME `cem3394.cpp` + `va_vco` / `va_vcf` / `va_vca` / `flt_rc` / `va_ops`. Defaults: Sente 6VB comps, Fs = 40 kHz.

## Results

| Check | Result |
|---|---|
| Lint (`verilator --lint-only -Wall`, 4.204, VOICES 1..6, no lint_off) | clean |
| fwdref (`tools/fwdref.py rtl/*.sv`) | clean |
| `grep -rnE 'for *\( *genvar\|\+\+' rtl`, `grep -rn SYNTHESIS rtl` | empty |
| RTL vs fixed model, lockstep, VOICES = 6 | 0 divergences: exhaustive (4096 codes x 8 registers, 32.8 M clk), 3 seeds x 4 random modes x 20 M clk (1 M frames), directed FIFO-edge x2, cal stop+restart, loud/saturation |
| RTL vs fixed model, VOICES = 3 and 1 | 0 divergences (8 M clk x 4 modes + exhaustive each) |
| State compared | all 128 registers of every voice at every `smp` (>= 250 M words) + outputs every clk |
| Mutants | 37 planted, 37 caught (`verify/run_mutants.py`) |
| Control path RTL vs fixed model | bit exact (the 128 registers include every derived parameter) |
| Control path vs MAME double formulas (all 4096 codes, `ctrl_acc`) | step rel 6.3e-7, inv-step 1.2e-7, res 6e-8, gain-comp 3e-8, cal-NCO words 6.8e-6 / 1.2e-4, mod gain 1.6e-6, pulse width + pulse levels exact, mixer / final gain abs 1.8e-5; flags (tri, saw, gain > 0.1, res > 3) 0 mismatches |
| Audio vs MAME double, scenario `music` (8 seeds x 6 s x 6 voices) | worst whole-run SNR 61.5 dB, worst 0.5 s segment 53.1 dB, worst error -87 dBFS |
| Audio, scenario `wide` (all registers over the datasheet range, res < 3.5, ff -3..+4 V) | worst whole-run 56.5 dB, worst segment 52.2 dB, worst error -83 dBFS. **Below the 60 dB target.** |
| Audio, self-oscillating / chaotic (`osc`, `cal`, `mixed`, `full`: resonance > ~3.9 or ff beyond range) | worst whole-run 1.5..4.7 dB: waveform SNR is meaningless there (phase drift), see "Open" |

## What "exact" means here

* Two references. `cem_ref.h` = double transcription of MAME (truth). `cem_fix.h` + `cem_prog.h` + `cem_prims.h` = the fixed-point
  model: straight-line C++ of the exact micro-programs over exact 36-bit integer micro-ops; the RTL must equal it bit for bit.
* Control path (code -> VCO step, 1/step, mixer weights, filter ff / mod gain, resonance, gain compensation, wave flags,
  pulse width, final gain, calibration step words): bit exact RTL = fixed model, and within the errors above of MAME.
* Audio path: fixed point (Q5.30, 36-bit) with table + lerp for tanh / blamp / 1/(1+x) / tan / dB-volume and one
  Newton step for the filter's alpha; judged by SNR against MAME double (above). Not bit-exact to MAME by construction.
* Control timing is the chip's own (one write per frame through the FIFO), not MAME's event time.

## Method

`verify/gen_cem3394.py` (single source) holds the audio program (122 micro-ops/voice-sample), 8 control programs (7..20
ops) and all tables, and renders (a) `rtl/cem3394_gen.sv` and (b) `verify/cem_prog.h`. `tb_cem3394.cpp` runs RTL and
`cem_fix.h` per clock (inputs identical, outputs every clk, RAM contents at each `smp`). Accuracy tools: `snr_cem`
(whole chip vs `cem_ref.h` with the identical noise stream), `ctrl_acc` (exhaustive control path), `dbg_cem`.
Mutants: single-bug copies of `cem3394.sv` / `cem3394_gen.sv` built under `verilator_local_files/.../mutants`.

## Architecture / resources (estimate, not synthesised: no Quartus here)

One 36-bit lane, one 36x36 signed multiplier (2-4 DSP, ~65 MUL/MAC per voice-sample), P = 6 slots per micro-op so the 5-stage
pipeline has no hazards (6 voices interleave, consecutive micro-ops of a voice are 6 clk apart). Frame (FS_DIV = 1000 clk):
load 3V | audio 122 bundles x 6 | control job <= 20 x 6 | drain | out 2V; longest ~890 clk (fits at V <= 6).

* Registers: about 1000 flip-flops (pipeline operands, product 68, results, FIFO pointers, xorshift 64, NCO 39 + 36, outputs 2 x 96).
* RAM: per-voice state 3 read copies x 1024 x 36 = 110.6 kbit (12 M10K); write FIFO 32 x 18 in MLAB; micro-code 207 x 62 = 12.8 kbit
  (~7 M10K); table ROM 7973 x 36 = 287 kbit (~29-32 M10K). Total about 50 M10K, 600-900 ALMs.
* The ROM is the big item (G1/G2/T/VOL tables at base + delta); shrinking it (quadratic interpolation, VOL table) is future work.
* Throughput: 6 voices at 40 kHz; each voice-sample 122 micro-ops x 6 clk per bundle leaves ~110 clk spare per frame.

## Deviations from MAME (and why)

1. One sample rate Fs = clk / FS_DIV for VCO, VCF, VCA. MAME runs the VCO at the machine rate and the VCF at 96 kHz with stream resampling.
2. Noise is a deterministic per-frame 64-bit xorshift (11-bit slices, +-1e-6) instead of MAME's rand noise; the float reference gets the same sequence.
3. Sync (hard sync) not transcribed: unused on the Sente board.
4. Control latency: one queued write per frame; a restart request waits until the FIFO is empty.
5. Filter cutoff clamped: fc/Fs <= 14.5 in the base word and a G2 table domain of 32 (inexact above ~580 kHz; the datasheet range -3..+4 V is inside).
6. Tables are baked for Fs = 40 kHz and the Sente components; regenerate (`CEM_FS_DIV`, constants at the top of the generator) for other boards.
7. `ext_in` is an input sample stream (0.25 V mixer weight, +-32768 = +-1.0), not MAME's stream input.

## "Not reproduced"

* MAME's floating-point noise source and its stream-time interpolation of CV changes (CVs apply at frame edges).
* Exact double-precision waveform in self-oscillation (res > ~3.9): the loop gain is >= 1, tiny errors grow, the phase drifts.
* Voltage steps between DAC writes (MAME's per-CV `set_voltage` caching is only a no-op guard; every code is applied).

## Places where MAME is known to simplify the real chip (future work, from its comments)

* Resonance gain: "trial and error" bass gain compensation 0.2 (`configure_bass_gain_comp`); datasheet says constant loudness.
* Resonance mapping: cv < 0 -> 0, else 4 * cv / 2.5 (datasheet: no resonance between 0..0.3 V, oscillation 2..3 V, typical 2.5 V).
* Filter modulation depth 1.98 instead of 2.0; "0.01x to 1.99x for simpler math"; 0 % and 100 % mod thresholds are ranges in the datasheet.
* Wave select uses midpoints of the datasheet bands because "some systems use voltages outside those ranges" (tri < 1.9 V, saw >= 0.35 V).
* Pulse width, mixer balance, volume curve (linear dB taper to 90 dB) are datasheet-style approximations; the external-input level is "unknown".
* AC coupling after the filter is a first-order RC (R 11 k) with the board's c_ac; output stage / DC offsets of the real chip are not modelled.
* VCO/VCF are idealised (polyBLEP / blamp VCO, TPT ladder with tanh) with a fixed bound on cutoff prewarp (0.75 * Fs/2, <= 16 kHz).

## Calibration-output decision

Built: `cal_max` (the step word of the fastest source, as `update_counter_0_timer` computes it from `vco_freq()` / `filt_freq()`
with the same selection rule: gain > 0.1, resonance > 3 -> filter else VCO) plus a ready-made NCO (`cal_tick`, `cal_active`,
`cal_restart`, `cal_stop`) that emits the timer events themselves, because the board needs events (counter-0 FF clock) at that
frequency with MAME's restart semantics, not just a number. A core that wants its own divider can use `cal_max` alone.

## Proposed pool struct pair (one clock domain, VOICES = 6)

```systemverilog
typedef struct packed {
    logic               wr;             // one clk: queue a DAC write
    logic [2:0]         voice;
    logic [2:0]         rsel;           // 0 vco freq, 1 final gain, 2 res, 3 filt freq, 4 mix bal, 5 mod amt, 6 pw, 7 wave sel
    logic [11:0]        dac;
    logic signed [15:0] ext_in;
    logic               cal_restart;
    logic               cal_stop;
} cem3394_i_t;

typedef struct packed {
    logic               smp;            // one clk: outputs below are new
    logic [95:0]        voice_out;      // 6 x signed 16 bit, voice v = [16*v +: 16]
    logic signed [15:0] mono_out;
    logic [35:0]        cal_max;
    logic               cal_tick;
    logic               cal_active;
    logic               ovf;            // sticky
} cem3394_o_t;
```

## Open questions

1. SNR target: `wide` worst whole-run 56.5 dB (target 60); `music` meets it (61.5). Limiter not isolated (tanh N, G1 N, VOL N changes did not move it).
2. Self-oscillating filter (res > ~3.9): waveform SNR unusable; a frequency-error figure (pitch) is the right metric and was not produced.
3. Register numbering is the Sente 6VB `m_dac_register` order, not necessarily "MAME's input order" in the brief: confirm.
4. ROM size (~50 M10K) is above the 25-35 hoped for; ok on a 553-M10K device, trim if the core is tight.
5. Fs = 40 kHz fixed; other boards need regenerated tables. `ext_in` level / sign vs the board's MM5837 route to be checked in the core.
6. Quartus 17 timing/fit not run (no toolchain here): the table-address path (add, 40-bit shift, clamp, offset add) is the likely longest.
