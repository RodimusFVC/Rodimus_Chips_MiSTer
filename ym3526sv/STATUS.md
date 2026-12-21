# ym3526sv — STATUS

## 2026-12-13: TYPE 3 = Y8950 — 🟡 sim-verified, not compiled in Quartus, not on HW
For Arcade-SNKZ80 (snk.cpp victroad, bermudat / worldwar, psychos, gwar, chopper1, tdfever, fsoccer; core not touched).
`ym3526sv_adpcmb` (end of `rtl/ym3526sv.sv`: ADPCM-B per ymfm `adpcm_b_channel`, req / ack memory port, I/O + keyboard
ports) + TYPE 3 glue (read strobe, status-read side effect, FM-queue gating of ADPCM / port writes, status layout, ADPCM
output into the sample). New ports on every TYPE (inputs `tri0`, outputs 0 on TYPE 0 / 1 / 2). RTL md5 07adb033, fleet
c69aa94d, bench `tb_ym3526.cpp` 477cfa55, `pool_type_proposal.sv` feb251e6. Pre-change copy: `$VLF/ym3526sv/base_pre_y8950/`.
- **The one deliberate deviation:** data-port read map = datasheet (0F = ADPCM memory via ymfm `read(8)`, 09 = 0xFF;
  MAME reads ADPCM at 09). One marked block ("DATA-PORT READ MAP"); bench `ym_ref_read_y(mamemap 0)`; control obj7.
- Reference: `ref_api` + `ym_ref_get_ab` / `ym_ref_read_y` / `ym_ref_peek_y`; `ref_selftest` **91 / 91** (30 new Y8950).
- Y8950 campaign (`make full6 JOBS=1`, 86.9 min): 19 / 19 runs, **45,571,070 samples / 24.51 G clk, 0 mismatches**,
  563 bins, **0 holes**, invariants 0 (`$OUT/full_results.y8950.txt` md5 03e46f1b). Worst sample computation 111 clk,
  queue peak 13. Memory latency 0..48 clk exercised (lat0 / 1 / 2-8 / 9-48 bins), ADPCM memory events >= 112 clk apart.
- Controls `make controls6`: obj7 (MAME's read map) 5 / 5 caught, obj8 (TYPE 3 vs YM3526) 5 / 5 caught. `make
  controls` (TYPE 2, unchanged): obj5 5 / 5, obj4 3 / 5 + 2 n/a (as before).
- Mutants (`run_mutants.py` JOBS=1, 877 s): **109 / 109 caught** (69 existing + 40 Y8950), control passes TYPE 0 / 1 / 3
  (`$OUT/mutants_results.y8950.txt` md5 79f7eb61).
- **TYPE 0 / 1 / 2 byte-identical** (final RTL + bench, JOBS=1): TYPE 0 / 1 `full_results.txt` md5 **569f589d** (92.9 min,
  `$OUT/full_results.post_y8950_01.txt`), TYPE 2 md5 **5ee8c4ce** (94.4 min, `$OUT/full_results.post_y8950_t2.txt`) = the
  2026-12-12 records. Earlier check: whole stdout of 4 runs each, old vs new build: identical for TYPE 0, 1, 2 (opl2 0 / 1).
- Lint clean TYPE 0-3 (+ QLOG2 3, tb_top 1 / 2 / 3, fleet 0-3 vs scratch pkg = master + proposal); fwdref silent;
  q17_check 0; `gen_tables.py --check` OK. MAME copies in `verify/mame/` still byte-identical to `Projects/Mame_Source`.
- Resources (not compiled): no new RAM; ~200 flops of ADPCM-B state; 4 multiplies on TYPE 3 only (4 x 15, 15 x 8,
  17 x 17, 16 x 9: up to 4 DSP blocks). Longest new path: the one-clk ADPCM-B step (decode + address advance); split
  the decode into a second clk if Quartus misses timing.
- Open: Quartus compile; HW (incl. the /IRQ check below). Pool types DONE (master md5 37554936, fleet lints against it).
- **Later the same day: IRQ SOURCES (deliberate deviation 2, STOP item 2)** — RTL 1ee6011c, bench 34b58dcc (baseline before it:
  `$VLF/ym3526sv/base_pre_irq/`, RTL 07adb033 / bench 477cfa55, the sources of all numbers above). EOS / BUF RDY
  follow the OPL timer-flag rules (STOP item 2); INT / /IRQ = any unmasked flag; `IRQ_DS` fallback. Choices kept:
  "set" = the ADPCM-B condition's 0 -> 1 rise, "its own clear" = its 1 -> 0; `/IC` = power-on flags.
  Done (light runs): lint clean TYPE 0-3 + fleet vs master; q17 / fwdref silent; selftest 91 / 91; Y8950 quick6 + rand
  200000 7: 0 mismatches; `make controls6` obj7 / obj8 / obj9 (new: MAME's IRQ expected) 15 / 15 caught;
  `run_mutants.py --check` 117 patterns (8 new IRQ mutants, 2 status-mask patterns moved); new Y8950 bins `yirq.*`
  (incl. masked rises, mask-write and status-read clears, unmask shows), status bins for the INT semantics, invariant
  statx (INT == any visible flag). TYPE 0 / 1 / 2 unchanged, proved mechanically: the RTL diff vs base_pre_irq is
  inside `g_y8950` / `g_opl` / `ym3526sv_adpcmb` plus the `ab_feos / ab_fbrdy` declaration and the `assign irq =
  st_a | st_b` line moving into `g_opl` unchanged; Verilator's generated C++ for TYPE 0 / 1 / 2 (tb_top, -O3) is
  identical to base_pre_irq's after normalising the embedded source path (md5 e4732735 / 0010425a / 0d0f5a06); the
  campaign benches old vs new give identical whole stdout (directed 2 + rand 60000 1001 2, TYPE 0, 1, 2 opl2 1 / 0).
  So the 569f589d / 5ee8c4ce results stand without re-running.
  **NOT RUN (owner decision 2026-12-13, "sync it"): `make full6` and `run_mutants.py` (117) after the IRQ change.** The Y8950 campaign / mutant numbers above are PRE-IRQ (RTL before 1ee6011c). Post-IRQ evidence = light checks only (quick6, rand, controls6 incl. obj9, invariants) + the TYPE 0/1/2 mechanical proof. RTL 1ee6011c synced into Arcade-SNKZ80_MiSTer as is; the HW test there is the check. Run both if a Y8950 problem shows on HW.
- Bench notes: `TB_TYPE 3` builds default to `TB_CHIP 2`; Y8950 internals via `UA()` (`tb_top.u.g_y8950.u_ab.*`); `y_` methods in the bench.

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
1. **Y8950 data-port read map** — DONE 2026-12-13 per the owner decision (datasheet: 05 / 0F / 19 / 1A readable, 0F =
   ADPCM memory through ymfm's `read_ram`; 09 = 0xFF). The one deliberate deviation from MAME (whose `case 0x09` is a
   typo for 0x0F; evidence: `verify/y8950_read_probe.cpp`, `make y8950probe`). One marked block in the RTL
   (`ym3526sv_adpcmb`, "DATA-PORT READ MAP"); control obj7 (MAME's map) is caught. **Fallback (owner 2026-12-13):** if
   the datasheet map fails on HW (a game's ADPCM RAM read-back misbehaves), change `8'h0f` -> `8'h09` there and in the
   heavy-read condition, and say so here. SNK boards never read the data port.
2. **Y8950 /IRQ sources — DECIDED + BUILT 2026-12-13 (deliberate deviation 2).** Owner: follow the datasheet; the
   semantics it leaves open = "assume OPL behaviour" = **the verified OPL timer-flag rules extended to EOS / BUF RDY**
   (owner's assumption, datasheet silent): set on the condition's rise masked or not; hidden from status / INT / /IRQ
   while masked, shown when unmasked; cleared by a 04 write with its mask bit (bit 7 clear), by IRQ RST (04 bit 7: all
   four flags), by a status read while masked, and when its ADPCM-B condition clears; /IRQ = INT = any unmasked flag
   (level); 04 resets to 0; power-on / `/IC`: BUF RDY flag 1, EOS 0. T1 / T2 unchanged. (A first version with "masked
   flags are never set" was a misstatement of the OPL rules, corrected by the coordinator the same day.) One marked
   place: "IRQ SOURCES", `IRQ_DS` (0 = MAME fallback). **HW check: BUF RDY = 1 with 04 = 0 holds /IRQ low from power-on
   until the program masks / resets it — first SNKZ80 HW test (Victory Road / Guerrilla War / Psycho Soldier sound)
   decides; if wrong: `IRQ_DS = 0`.**
3. Pool types — DONE 2026-12-13: the Y8950 superset is in the master (`chip_pool_pkg.sv` md5 37554936, passaudit
   PASS); `pool_type_proposal.sv` = its text; the fleet wrapper lints clean against it (TYPE 0-3). No sequencing
   hazard for new syncs; TehkanZ80 / Technos6502 tie `mem_ack` / `mem_rd` / `kb_in` / `io_in` = 0 at their next sync.

4. Quartus 17 compile: area / Fmax; check the `ramstyle = "MLAB, no_rw_check"` RAMs map as intended.

## Side finding (not in this folder, not edited)
`ym2413sv/verify/mame/3rdparty/ymfm/src/ymfm_fm.ipp` (md5 96a1fc55) is **not** byte-identical to the MAME tree's
(md5 42ae2893), although ym2413sv's README / REPORT say "copied unchanged": it wraps the `op13phase` / `op17phase`
reads in `output()` in `if constexpr (OPERATORS > 17)`. The unmodified MAME file compiles cleanly here (g++ 16.2.1,
same flags), so the edit is not needed. Owner / ym2413sv's next session to restore the MAME file and re-run its rig.

## Resume
`make -C verify selftest lint build quick` then `make -C verify full JOBS=2` / `make -C verify mutants JOBS=2`
(Y8950: `make -C verify build6 quick6 controls6 full6`; `$OUT/obj6/Vtb_top` = TYPE 3 vs Y8950)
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
