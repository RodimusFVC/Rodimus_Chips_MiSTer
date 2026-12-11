# ym2151sv — STATUS

Updated 2026-12-03. 🟢 round 2 on hardware in all three fleet users (SegaSystem16 incl. 7751 speech via CT1 / CT2,
Atari68K, Williams; owner: "sound perfect"), replacing jt51 (removed from the cores, the master and this repo). Sim:
lockstep vs MAME 0 mismatches, 0 holes, 102 / 102 mutants. Quartus: about 1,050 ALMs, 585 registers, 7 M10K, 0 DSP;
every core meets timing. Numbers per round: `REPORT.md`.

## Next (owner)
1. Optional polish (not planned): clock-for-ALM trades, all exact: serial multiply for the LFO depths (~50-60
   ALMs), one shared adder for the modulation sums (~15-20), alternating L / R accumulator (~20), top-module muxes
   (~50); the phase table in 1 M10K (two-base 10-bit offsets, a few ALMs, frees a block). Each needs the full campaign
   + mutants again; cores re-sync byte-identical.
2. Shared engine (the plan agreed 2026-12-02): once ym3526sv has run on hardware too, pull the common engine
   (envelope generator, operator output, DAC format, tables; parameters for operator count / features) into one module
   set, then re-run both lockstep benches (each compares bit for bit against MAME, so a refactor that breaks anything
   shows up at once). ym2413sv is the third user; OPN (YM2203 / YM2612) later. **Done 2026-12-03 in sim**: the
   engine is `../fmsv` (fmsv_rate / eg / op / fp / tables), campaign report byte-identical to round 2, mutants 102 /
   102; built and on HW in the three cores (owner 2026-12-03). See `../fmsv/STATUS.md`.

## Resume
`make -C verify selftest lint build quick` then `make -C verify full JOBS=2` / `make -C verify mutants JOBS=2`
(OUT = /Work/Projects/verilator_local_files/ym2151sv/build; at most 2 heavy jobs on this machine). Bench:
`$OUT/obj/Vtb_top rand <samples> <seed> [ce_period [jitter]]` or `directed <seed>`; env `YM_STOP1=1` stops at the first
mismatch, `YM_DBGS=<sample>` prints every operator's phase step (RTL) and MAME's for that sample;
`YM_MUT_ONLY=1,5` limits `run_mutants.py` to those mutants (`--check` only verifies the patterns). Regenerate the RTL
tables with `make -C verify tables` (never hand-edit `rtl/ym2151sv_tables.sv`, never edit `verify/mame/*`).

## Bench notes
- Internal signals are reached as `top->tb_top__DOT__u__DOT__<name>` (`u_lfo__DOT__`, `u_pg__DOT__` for the
  submodules; Verilator `--public-flat-rw`).
- The reference runs in real time (shim attotime = exact half chip clocks); the bench mirrors the RTL's event capture,
  moves the reference to each clk's time (firing MAME's timers), compares the bus side every clk, applies the clk's
  `/IC` edge and write, and snapshots MAME's state at each tick for the comparison at the RTL's `sample_ce`. A CSM
  expiry in a tick's clk is applied by the RTL at the end of that sample (`cx_after`), so the bench adds the CSM
  key-on source and the modified flag to that sample's expected state.
- Verilator zero-initialises the noise-waveform RAM, so "entry 0 not yet written" is only testable after a power-on
  without rebuilding the model: the directed run does that (and random runs do it at times).
- Stimulus keeps the README bus contract (>= 9 clk between data writes); a queue overflow stops the run as a bench
  error. The queue-full path (`ovf`) is outside the contract and not exercised.
- The Verilator makefile forces gnu++14, so the C++20 bench and the reference objects are linked by hand (Makefile).

## Fixed during the work
- Found by the bench: the channel RAM was written at the next channel's address (the write shared the S_E read
  address); LFO PM scaling used `>>>` on an unsigned concatenation, so negative PM shifted logically (needs `$signed`).
- Found by review / lint before the first run: envelope state changes (attack -> decay, decay -> sustain) only on
  envelope clocks (OPM clocks the envelope every 3rd sample); the phase table's octave-underflow index and
  octave-overflow shift; the S_E operator RAM address width.
- Timing, not behaviour: the operator output moved one clk later (S_C -> the next S_A) so the phase step chain and
  the sine lookup are in different clks.
