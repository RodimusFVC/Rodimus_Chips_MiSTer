# ym3526sv — STATUS

## 2026-12-11/12: TYPE 2 (YM3526 / YM3812 chosen at run time) — 🟡 sim-verified, not compiled in Quartus, not on HW
Owner-approved 2026-12-11 for Arcade-TehkanZ80 (OPL pool 3 -> 2 instances). New input `opl2` (TYPE 2 only: 1 =
YM3812, taken while `rst` is high, held until the next reset; the ay8910sv TYPE 4 contract). The three `OPL2` uses
(0xE0 RAM write, `cws`, WSE write) now read `osel` = the constant `TYPE == 1` on TYPE 0 / 1 (`g_fix`, `opl2` unused),
the latch on TYPE 2 (`g_dyn`). Also `i++` -> `i = i + 1` in the two procedural reset loops (fleet Quartus grep).
Master `chip_pool_pkg::ym3526_i_t` + `opl2` (last field, superset). RTL md5 bcc5f810, fleet 99f91ff2, master pkg
3b0db1d2, bench `tb_ym3526.cpp` (TB_CHIP / TB_SEL, own noise generator on `opl2`: stimulus unchanged).
- (a) TYPE 0 / 1 unchanged: baseline before the edit (old RTL + bench, `$VLF/ym3526sv/base`) and after
  (`build/full_results.post01.txt`): both `full_results.txt` md5 **569f589d** (= the 2026-12-03 record), byte-identical:
  YM3526 45,459,658 samples / 25.34 G clk, YM3812 45,451,684 / 24.49 G clk, 0 mismatches, 0 holes. After the edit the
  `opl2` pin carries the wrong value in the `rst` clks and noise outside.
- (b) TYPE 2 (`make full` configurations 2 / 3, `build/full_results.t2.txt` md5 5ee8c4ce): `opl2` = 0 vs MAME YM3526
  and `opl2` = 1 vs MAME YM3812, same stimulus as 0 / 1: 0 mismatches, 0 holes (494 / 500 bins incl. 4 `opl2` bins);
  every per-run line and every coverage count identical to TYPE 0 / 1. `opl2` = 0: 719 writes setting 0x01 bit 5,
  60,609 writes to 0xE0-0xF5, no effect (as MAME's YM3526); 73 / 102 resets, the first `rst` clk of each carries the
  wrong value.
- (c) `make controls` (TYPE 2 with the wrong `opl2`): obj5 (YM3812 stimulus, `opl2` 0) caught in 5 / 5 runs (sample
  1-14,934, WSE / 0xE0 register compare); obj4 (YM3526 stimulus, `opl2` 1) caught in 3 / 5 (output mismatch at sample
  8,704 / 50,693 / 77,756); the other 2 never set 0x01 bit 5, where a YM3812 is identical to a YM3526 (n/a, counted).
- Run times (one process, nice 19): campaign per TYPE pair 97.6 min (baseline) / 93.9 min (TYPE 0 / 1 after) / 94.6
  min (TYPE 2); controls 18 s; selftest + lint + 6 builds 19 s. `make full` now runs all four configurations
  (~3.2 h at JOBS=1, ~1.6 h at 2). Lint clean TYPE 0 / 1 / 2 (+ fleet TYPE 2 vs the master pkg), selftest 61 / 61.
  Mutants not re-run (`run_mutants.py` pattern updated to `osel`).
- Users: TehkanZ80 (slot 0 TYPE 2, copy bcc5f810 / 99f91ff2). **Technos6502 needs sync + tie-off** (its owner):
  `YM_IDLE` assignment pattern + `maniach_board.sv` field writes need `opl2: 1'b0` / `ym3526_0_i.opl2 = 1'b0`.

Updated 2026-12-03. 🟢 YM3526 on hardware: Technos6502 maniach / maniach2 (owner 2026-12-03: "works great").
YM3812 (TYPE 1): sim-verified, no fleet user yet. Shared FM engine (`../fmsv`, 2026-12-03): sim campaign report byte-identical to before, mutants 69 / 69; Technos6502
build + HW good (owner 2026-12-03): 1,047 ALMs / 947 regs / 2 M10K (was 1,172 / 944 / 1), core +2.199 ns.
Earlier status line (2026-12-02): sim-verified: YM3526 + YM3812 RTL, reference, bench, campaign, mutants, lint done. Y8950: not done (STOP item below). REPORT.md: the text is in the final report of the
2026-12-02 session (subagents cannot write report files); the owner pastes it in.

## Final (RTL `ym3526sv.sv` md5 1397bc1c, `ym3526sv_fleet.sv` md5 2a52de34, bench `tb_ym3526.cpp` md5 3551ba53)
- Full campaign (`make -C verify full JOBS=2`): YM3526 19 / 19 runs, 45,459,658 samples, 25.34 G clk; YM3812 19 / 19
  runs, 45,451,684 samples, 24.49 G clk; **0 mismatches**; required coverage bins 490 / 496, **0 holes**; invariants
  (masked_nonquiet, odd status values, RAM same-address read + write) all 0; worst sample computation 111 clk; queue
  peak 14 of 16. Results in `$OUT/full_results.txt` (md5 569f589d).
- Mutants (`make -C verify mutants JOBS=2`): control passes on both TYPEs, **64 / 64 caught** (`$OUT/mutants_results.txt`
  md5 367b020d). Two first-round mutants were equivalent and replaced (quiet test at 0x37F: redundant above 0x340;
  YM3526 waveforms through `cws` only: `wse` is never written on TYPE 0).
- `ref_selftest` 61 / 61; lint clean (Verilator 4.204 -Wall: RTL TYPE 0 / 1 + QLOG2 3, tb_top, wrapper TYPE 0 / 1 vs
  scratch master pkg md5 77b6cf49 + proposal); fwdref silent; q17_check 0; `gen_tables.py --check` passes.
- Fixed during the work: CSM expiry in a tick's clk applied one clk too early (RTL), `roundtrip_fp` overflow returns
  the clamp value unmasked (RTL), feedback mirror reset timing at `/IC` (bench).

## STOP items (need the owner)
1. **Y8950 data-port read map in MAME.** `ymfm_opl.cpp` `y8950::read_data()` has `case 0x09: case 0x1a: result =
   m_adpcm_b.read(m_address - 0x07);`, i.e. ADPCM-B registers 2 and 0x13, which `adpcm_b_channel::read()` answers with 0
   (it returns memory data only for register 8). The write side (`y8950::write_data`) maps the ADPCM data register at
   **0x0F** (= ADPCM register 8), as the Y8950 register map does. Measured against MAME's own code (`verify/y8950_read_probe.cpp`, `make y8950probe`,
   linked with the reference objects; ROM mode, MEMDATA set, start unit 2): reads at 0x0F give
   `ff ff ff ff ff ff` (the "unexpected read" default), at 0x09 / 0x1A `00 ...`, while memory from byte 0x40 holds
   `c3 ca d1 d8 df e6`. So in MAME a CPU can never read ADPCM memory through the data port. **Decide:** build the Y8950
   to MAME (read of 0x0F = 0xFF, 0x09 / 0x1A = 0) or to the datasheet (0x0F = memory data through `read_ram()`).
   Cheap settling test: the same read on real MSX-Audio hardware / a known-good dump of a program that reads
   ADPCM RAM back (e.g. an MSX-Audio RAM test) — or the Y8950 application manual's register table.
   **Owner decision 2026-12-02: follow the datasheet** (0x0F read = memory data). Settled by `docs/Y8950_datasheet.pdf`
   (Yamaha No.85-10, p.7 address map): the readable data-port registers are 0x05 Key Board IN, 0x0F ADPCM-DATA,
   0x19 I/O DATA, 0x1A PCM-DATA. 0x09 (START ADD L) is not readable. MAME's `case 0x09: // ADPCM data` is a typo for
   0x0F (0x0F - 7 = ADPCM-B reg 8, the one `adpcm_b_channel::read()` answers). Build: 05 / 0F / 19 / 1A readable, 0F
   via the memory read path; other reads 0xFF as MAME. The lockstep bench carries this as the one deliberate deviation.
   The 8-page sheet has the register map, pins and bus timing only; ADPCM / memory-control behaviour still comes from
   MAME's ymfm. Y8950 stays an optional later phase (no Technos set uses it).
2. **Y8950 not built** (optional last phase): besides item 1, it needs the ADPCM-B engine (ymfm `adpcm_b_channel`:
   clock / output with 16 x 17 interpolation and level multiply, CPU / external memory modes, BRDY / EOS / PLAYING),
   a req / ack memory port like `upd7759sv`'s, the 4-bit I/O and keyboard ports, and status reads with side effects
   (`read_status()` calls `set_reset_status`). The pool types would then grow (superset): `rd` strobe use, memory port,
   I/O ports.
3. Add `ym3526_i_t` / `ym3526_o_t` (`verify/pool_type_proposal.sv`) to the master `chip_pool_pkg.sv` (not edited here).
4. Quartus 17 compile: area / Fmax; check the `ramstyle = "MLAB, no_rw_check"` RAMs map as intended.

## Side finding (not in this folder, not edited)
`ym2413sv/verify/mame/3rdparty/ymfm/src/ymfm_fm.ipp` (md5 96a1fc55) is **not** byte-identical to the MAME tree's
(md5 42ae2893), although ym2413sv's README / REPORT say "copied unchanged": it wraps the `op13phase` / `op17phase`
reads in `output()` in `if constexpr (OPERATORS > 17)`. The unmodified MAME file compiles cleanly here (g++ 16.2.1,
same flags), so the edit is not needed. Owner / ym2413sv's next session to restore the MAME file and re-run its rig.

## Resume
`make -C verify selftest lint build quick` then `make -C verify full JOBS=2` / `make -C verify mutants JOBS=2`
(OUT = /Work/Projects/verilator_local_files/ym3526sv/build; at most 2 heavy jobs on this machine). Benches:
`$OUT/obj0/Vtb_top` (YM3526), `$OUT/obj1/Vtb_top` (YM3812): `rand <samples> <seed> [ce_period [jitter]]` or
`directed <seed>`; env `YM_STOP1=1` stops at the first mismatch, `YM_DBG=1` prints the boundary-test points;
`YM_MUT_ONLY=1,5` limits `run_mutants.py` to those mutants. Regenerate the RTL tables with `make -C verify tables`
(never hand-edit between the GENERATED TABLES markers, never edit `verify/mame/*`).

## Bench notes
- Internal signals are reached as `top->tb_top__DOT__u__DOT__<name>` (Verilator `--public-flat-rw`).
- The reference runs in real time (shim attotime = exact half chip clocks); the bench mirrors the RTL's event capture,
  moves the reference to each clk's time (firing MAME's timers), compares the bus side every clk, applies the clk's
  events, and snapshots MAME's state at each tick for the comparison at the RTL's `sample_ce` (a `/IC` between two
  ticks is carried with the snapshot, so the feedback mirror resets at the right sample).
- Stimulus keeps the README bus contract (>= 9 clk between bus events; at clk / ce <= 3 the sustained rate is limited);
  a queue overflow stops the run as a bench error. The queue-full path (`ovf`) is outside the contract and not
  exercised.
- The Verilator makefile forces gnu++14, so the C++20 bench and the reference objects are linked by hand (Makefile).
