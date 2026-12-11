# ym2413sv — REPORT

2026-11-27. Yamaha YM2413 (OPLL), own design, behaviour-exact to MAME's `ym2413_device` (ymopl.cpp + ymfm).
Status: 🟡 sim-verified: lockstep vs MAME's own code 0 mismatches, 0 coverage holes, 50 / 50 mutants. Not yet in
Quartus / on hardware.

## Summary

| | |
|---|---|
| Lockstep campaign | 40 / 40 runs, **116,537,865 samples**, 49,182,326,450 clk, **0 mismatches** |
| Coverage | **465 / 465** required bins, **0 holes**; invariant `masked_nonquiet` = 0 |
| Timing | worst sample computation **131 clk** (README contract: <= 131); bus queue peak **13 / 16** |
| Mutants | **50 / 50 caught**, unmodified control passes |
| Reference selftest | `ref_selftest` **48 / 48** |
| Lint | Verilator 4.204 `-Wall` clean: `ym2413sv` (QLOG2 4 and 3), `tb_top`, `ym2413sv_fleet` vs a scratch master `chip_pool_pkg` + the proposal; fwdref silent; q17_check 0 findings; `gen_tables.py --check`: RTL tables match MAME's source |
| Toolchain | Verilator 4.204, g++ 16.2.1; no Quartus compile yet |

## Files (md5)

| File | md5 |
|---|---|
| `rtl/ym2413sv.sv` | 6276a4b1f98a329df1a9c5a948652d97 |
| `rtl/ym2413sv_fleet.sv` | b1e405546a853397dace9823ec35c15e |
| `verify/pool_type_proposal.sv` | 0c5005c8371957ff36e3b17c3c181f0e |
| `verify/tb_ym2413.cpp` | 54a19019702f68d8513c3dc02fe6b7ff |
| `verify/tb_top.sv` | 7bbe531e439f579579d61b4d6a1ded57 |
| `verify/ref_api.cpp` / `ref_api.h` | d0e6323360304862533b2cbd37feca49 / f50487d22cb65196a1456bac095b2c69 |
| `verify/ref_selftest.cpp` | a9a7d1952d72abedcb7d88915ed89966 |
| `verify/gen_tables.py` | 738a485f603286cae2561f03909d24c0 |
| `verify/run_full.py` / `run_mutants.py` | 545aa6846a59deb2a261510f8c40b626 / 0103721c21558f920b261d05ae766922 |
| `verify/Makefile` | f8a66a96217ba2658a77ecc7a615e368 |
| master `chip_pool_pkg.sv` (read only, for the scratch lint) | 599b8699b5c3d1a5199971f5914bef4f |

### Reference files (`verify/mame/`, MAME's tree layout, copied unchanged; `verify/shim/`)

| File | md5 |
|---|---|
| `src/devices/sound/ymopl.cpp` | 0a7caa7bddadde2c0c78f3abad524d2f |
| `src/devices/sound/ymopl.h` | 60549fc910472ba7598efde4685057bb |
| `src/devices/sound/ymfm_mame.h` | 4fa38e2f2e1af36c9f5a0077e86d73af |
| `3rdparty/ymfm/src/ymfm.h` | d15cfebbe487a453512f3cb6111e9b33 |
| `3rdparty/ymfm/src/ymfm_opl.cpp` | b8aecff380ba9f58e08d0cca4bc87a57 |
| `3rdparty/ymfm/src/ymfm_opl.h` | 47e84b697b40402add5a24554ab36610 |
| `3rdparty/ymfm/src/ymfm_fm.h` | 60fc55551219e1757ebcdee804d27bb2 |
| `3rdparty/ymfm/src/ymfm_fm.ipp` | 96a1fc5663be831d9d37e330f490343b |
| `3rdparty/ymfm/src/ymfm_adpcm.cpp` / `.h` | b0f8b3a702a9550509c1ed5b07929f47 / ef7c28fea327a0c42f33de9de792d3f6 |
| `3rdparty/ymfm/src/ymfm_pcm.cpp` / `.h` | eaca271e9a3e576cf76d842bd43c4109 / 94cc0ee3b20ba5f37697f44255744c76 |
| `3rdparty/ymfm/src/ymfm_ssg.h` | 8de668dd0da64a2d6a2aa8e2bd852b38 |
| `3rdparty/ymfm/LICENSE` | b335b7d6e5083169b36ecb213337d376 |
| `shim/emu.h` / `dirom.h` / `opll_access.h` | 2ffc601f88e799c4bd950bfb8648cab7 / 88d3b1e4c1a85de92d4ac1b338bd3312 / 758a7ee4c5c24f55308cd7d05af3b0a3 |

MAME's `ym2413_instruments.bin` was not opened and is not used. The reference's "internal" ROM region is the bench's
table: ymfm's built-in table, or random tables.

## Lockstep campaign (`make -C verify full JOBS=8`)

After every sample, the bench compares the outputs (and MAME's stream divisor / float) and the whole state: registers,
address latch, envelope counter, noise, both LFO counters + AM value, modified flag, prepare counter, active mask, all 18
operators (phase, attenuation, state, key, key-on sources) and all 9 channels (feedback pipe).

| Runs | clk / ce | Samples | Mismatches |
|---|---|---|---|
| directed 1-4 (directed sequences + random tail) | 3 (then random) | 537,793 | 0 |
| rand 4 M x 16 (seeds 1000-1015) | picked per segment, 2-14 | 64,000,032 | 0 |
| rand 5 M x 8 (seeds 2000-2007) | 2 (the minimum) | 40,000,016 | 0 |
| rand 1 M x 8 (seeds 3000-3007) | 14 (50 / 3.58 MHz) | 8,000,016 | 0 |
| rand 1 M x 4 (seeds 4000-4003) | 10 + jitter 3 (48 / 5 MHz) | 4,000,008 | 0 |
| **total, 40 runs, 0 failed** | | **116,537,865** (49,182,326,450 clk) | **0** |

Wall time 12 min 13 s at 8 processes (5,525 CPU-s). Per-run lines and the full bin dump: `$OUT/full_results.txt` (md5
11521ca8c9369432756491722ed33d4c).

Coverage (465 required bins, 0 holes), highlights:
- Envelope: all 5 states. All 17 reachable transitions; X>DP is reachable only from RL. Rates 0 and 4-63 in AT / DC /
  SU / RL; rates 1-3 are unreachable in ymfm. Depress only at 48; RL 20 (sustain bit) 208.8 M, RL 28 (EG type 0)
  151.3 M.
- Events: key-on to depress 147,813, to attack 77,531, instant attack (rate >= 62) 11,592, depress to attack 113,335,
  attack to decay 126,528, to sustain 118,673, key-off 234,691.
- Reactive boundaries: key-on at attenuation 0x1FE / 0x1FF / 0x200 / 0x201 = 140 / 142 / 425 / 427. Prepare with both
  operators at 0x37F / 0x380 = 430 / 337.
- Engine: prepares by write 1,535,433, periodic (4097 samples) 8,692, periodic prepares that change the active mask
  1,120. Stale-active channel-samples 2,717,588; masked-channel frozen feedback 751,104; AM wraps 8,573, PM wraps
  14,122.
- Instruments: all 19 (user + 15 ROM + 3 rhythm), FB 0-7, MULT / AR / DR / SL / RR / volume 0-15 each, block 0-7, KSL
  0-3, KSR / AM / VIB / waveform / EG type / sustain both values, on both operators.
- Rhythm: 79.4 M rhythm-mode samples; BD / SD / TOM / TC / HH key-ons 20,284 / 10,171 / 10,064 / 10,165 / 10,233;
  HH+SD / TOM+TC clamp 133,113.
- Bus: 1,137 /IC resets, 210 power-ons with a reloaded table. Writes in the tick's clk 545,795, one clk before 205,496,
  one clk after 228,859, while a sample is computed 3,202,569. /IC and write in one clk 20; /IC + write + tick in one
  clk 4.
- Outputs reached: `mo` -10993..12928, `ro` -21219..19143.

## Mutants (`make -C verify mutants JOBS=8`)

Each mutant is a single-point bug in its own RTL copy and build. Tests: directed 1, rand 60000 101, rand 60000 102
(clk / ce 2), rand 120000 103 (10, jitter 4), rand 200000 104; a run stops at its first mismatch. Control (unmodified)
passes. **50 / 50 caught**: 45 by directed 1, 3 by rand 60000 101 (m05, m14, m47), 2 by rand 120000 103 (m08, m27).

| # | Mutant | First catch |
|---|---|---|
| m01 | depress rate 48 -> 44 | directed 1, s3242, op 2 attenuation |
| m02 | RS rate 20 -> 24 | directed 1, s608, op 2 attenuation |
| m03 | RR constant 28 -> 32 | directed 1, s232, op 1 attenuation |
| m04 | key-on instant attack >= 61 | directed 1, s6030, op 1 state |
| m05 | attack rate 62 still steps | rand 101, s25786, op 16 attenuation |
| m06 | depress threshold 0x1ff | directed 1, s95814, op 2 |
| m07 | depress->attack at 0x1f0 | directed 1, s4757, op 11 state |
| m08 | sustain level 15 -> 15 (not 31) | rand 103, s45029, op 15 state |
| m09 | rate clamp 61 | directed 1, s7677, op 10 |
| m10 | KSR off = keycode >> 1 | directed 1, s3008, op 1 |
| m11 | KSL block offset | directed 1, s8967, ch 1 feedback |
| m12 | KSL shift - 1 | directed 1, s8967, ch 1 feedback |
| m13 | rhythm volume TL from ch 6 | directed 1, s47542, ch 6 feedback |
| m14 | multiple 11 = 11 | rand 101, s1098, op 7 phase |
| m15 | PM step 1 = 8 | directed 1, s1025, op 0 phase |
| m16 | PM weight of fnum bit 8 | directed 1, s6, op 0 phase |
| m17 | multiple 0.5 = 1 | directed 1, s6, op 1 phase |
| m18 | AM LFO period 13439 steps | directed 1, s13439, AM counter |
| m19 | AM LFO down slope | directed 1, s6721, AM value |
| m20 | noise tap 8 -> 9 | directed 1, s9, noise |
| m21 | periodic prepare 4096 -> 4095 | directed 1, s126374, active mask |
| m22 | active ignores release level | directed 1, s227, outputs |
| m23 | AM depth halved | directed 1, s179, outputs |
| m24 | feedback 7 shift | directed 1, s1744, ch 1 feedback |
| m25 | carrier without delay | directed 1, s422, outputs |
| m26 | bass drum carrier delayed | directed 1, s54926, outputs |
| m27 | rhythm clamp value -256 | rand 103, s63687, outputs |
| m28 | bass drum not doubled | directed 1, s54891, outputs |
| m29 | high hat phase 0x35 | directed 1, s47514, outputs |
| m30 | snare phase swap | directed 1, s47515, outputs |
| m31 | top cymbal phase 0x000 | directed 1, s47514, outputs |
| m32 | phase select AND | directed 1, s47514, outputs |
| m33 | channel 8 processed twice | directed 1, s2262, active mask |
| m34 | half-sine zero level | directed 1, s2335, ch 7 feedback |
| m35 | scaling 128*5/9 = 72 | directed 1, s417, outputs |
| m36 | rhythm key SD from bit 2 | directed 1, s49382, op 15 |
| m37 | write at strobe start | directed 1, s4, reg 02 |
| m38 | sample every 71 ce | directed 1, s5, reg 07 |
| m39 | attack step rounds down | directed 1, s10, op 1 attenuation |
| m40 | sustain switch > | directed 1, s1862, op 11 |
| m41 | EG type from KSR bit | directed 1, s1862, op 11 |
| m42 | waveform bits swapped | directed 1, s836, outputs |
| m43 | volume nibbles swapped | directed 1, s62, outputs |
| m44 | instrument index off by one | directed 1, s2990, op 0 phase |
| m45 | rhythm instruments 14..16 | directed 1, s47514, outputs |
| m46 | /IC leaves operator 0 | directed 1, s118889, op 0 phase |
| m47 | /IC keeps register 0E | rand 101, s58618, reg 0E |
| m48 | address write marks modified | directed 1, s90105, prepare counter |
| m49 | block bits of 20-28 shifted | directed 1, s6, reg 20 |
| m50 | AM always on | directed 1, s710, outputs |

Equivalent mutants:
- **This round: none.**
- **Earlier round:** 3 first-round mutants were equivalent and were replaced: rate clamp 62 vs 63, quiet test at 0x380,
  and a clamp compare that cannot change the result.

m21 is a stimulus gap that was closed, not an equivalent mutant:
- **The mutant:** it changes only `prep`, not the `pcount` reset, so it adds an extra prepare one sample before MAME's.
  That can only show as an active-mask change, when a channel went quiet since the previous prepare.
- **Why it survived:** after the bench's gap-rule fix, none of the 5 mutant tests had that case any more.
- **The fix:** directed now keys and releases a note before its closing quiet stretch, and the new required bin
  `engine.prep_count_mask` (1,120 hits) keeps the case covered.

## Read-during-write (MLAB `no_rw_check`)

A scratch check outside the rig (`/Work/Projects/verilator_local_files/ym2413sv/rwcheck`) counted same-address
read / write collisions per RAM. It then forced the colliding reads to the new data, or to inverted old data:
- **Operator RAM:** 9 collisions per sample.
- **Channel RAM and instrument RAM:** 0.
- **With forced data:** directed 1 / 3, rand 400k (ratio per segment), 300k (clk / ce 2), 200k (14) and 200k
  (10 + jitter) all match MAME with 0 mismatches.

The colliding reads are never used, so any old / new / don't-care behaviour Quartus picks is safe.

## History

1. **Pre-QFULL RTL 2b506028:** campaign 98.76 M samples, 0 mismatches, 0 holes, but 9 / 40 runs stopped with "BENCH:
   event queue overflow". The cause was the bench's stimulus going outside the README bus contract. The bench gap
   rules were fixed (>= 9 clk between events; sustained rate limited at clk / ce < 4) and the README contract text was
   updated.
2. **QFULL change:** `qcnt != QN[QLOG2:0]` -> `qcnt != QFULL` (`localparam logic [QLOG2:0] QFULL`). It is the same
   value, a Quartus 17-friendly form; the rest of the diff is header comments.
3. **Final RTL 6276a4b1:** the 3 previously stopped seeds pass (queue peak 13). The final campaign and mutants are as
   above, after the m21 bench fix.

## Limits

- No Quartus compile yet: ALMs, Fmax, and the RAM mapping are unknown.
- The queue-full path is outside the contract, so the lockstep bench never exercises it: `ovf`, and a push in the clk
  of a pop while the queue is full.
- A table write through `inst_wr` while a sample is being computed is documented as "seen by that sample or not". It
  is not compared; the bench loads tables only at power-on.
- MAME's busy-time bookkeeping (`ymfm_set_busy_end`) is not modelled: the chip has no status read.
- Sound is exact to MAME only with MAME's instrument file loaded through `inst_wr`. Power-on uses ymfm's built-in
  table.

## Reproduce

`make -C verify selftest lint build quick`, then `make -C verify full JOBS=8` and `make -C verify mutants JOBS=8`
(OUT = /Work/Projects/verilator_local_files/ym2413sv/build).
