# ym3526sv — REPORT

2026-12-02. Yamaha YM3526 (OPL) / YM3812 (OPL2), own design, behaviour-exact to MAME's `ym3526_device` /
`ym3812_device` (ymopl.cpp + ymfm). Status: 🟡 sim-verified: lockstep vs MAME's own code 0 mismatches on both TYPEs,
0 coverage holes, 64 / 64 mutants. Not yet in Quartus / on hardware. Y8950: not done (STOP item, `STATUS.md`).

## Summary

| | YM3526 (TYPE 0) | YM3812 (TYPE 1) |
|---|---|---|
| Lockstep campaign | 19 / 19 runs, **45,459,658 samples**, 25,342,357,428 clk, **0 mismatches** | 19 / 19 runs, **45,451,684 samples**, 24,488,900,663 clk, **0 mismatches** |
| Bus side (every clk) | `dout`, `irq_n`, timers (running, chip clocks left), flags, regs 0x02-0x04, address, sample count | same |
| Coverage | **490 / 490** required bins, **0 holes** | **496 / 496** (+ waveforms 1-3), **0 holes** |
| Invariants | masked_nonquiet 0; status other than 06 / A6 / C6 / E6: 0; RAM same-address read + write (op / channel RAM, register RAMs while used): 0 | same |
| Timing | worst sample computation **111 clk** (contract <= 111); queue peak **14 / 16** | same |

| | |
|---|---|
| Mutants | **64 / 64 caught**, control passes on both TYPEs |
| Reference selftest | **61 / 61** |
| Lint | Verilator 4.204 `-Wall` clean: `ym3526sv` TYPE 0 / 1 (+ QLOG2 3), `tb_top`, `ym3526sv_fleet` TYPE 0 / 1 vs scratch master `chip_pool_pkg` (md5 77b6cf49, read only) + proposal; fwdref silent; q17_check 0; `gen_tables.py --check` match |
| Toolchain | Verilator 4.204, g++ 16.2.1; no Quartus compile (owner's tool) |

## Files (md5)

| File | md5 |
|---|---|
| `rtl/ym3526sv.sv` | 1397bc1cee5825ae684b395a6b6c63f2 |
| `rtl/ym3526sv_fleet.sv` | 2a52de34e002bc3aaf2f76cc96d614c5 |
| `README.md` | 54714fff1c9c64a1a437863b790d6437 |
| `STATUS.md` | 012fefa5f0f8a929e0b27fb7f798ab37 |
| `LICENSE` | 7e4faf6e9af605ef6a0c26c708d7f1a6 |
| `verify/pool_type_proposal.sv` | 5e8f4bed22be6b6c4b1be14be80bbca1 |
| `verify/tb_ym3526.cpp` | 3551ba5365673e749c9f62f51738a260 |
| `verify/tb_top.sv` | d7a2d024d6cbe06bd55b86ae7cf007d9 |
| `verify/ref_api.cpp` | 299d4e0b35198db31382bc1ef844d567 |
| `verify/ref_api.h` | e0b32d6d3dec11e84d5fb0070a862134 |
| `verify/ref_selftest.cpp` | 4f32a6b7dde01253c5dc8ca0c2c0d705 |
| `verify/gen_tables.py` | 520658a16307555442265f89f594185b |
| `verify/run_full.py` | 0c8cf882d679b051dd20141d20afe145 |
| `verify/run_mutants.py` | f53c81c5a1a94d46a819028fb98606fb |
| `verify/y8950_read_probe.cpp` | 56f85856fcb6e9caacaab5dab4afaa28 |
| `verify/Makefile` | 8481cc792a4a7a22dc0efe00de4a039b |
| `verify/shim/emu.h` | a40135eb7a03e5914adae55a7b107d28 |
| `verify/shim/dirom.h` | 64eb22f75cdc770e8b6cab4d10aa7019 |
| `verify/shim/opl_access.h` | 89fd8790eb4938c9f3ba7be4074bac35 |

Reference `verify/mame/` (byte-identical to `Projects/Mame_Source/`):

| File | md5 |
|---|---|
| `src/devices/sound/ymopl.cpp` | 0a7caa7bddadde2c0c78f3abad524d2f |
| `src/devices/sound/ymopl.h` | 60549fc910472ba7598efde4685057bb |
| `src/devices/sound/ymfm_mame.h` | 4fa38e2f2e1af36c9f5a0077e86d73af |
| `3rdparty/ymfm/src/ymfm.h` | d15cfebbe487a453512f3cb6111e9b33 |
| `3rdparty/ymfm/src/ymfm_opl.cpp` / `.h` | b8aecff380ba9f58e08d0cca4bc87a57 / 47e84b697b40402add5a24554ab36610 |
| `3rdparty/ymfm/src/ymfm_fm.h` / `.ipp` | 60fc55551219e1757ebcdee804d27bb2 / 42ae289319cd52285ad44970ff2cc356 |
| `3rdparty/ymfm/src/ymfm_adpcm.cpp` / `.h` | b0f8b3a702a9550509c1ed5b07929f47 / ef7c28fea327a0c42f33de9de792d3f6 |
| `3rdparty/ymfm/src/ymfm_pcm.cpp` / `.h` | eaca271e9a3e576cf76d842bd43c4109 / 94cc0ee3b20ba5f37697f44255744c76 |
| `3rdparty/ymfm/src/ymfm_ssg.h` | 8de668dd0da64a2d6a2aa8e2bd852b38 |
| `3rdparty/ymfm/LICENSE` | b335b7d6e5083169b36ecb213337d376 |

## Lockstep campaign (`make -C verify full JOBS=2`)

Runs per TYPE: directed 1-4 (clk / ce 3, 16 in the clamp test); rand 4 M x 8 (seeds 1000-1007, clk / ce picked per
segment 2-16, sometimes jittered); rand 4 M x 2 at 2 (2000-2001); rand 1 M x 3 at 16 (3000-3002, 48 MHz / 3 MHz =
maniach); rand 1 M x 2 at 12 + jitter 3 (4000-4001). Total 2 x 19 runs, 90,911,342 samples, 49.8 G clk, 0 mismatches,
0 failed. Wall time about 50 min at 2 processes. Per-run lines + bin dump: `$OUT/full_results.txt`
(md5 569f589da34744c00fbafb36e4a5f7f6).

Coverage highlights (YM3526 / YM3812):
- **Envelope:** all 4 states, the 13 reachable transitions, rates 0 + 4-63 in every state. Key-on to attack
  189,679 / 197,808, instant attack 39,820 / 41,125, key-off 228,626 / 237,802. Prepare at release 0x37F / 0x380:
  130 / 109 and 116 / 107.
- **Registers:** connection 0 / 1, FB 0-7, MULT / AR / DR / SL / RR 0-15, KSL 0-3 and AM / VIB / EGT / KSR on both
  slots, blocks 0-7, 8 TL bands, note select, AM / PM depth. PM past the 12-bit wrap 1,015,427 / 851,325. YM3812
  waveforms 1-3 about 30 M operator-samples each.
- **Rhythm:** 35.7 M / 36.3 M samples. BD / SD / TOM / TC / HH key-ons 8,434 / 4,200 / 4,030 / 4,062 / 4,182; bass
  drum with connection 1: 17.1 M samples.
- **Engine:** prepares by write 665,384, periodic 409,075, periodic that change the active mask 6,646; stale-active
  2.2 M; frozen feedback 812,042.
- **Timers (YM3526):** A expiries 824,505, B 317,504. Timer B loads at all 16 sample phases (693-794 each). Loads
  11,921, stops 11,900 / 11,917, flag resets 5,417 / 4,516, flags set under a mask 7,661, unmask shows 2,403, IRQ
  resets 8,048, IRQ edges 13,871 / 13,848, `/IC` with a timer running 280. Periods up to 73,728 (A) / 294,912 (B)
  chip clocks.
- **CSM:** key-ons 165,048; expiries between samples 374,811, right after a tick 40,020, with CSM off 370,442; expiry
  in the clk of a write 1,131, of a tick 79,261.
- **Status reads compared:** 06 / A6 / C6 / E6 = 6.9 G / 1.5 G / 1.9 G / 2.3 G clk; A0 = 1 12.7 G clk.
- **Bus:** 589 `/IC`, 73 power-ons. Writes in the tick's clk 27,529, one clk before 22,635, after 31,849, during a
  computation 1.02 M; `/IC` + write in one clk 20 (+ tick 4).
- **Output:** -32768..32767; clamp 24,784 high / 22,120 low; all 7 YM3014 exponent classes on both signs.

## Mutants (`make -C verify mutants JOBS=2`)

Single-point bugs, each in its own build, TYPE 1 unless noted. Tests: directed 1, rand 60000 101, rand 60000 102
(clk / ce 2), rand 120000 103 (12, jitter 4), rand 200000 104; stop at first mismatch. Control passes on both TYPEs.
**64 / 64 caught**: 56 by directed 1; 4 by rand 101 (m14, m36, m37, m52); 1 by rand 102 (m38); 3 by rand 103 (m45 on
TYPE 0, m50, m64). `$OUT/mutants_results.txt` md5 367b020de895148db2343b9790f62665.

- **Operator cache / envelope:** m01 KSL bits not swapped · m02 KSL block offset · m03 note select inverted · m04 KSR
  off >> 1 · m05 rate clamp 61 · m06 SL 15 not 31 · m07 EG type from KSR bit · m08 multiple 11 = 11 · m09 PM depth 0
  not halved · m10 PM fnum bits 8:6 · m11 PM not halved · m12 operator offset ch 5 carrier · m13 instant attack >= 61 ·
  m14 attack rate 62 still steps · m15 attack step rounds down · m16 sustain switch > · m17 envelope rate step 3 tick ·
  m18 HH key from bit 1 · m19 BD key only op 12 · m20 CSM source ignored by keys · m21 active ignores release level.
- **LFOs / noise / prepare:** m22 AM depth bit inverted · m23 AM period 13439 · m24 AM triangle 13502 · m25 noise tap
  9 · m26 periodic prepare 4095.
- **Output datapath:** m27 quiet threshold 0x300 · m28 feedback 7 shift · m29 FM carrier without delay · m30 additive
  uses this sample's mod · m31 connection inverted · m32 BD ignores connection · m33 BD not doubled · m34 output not
  halved · m35 HH phase 0x35 · m36 SD phase swap · m37 TC phase 0 · m38 tom with feedback · m39 phase select AND · m40
  held ch 7 output skipped · m41 half-sine zero level · m42 quarter sine on bit 9 · m43 abs sine keeps sign · m44 OPL2
  waveform without WSE · m45 YM3526 decoded as YM3812 (TYPE 0) · m46 roundtrip exp 7 mask · m47 roundtrip masks
  overflow.
- **Timers / status:** m48 timer A step 280 · m49 timer B phase added · m50 timer B re-arm with phase · m51 timer A load
  restarts · m52 mask A from bit 5 · m53 IRQ reset drops low bits · m54 flag A reset from bit 5 · m55 status constant
  0x04 · m56 A0 = 1 reads status · m57 `/IC` leaves timer A running · m58 sample count not counted.
- **CSM / bus:** m59 CSM from NTS bit · m60 CSM after tick ignored · m61 CSM source not cleared · m62 write at strobe
  start · m63 sample every 71 ce · m64 `/IC` keeps reg BD.

Equivalent (first round, replaced): quiet threshold 0x37F (power shift ≥ 13 for any attenuation ≥ 0x340, so the value
is 0 either way); YM3526 waveforms via `cws` only (`wse` is never written on TYPE 0).

## History

1. A new directed case (timer A expiring in a tick's clk) showed the RTL applying that CSM key-on at the end of the
   sample, one clk before the snapshot compare point. Moved to the first idle clk.
2. The clamp test showed MAME's `roundtrip_fp` returns the clamp value unmasked on overflow; RTL fixed. A bench bug in
   the `/IC` feedback mirror timing was fixed in the same run.
3. Mutant round 1: 62 / 64, two equivalent, replaced, both caught.
4. Final RTL 1397bc1c: campaign and mutants as above.

## Limits

- No Quartus compile: ALMs, Fmax and RAM mapping are unknown.
- The queue-full path (`ovf`) is outside the contract, so the bench never exercises it.
- Timing equals MAME with the stream updated every sample; MAME's lazy stream can land a CSM key-on slightly before the
  expiry. Not reproduced, on purpose.
- Busy flag / write spacing not modelled; MAME's OPL does not model them either.
- Y8950 not done.

## Reproduce

`make -C verify selftest lint build quick`, then `make -C verify full JOBS=2` and `make -C verify mutants JOBS=2`
(OUT = /Work/Projects/verilator_local_files/ym3526sv/build). `make -C verify y8950probe` reproduces the STOP-item
evidence.
