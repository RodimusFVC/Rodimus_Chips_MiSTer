# rp2c0xsv report (phase 1 + phase 2, 2026-12-18)

Phase 2 section at the end. Where phase 2 changed a phase-1 statement, the phase-2 section wins (MASK_DELAY, NMI_DELAY, CPU access instant, palette byte order, BG shifters).

## Numbers
| item | result |
|---|---|
| timing table | `verify/timing_table.csv` 2728 rows (4 line classes VIS/POST/VBL/PRE x rend 0/1 x 341 dots), `timing_sync.csv` 89342 rows (video sync); sources: PPU_rendering, frame-timing SVG, PPU_sprite_evaluation, PPU_scrolling, PPU_frame_timing (citation per row in `src`) |
| timing bench MODEL 0 | 16 scenarios, 99 frames, 8,844,810 dots compared, 314,025,560 field compares, **0 mismatches** |
| timing bench MODEL 1 | 16 scenarios, 99 frames, 8,844,810 dots compared, 314,023,509 field compares, **0 mismatches** |
| PHASE 1,2,3 (MODEL 0, `timing quick`) | 3 scenarios, 13 frames, 1,161,437 dots each, 0 mismatches; directed 42/0 |
| directed tests | 42 pass / 0 fail on each of MODEL 0-6 |
| RGB module | 0 mismatches over 512 col x emphasis combos (ROM load order, emphasis forcing, 8-bit expansion) |
| mutants | 17 planted, 17 caught (`verify/run_mutants.py`) |
| lint | `verilator --lint-only -Wall -Wno-DECLFILENAME` (4.204): no output for both RTL files (pragma `lint_off UNUSED` around unused bit ranges) |
| Quartus 17 greps | both empty |

Bench coverage (MODEL 1 run): sprite-0 hits 24, overflow sets 50, lines with 8 sprites 1252 / 0 sprites 3058, CPU ops 113,924 (42,559 while rendering), `$2007` while rendering 3911, hori copies 12,303, vert copies 1575, VBL sets 99; MODEL 0 odd-frame skips 34.
Rendering on / off / toggled-at-frame-boundary scenarios, with and without mid-frame register writes.

Directed tests: VBL set/clear dots, `$2002` read race (reads at (241,0),1,2,3,6) and NMI edge, sprite-0 hit dots (x=0,4 clipped,100,250,254,255, BG/sprite off), overflow cases A-F built from PPU_sprite_evaluation, OAMADDR at dot 65 / zeroing 257-320, odd-frame skip (MODEL 0 only), 2C05 swap + IDs, palette mirrors, `$2007` buffer, greyscale palette read, backdrop override, idle-bus.

## Caveat on the oracle
The reference model (`tb_ref.h`) and the RTL have one author; the timing bench proves they agree and that both follow the table, not that the table is right. The directed tests (expectations written from the docs) found one real bug the bench missed (sprite Y compare wrapped at 8 bits: Y=$EF-$FF sprites were "in range"; fixed, no wrap).

## Decisions taken (user answers to run 1)
2C05 ID per variant `#unverified`: -01 low 5 bits 0x1B (mask $1F, MAME value); -02 low 6 bits 0x3D (mask $3F); -03 low 5 bits 0x1C; -04 low 5 bits 0x1B. VBL clear at (261,1) (the "6820 dots" wording noted in a comment). Table keeps the prose/chart dot as the action dot; SVG pipeline delays (1-dot, 2-dot sprite-0, 4-dot pixel output) are separate columns (`pix_x`, `hit_dot`, `out_dot`). RGB CSYNC reuses composite timing (parameters, `#unverified`). Odd-frame skip MODEL 0 only, (339,261)->(0,0).

## Not modelled
Palette-read corruption; OAM corruption / decay; `$2003` write corruption on MODEL 0; shift-register decay; composite first-pixel greyscale artifact; EXT pins; per-dot PAL / Dendy; 2C07; `$2007` bus conflicts during rendering (dropped); open-bus decay is per group {7:6},{5},{4:0} not per bit; MODEL 0 emphasis darkening (RGB path used).

## Open questions
1. WARMUP (ignore `$2000/1/5/6` until (261,1)) for the RGB parts: kept as a parameter, default on.
2. CSYNC / hsync / vblank positions for RGB (parameters).
3. PPU_2C04C wording vs the palette variants.
4. 2C05-01 ID value (MAME's 0x1B used) and the -02/-03/-04 values.
5. Palette ROM byte order R,G,B (confirm against the MAME copy in phase 2).
6. MASK_DELAY (3 dots default) and NMI_DELAY (2) and the exact mapping of read-race windows.
7. `$2003`/`$2004` writes executed right before a dot tick: OAM synchronous read has a 1-tick caveat.
8. Dot-0 fetch address derivation (`IDLE_LSB` from old v).
9. Empty-slot sprite row on pre-render uses $FF.
10. `$2007` palette write also asserts /WR on the bus.
11. `$2006` second write: v<-t modelled 2 dot ticks later.
12. OVF with an unaligned start (oam_addr not a multiple of 4 at dot 65).

## Doc conflicts (both recorded, one chosen, `#unverified`)
- MASK_DELAY: PPU_registers "3-4 dots" vs PPU_sprite_evaluation "immediately". Chose 3.
- `$2002` read race: PPU_frame_timing ("set on the same / one-after clock") vs NMI.wiki ("simultaneous reads false") vs PPU_registers ("following dot or two"). Chose the window model above.
- VBL clear: "6820 dots" wording vs (261,1) (user decided (261,1)).
- SVG 1-dot delay vs prose dots (handled by separate columns).
- Overflow flag exact dot is not documented: chose the write dot after the in-range read.
- NTSC table "active start 1" vs pixel x=0 output on dot 4 (pipeline column).
- Odd-frame skip: PPU_rendering (339,261)->(0,0) vs SVG's equivalent wording (chose PPU_rendering).

## Phase 2 must start from
- RTL and verify files as listed in the phase 1 final answer; run `verify/run_all.sh` first, all green.
- MAME `ppu2c0x.cpp` as function oracle only; compare `col`/RGB output per dot, `$2002/$2004/$2007` reads, NMI.
- Test-ROM harness (ROMs never decoded by hand); confirm palette byte order, ID values, WARMUP, CSYNC, MASK_DELAY, NMI_DELAY against MAME / real ROM behaviour and resolve the open questions above.
- Then: `rp2a03` OAM DMA change, pool type proposal, chips README row; first Quartus 17 compile (fit + Fmax).


# Phase 2 (2026-12-18)

## Phase-2 numbers
| item | result |
|---|---|
| phase-1 suite after the last RTL change | timing bench MODEL 0 / 1: 8,844,810 dots, 0 mismatches; directed 42 / 42 on MODEL 0-6; rgb check 0 / 512 |
| mutants (`verify/run_mutants.py`) | 27 / 27 caught (17 phase 1, 8 phase 2: 4 x A12 sequence, race window, read data hold, exec instant, mask delay; 2 BG-pixel mutants added after the shifter fix). `mask_delay_three` is caught by test ROM `ppu_vbl_nmi/10` (the doc bench does not toggle `$2001` mid-frame, see below) |
| rp2a03 mutants (`rp2a03/verify/run_mutants_dma.py`) | 8 / 8 caught (1 further one dropped, equivalent at the pins) |
| rp2a03 A/B v1 vs v2, no `$4014` | 20 M CPU cycles, seeds 1 and 7: 0 differing ticks; negative control: 5,996,367 / 5,998,309 differ |
| rp2a03 DMA bench | 17 / 17 |
| MAME oracle (`verify/mame_bench/run_mame_all.sh 24`) | MODEL 1-6 x seeds 1,2 x (no / mid-frame writes): 25 frames, 1,536,000 px each run; 24 / 65 / 135 / 77 mismatching pixels per run, identical across MODELs; every one in a documented MAME class (below) |
| rgb vs MAME `init_palette_tables` | 0 / 3072 (6 device types x 8 emphasis x 64 colours, synthetic 0xC0 palette) |
| lint | Verilator 4.204 `-Wall`: clean for `rp2c0xsv`, `rp2c0xsv_rgb`, `rp2c0xsv_fleet`, `rp2a03` |
| Quartus greps | both empty on `rp2a03.sv` and `rp2c0xsv/rtl/*.sv`. (`rp2a03_apu.sv`, untouched, has `for (int c...; c++)` loops that the first grep matches: pre-existing v1 code.) |

## RTL bug found and fixed (phase 2): background shifters
The BG pattern shifters shifted RIGHT and selected bit 7 - fx: pixels came out LSB-first (tile bit 0 first), and the attribute window was one tile ahead (the next tile's palette from the 2nd pixel of each tile).
Found by the MAME oracle (a pattern byte 0x40 landed at x7, MAME x1) and by `sprite_hit_tests` 02 / 03 (BG vs sprite alignment). Fix: 16-bit left-shifting windows, pattern and attribute bytes loaded into the low byte, select bit 15 - fx.
Both the doc reference model (`tb_ref.h`, same author, same bug: the timing bench compared `col` against it) and the RTL were wrong, which is the caveat of the phase-1 report realised. `tb_ref.h` was updated; two mutants guard it.
Other phase-2 changes: parameter `EXEC_HIGH` (see the calibration section), `rp2c0xsv_fleet.sv`, lint `UNSIGNED` pragma on `NMI_DELAY = 0`.

## Calibration against test ROMs (test ROM wins over the docs)
- CPU access instant: `EXEC_HIGH = 1`: the access executes on the 2nd master tick of phi2 (`cs & m2`), read data held from there. The phase-1 instant (tick after m2 falls) with NMI_DELAY 2 / MASK_DELAY 3 failed `ppu_vbl_nmi` 02, 05, 06, 07, 10 and `vbl_nmi_timing` 2, 3, 5, 7.
- `NMI_DELAY` 2 -> 0 (ND 1 fails 05), `MASK_DELAY` 3 -> 1 (MD 2 and 3 fail 10; MD 1 passes). Doc conflict "MASK_DELAY 3-4 dots (PPU_registers) vs immediately (PPU_sprite_evaluation)": the test ROM sides with the short one (1 dot from write to chain output, with the new access instant).
- `$2002` read race: reads at (241,1) and (241,2) now give bit 7 set, flag cleared, and a 1-2 dot /NMI pulse that the CPU does not take (`ppu_vbl_nmi` 06 passes). The phase-1 directed expectation for the /NMI pulse in those two windows was relaxed.
- CPU / PPU alignment matters: master divider init (`+mcinit`, 0..11) 4 passes every PPU timing test; 0 and 2 pass `ppu_vbl_nmi`; 3 fails many. The harness uses 4; `PHASE` 1-3 gave the same results as each other. A board has to present the right phi2 phase.
- Palette byte order R,G,B confirmed (MAME `init_palette_tables`), 8-bit expansion pal3bit matches; emphasis forces the channel to 7 (settles Q5).

## Test-ROM table (harness `verify/nes`, NROM only; `run_roms.py <MODEL> 0`)
| suite | test | MODEL 0 | MODEL 1 | notes |
|---|---|---|---|---|
| ppu_vbl_nmi | 01-08 | PASS | PASS | |
| ppu_vbl_nmi | 09 even_odd_frames | PASS | FAIL #3 (expected) | RGB parts do not skip a dot |
| ppu_vbl_nmi | 10 even_odd_timing | PASS | FAIL $02 (expected) | same |
| vbl_nmi_timing | 1.frame_basics | PASS | FAIL #5 (expected) | frame length does not alternate |
| vbl_nmi_timing | 2, 4, 5, 6, 7 | PASS | PASS | |
| vbl_nmi_timing | 3.even_odd_frames | PASS | FAIL #3 (expected) | |
| sprite_hit_tests | 01-11 | PASS | PASS | 02 / 03 failed before the shifter fix |
| sprite_overflow_tests | 1-5 | PASS | PASS | |
| ppu_open_bus | | PASS | PASS | |
| oam_read | | PASS | PASS | |
| oam_stress | | PASS | PASS | 1707 frames |
| blargg_ppu_tests | palette_ram, sprite_ram, vbl_clear_time, vram_access | PASS ($01) | PASS ($01) | |
| blargg_ppu_tests | power_up_palette | FAIL $02 | FAIL $02 | "differs from the author's NES table": console specific, not a chip fault (we power up with palette 0) |
| nmi_sync, scanline, full_palette (3) | | no protocol | not run | visual demos, run to the frame limit (scanline text: "is a test for ... Stars") |
| ppu_read_buffer | | UNSUPPORTED | not run | CNROM (mapper 3): no docs in `docs/nesdev` |
| MMC1_A12 | | UNSUPPORTED | not run | MMC1 docs missing |
| mmc3_test_2 | 1-6 | UNSUPPORTED | not run | MMC3 docs missing |
| cpu_interrupts_v2 | 1, 2 | PASS | not run | |
| cpu_interrupts_v2 | 3-nmi_and_irq | FAIL $01 | not run | see open failures |
| cpu_interrupts_v2 | 4-irq_and_dma | FAIL $01 | not run | see open failures |
| cpu_interrupts_v2 | 5-branch_delays_irq | FAIL $01 | not run | was UNSUPPORTED: harness ROM-path buffer 128 chars, widened |
| sprdma_and_dmc_dma, _512 | | FAIL $01 | not run | see open failures |

MODEL 1 was run only for the PPU tests (the CPU-side ones do not depend on the PPU model). STOP for mapper tests: MMC1.wiki, MMC3.wiki, CNROM.wiki are needed in `Claude/rp2c0xsv/docs/nesdev`.

### Open failures (not PPU, 2 hypotheses each, then stopped)
- `3-nmi_and_irq` ("NMI interrupting IRQ vectoring"): fails at every master-divider alignment 0-5. H1: t65sv does not let an NMI hijack a vectoring IRQ at the right clock; H2: NMI edge timing from the PPU is 1 CPU clock off. H2 is unlikely (`ppu_vbl_nmi` / `2-nmi_and_brk` pass). t65sv is unmodified by rule: needs a decision (wrapper or upstream).
- `4-irq_and_dma`: expected table starts `0 +0, 1 +1, 1 +2, 2 +3 ...` and ends `8 +526, 9 +527`; ours starts one clock early (`1 +0, 1 +1, 2 +2 ...`) and the DMA end is 2 clocks early (`9 +525`). H1 get / put parity: `rp2a03` parameter `PUT_INIT = 1` changes the pattern but does not match either. H2 DMA length: the DMA is 513 / 514 by the wiki, so the remaining offset is the IRQ timing (t65sv / APU frame IRQ), same family as 5-branch_delays_irq.
- `5-branch_delays_irq`: CK counts for `test_jmp` differ from the expected (`02 01 03 ...` pattern), CPU / APU frame IRQ timing, not the PPU.
- `sprdma_and_dmc_dma(_512)`: reports clock counts (`529 528 529 528 ...`); the suite has no readme / expected data here. v1's fixed 4-cycle DMC sequence differs from the wiki's alignment rules (halts of 517 / 518 cycles in the DMC-overlap scan; the wiki says 3-4 cycles per DMC DMA plus alignment). Needs the exact DMC DMA model of `DMA.wiki` (and the expected output of the ROM).
Evidence that would settle them: the expected output text of the suite (its source is in the ROM folders, not read), a CPU-side reference for IRQ / NMI vectoring.

## MAME function oracle
`verify/mame/ppu2c0x.cpp` md5 `ea1bd87b60ded6c82f14f356b487dbc3`, `ppu2c0x.h` md5 `7e621a813f0dbb2451d23776ee7ade17` (byte-identical to `Arcade-NintendoVsPC_MiSTer/Useful Information/mame/`). Compiled with a shim (`mame_bench/shim/emu.h`); the pen is the palette index (| emphasis << 6).
Stimulus: random tiles, nametables, 64 sprites, palettes, scroll, ctrl, mask; whole-frame state in VBL; mid-frame (mode 1): `$2006` pairs, mask bits 0/1/2/5/6/7, ctrl sprite-table / size bits at the line boundary. MODEL >= 3 swaps `$2000` / `$2001` on both sides.
Mismatch classes (all of them, over MODEL 1-6, 4 runs each):
1. MAME BG left-clip bug: `line_priority[i] ^= 0x02` in the 8 clipped columns, with sprites present on the line (clipBG, x < 8, sprites > 0): the XOR toggles the "BG opaque" priority bit, so sprites behind BG show or vanish wrongly. Never occurs without sprites on the line.
2. MAME sprite-0 fudge at X = 254 (draws the sprite on the wrong line): only with a sprite at X 254.
Unclassified: 0. Sprite overflow / sprite-0 flags are not compared (MAME does not model the diagonal overflow bug). The two classes are MAME imprecision, not fixed toward MAME.
First run: 40 % mismatches. Causes: bench stimulus (`$2000` written before `$2006` / `$2005`, so t kept the palette address' nametable bits) and the real BG shifter bug above.

## Open questions after phase 2
| # | status |
|---|---|
| 1 WARMUP | open: all test ROMs run with WARMUP = 1; evidence needed: an RGB part's power-up behaviour (Vs. hardware / a Vs. test ROM) |
| 2 CSYNC / hsync / vblank for RGB | open: parameters, nothing in MAME or the test ROMs tests them |
| 3 2C04C wording | open |
| 4 2C05 IDs | open (MAME values; MAME's own `$2002` ID handling not compared, not in the bench) |
| 5 palette byte order | SETTLED: R, G, B (MAME) |
| 6 MASK_DELAY / NMI_DELAY | SETTLED by test ROMs: 1 / 0 with `EXEC_HIGH = 1` |
| 7 `$2003` / `$2004` 1-tick caveat | open |
| 8 dot-0 fetch address | open (A12 / MMC3 tests need MMC3 docs) |
| 9 empty-slot sprite row pre-render $FF | open (same) |
| 10 `$2007` palette write asserts /WR | open |
| 11 `$2006` second write v <- t 2 ticks later | partly supported: `ppu_vbl_nmi`, `sprite_hit_tests` and `oam_stress` pass; not tested with a mid-frame scroll test ROM |
| 12 OVF unaligned start | `sprite_overflow_tests` 1-5 pass |
New open item: a random mid-frame `$2001` write bench (rendering toggled mid-line) shows ~1300 mismatches between the doc model and the RTL (one tick off in how a mid-line enable starts the fetch / sprite clear: oam bus 0xFF vs 0 at the enabling dot). Neither is hardware-verified; the generator branch was not kept.

## Doc conflicts added in phase 2
MASK_DELAY and NMI_DELAY (test ROM wins, above); `$2002` read race NMI pulse (above); DMA.wiki "+3" for a DMC DMA inside an OAM DMA vs our 517 / 518 cycles.

## Needs for the first Quartus compile and the NintendoVsPC board
- Quartus: `rp2a03_apu.sv` uses `c++` in for loops (already in the fleet's cores); pool package `chip_pool_pkg`: the harness stub lacks `sync` in `t65_o_t`, the master has it. Add `rp2c0x_i_t` / `rp2c0x_o_t` from `verify/pool_type_proposal.sv` to the master (not edited here); wrapper `rtl/rp2c0xsv_fleet.sv`.
- Board: a real phi2 `m2` and `cs` decode, `ce_m` every master tick (PPU dot = master / 4, CPU = master / 12); `EXEC_HIGH = 1`; WARMUP and PHASE choice; palette ROM load through `pal_we / pal_a / pal_d` (0xC0 bytes, R,G,B); `rp2a03` v2 ports `oam_dma_*` if OAM DMA is needed.
- Vs. boards that use MMC-less mappers need nothing; MMC1 / MMC3 / CNROM harness models need their docs.


# Phase 3 (2026-12-18)

No RTL changed (rp2c0xsv.sv 74037fc5dcb1b3f9998026e8af69d0e7, rp2a03.sv 93b0a9c10a69595160d4e6bf593c4592, t65sv untouched). All items below are verification, models and localisation.

## A. Mapper cart models (test-only, `verify/nes/nes_top.sv`, from CNROM / MMC1 / MMC3 .wiki)
CNROM (AND bus conflicts), MMC1B (serial port, consecutive-cycle writes ignored, PRG modes, CHR 4K/8K, mirroring, PRG-RAM disable from `$E000` bit 4 and from the CHR register selected by LIVE PPU A12 = SNROM), MMC3 (banking, mirroring, `$A001` protect, IRQ counter clocked by PPU A12 rise after A12 low for 3 falling edges of M2; revision switch `+mmc3alt=1` = "alternate" revision). Revision choice from the mmc3_test_2 readme: ROM 5 = normal (Sharp MMC3B/C: IRQ whenever the counter is 0 after clock/reload), ROM 6 = alternate (IRQ only on a 1->0 transition / flag reload). The cart `/IRQ` is ANDed into the CPU `/IRQ` in the harness (rp2a03 has no external IRQ pin: board work).
All cart models passed on the first run; the PPU A12 fetch pattern is therefore consistent with `mmc3_test_2/4-scanline_timing` (IRQ to the PPU clock) in MODEL 0 and 1.

| suite | ROM | MODEL 0 | MODEL 1 | note |
|---|---|---|---|---|
| ppu_read_buffer | (CNROM) | PASS | PASS | |
| mmc3_test_2 | 1-clocking .. 4-scanline_timing | PASS | PASS | |
| mmc3_test_2 | 5-MMC3 | PASS | PASS | normal revision |
| mmc3_test_2 | 6-MMC3_alt | PASS | PASS | `+mmc3alt=1` |
| MMC1_A12 | (SNROM) | runs (no protocol, demo) | runs | PRG-RAM enable follows A12 every 4 dots during sprite fetch (257-320): `+mmc1dbg=N`; the ROM does not freeze |
| ppu_vbl_nmi | ppu_vbl_nmi.nes (MMC1, 256K) | PASS | FAIL #3 (expected, 09 odd frame) | new, combined ROM |
All other rows of the phase-2 table are unchanged (full re-run: `verify/nes/run_roms.py 0 0` / `1 0`; only failures: power_up_palette (console specific), the demos without a protocol (nmi_sync, scanline, full_palette x3), MODEL 1 odd-frame tests (expected), and the B items below). `cpu_interrupts.nes` (80K = 5 PRG banks, not a power of two) is not run; its singles are.

## B. Localisation (no RTL change: every cause found is a STOP item)
Experiments used scratch copies outside the repo (`verilator_local_files/rp2c0xsv/scratch`), harness `+irqdly=N` (test-only: the CPU sees `/IRQ` N CPU clocks late).
| test | what it measures | result | localised block / evidence | status |
|---|---|---|---|---|
| cpu_interrupts_v2 3-nmi_and_irq | NMI arriving during IRQ vectoring, 12 NMI positions in 1/3-clock steps | only the last row differs (ours `20 00`, expected `25 20`) | rows 1-11 match, so PPU NMI timing is right. Scratch APU with the frame-IRQ flag one CPU clock EARLIER: the whole table matches, test PASSES | STOP: rp2a03_apu frame-IRQ timing (no-`$4014` behaviour) |
| 5-branch_delays_irq | IRQ vs branch / JMP end cycle, CK counts | all four tables off by one | same scratch APU: PASS. t65sv exonerated (its IRQ poll is right once the flag is 1 clock earlier) | STOP: same cause |
| 4-irq_and_dma | IRQ around `$4014` | head of the table 1 clock late, end 2 early | scratch APU (flag 1 earlier) fixes the head; remaining 1-clock tail is the DMA get/put phase: with APU scratch + `PUT_INIT=1` the ROM PASSES (`PUT_INIT=0`: tail off by one). `+irqdly` (later IRQ) makes it worse | STOP for the APU part; `PUT_INIT` is a DMA-only parameter, default left 0 (only demonstrably right together with the APU change) |
| sprdma_and_dmc_dma (+_512) | clocks of OAM DMA with one DMC DMA at 16 offsets | FAIL (CRC; the suite ships no source / expected table) | in-OAM overlap verified against DMA.wiki: single DMC get inside costs exactly 2 cycles (169 cases), second-to-last put +1; this is now a bench check. Remaining candidates are standalone DMC DMA timing (v1 fixed 4 cycles; wiki 3 / 4 by load / reload, halt on put) and request parity. Two scratch hypotheses (halt on put only; `PUT_INIT` 0 / 1, with the earlier-flag APU): still FAIL | STOP after 2 hypotheses: needs the DMC standalone model (no-`$4014` behaviour) and the ROM's expected output |
Scratch patch that makes 3, 4 (with `PUT_INIT=1`) and 5 pass: in `rp2a03_apu.sv` add `if (ce && !aclk && pla3 && !fc_mask && !fc_z1) fc_irq <= 1'b1;` (set the flag in the cycle before the APU step). It changes the `/IRQ` / `$4015` timing of every v1 user (Nintendo, PunchOut) and the A/B bench would show differing ticks. Option for the owner: a parameter `FC_IRQ_EARLY` (default 0 = v1) that NintendoVsPC sets.
Also found: the wiki's "DMC on the LAST OAM put: +3" case does not occur with `PUT_INIT=0` (the APU request lands on get cycles; the DMC halts after the OAM DMA and costs 4); same root as the `PUT_INIT=1` finding.

## C. MAME long run (`verify/mame_bench/run_mame_long.sh 220`)
MODEL 1-6 x seeds 1,2,3 x (no / mid-frame writes): 36 runs, 221 frames, 13,578,240 px each (488.8 M px total). Mismatching pixels per MODEL (6 runs): 2699 (identical across MODELs); per run 305-578. Classes: 1 BG left-clip XOR (13,110 px over all runs), 2 sprite-0 X=254 fudge (3,084 px), unclassified 0. The first 220-frame run showed 3 further classes (`clipBG0 clipSP1/0 x<8`, 60 px) in mid-frame runs: bench bug, not RTL / MAME: the generator derived the per-line intended mask from events drawn out of line order. Fixed (events sorted by line before the mask is derived); stimulus differs from phase 2 for midframe=1 runs. "Events unstarted" 0-4 per run are events still pending when the run ends.

## D. Mutants
`verify/nes/run_mutants_cart.py`: 8 planted, 8 caught. Caught (ROM -> status): `cart_mmc3_a12_filter_one_m2` (2-details, 4-scanline_timing), `cart_mmc3_c001_no_reload_flag` (6), `cart_mmc3_e000_no_ack` (all six time out), `cart_mmc3_alt_no_flag_reload_irq` (6), `cart_mmc3_new_no_irq_on_reload0` (2, 4, 5, 6), `cart_cnrom_bank_from_wrong_bits` (ppu_read_buffer), `ppu_a12_garbage_nt_high` (4-scanline_timing), `ppu_a12_sprite_table_from_bg_ctrl` (2, 4). Survived and dropped as untested by any local ROM: MMC1 consecutive-cycle write rule, MMC1 PRG mode 3 fixed bank (ppu_vbl_nmi.nes), `ppu_a12_8x16_table_from_ctrl` (no ROM uses 8x16 sprites with a counter): coverage gaps, not RTL faults.
`rp2a03/verify/run_mutants_dma.py`: 10 planted, 10 caught (2 new: `dma_dmc_fetch_on_put_when_oam`, `dma_dmc_never_aligns`, with the new bench checks "single DMC get inside OAM DMA = 2 cycles" and "+1 at second-to-last put"). One equivalent one noted in the script.

## Final numbers
Phase-1 suite (`run_all.sh`): MODEL 0 / 1 timing 8,844,810 dots 0 mismatches, directed 42 / 42 on MODEL 0-6. rp2a03 A/B 20 M cycles seeds 1 and 7: 0 differing ticks. DMA bench 19 / 19. Lint clean, Quartus greps empty.

# Phase 4 (2026-12-18): `rp2a03` parameter `DMC_DMA_DOC`
New behaviour behind `DMC_DMA_DOC` (default 0, bit-identical: see `rp2a03/README.md`): DMC DMA load (`$4015` write: halt attempt on the get of the 2nd following APU cycle) vs reload (first attempt on a put), failed halts retry, 3 / 4 cycles standalone, DMC-in-OAM rules unchanged. Harness parameter `DMC_DMA_DOC` in `verify/nes/nes_top.sv` (md5 c2b2758c336f73864c02e0a595ce9e51). The first hypothesis (the wiki model, no cycle-trace detours needed) fixed phase 3 section B's `sprdma_and_dmc_dma`: the missing piece was standalone DMC DMA timing, as predicted there.
`PUT_INIT=1 FC_IRQ_EARLY=1`, DMC_DMA_DOC 0 -> 1 (ROM, MODEL 0, MODEL 1): `sprdma_and_dmc_dma` FAIL -> PASS, PASS (both models); `sprdma_and_dmc_dma_512` FAIL -> PASS (both); `cpu_interrupts_v2` 1-5 PASS -> PASS; `ppu_vbl_nmi` singles + combined, `vbl_nmi_timing` 1-7, `sprite_hit_tests` 1-11: unchanged. MODEL 1 failures identical to before and expected (odd-frame ROMs: ppu_vbl_nmi 09 / 10, vbl_nmi_timing 1 / 3, combined ppu_vbl_nmi). `dmc_dma_during_read4` is not in the local ROM set.
Directed bench 94 / 74 checks (PUT 0 / 1), 16 / 16 mutants; lint (`run_lint.sh`) clean.

# 2026-12-19: CHR look-ahead (R1 / R1b) + MODEL 7 (2C04 clone) - NintendoVsPC chip pass

RTL md5: `rp2c0xsv.sv` d6baeec7, `rp2c0xsv_rgb.sv` b1719ac6, `rp2c0xsv_fleet.sv` 5028307f (was 263790da / -, the copy
NintendoVsPC still has). Pool type proposal = the master's rp2c0x types + `la_addr / la_valid / la_cpu / cpu_rd`.

**Look-ahead** (timing bench, `tb_main.cpp` LaTrack: every pattern read must have been announced, same address, `la_cpu`
= `cpu_rd`; late (< 2 dots) allowed only in scenarios with mid-frame writes): MODEL 0 / 1, 16 scenarios, 99 frames:
992,964 render reads, 0 misses, min lead 4 ticks (1 dot, re-announced), mean 15.5 ticks; 4,619 late, all with mid-line
CPU writes (`$2000` table bits / `$2006` / `$2005` between NT capture and fetch); 1,678 `$2007` refills, 0 misses, min
lead 17 ticks; 1 post-reset read (first dot after reset release, cannot be announced, reported separately). Timing
oracle 0 mismatches (313.8 M field compares per model), directed 42 / 42 on MODEL 0-6. Generator: a `$2007` read pair
before the first `$2006` of a vblank in 1 / 4 of frames (refill from `v` as rendering left it). Mutants 32 / 32 (5 new:
BG low announced as high, sprite high as low, no late re-announce, `cpu_rd` never, `v` change not announced); the
mutant runner now uses the full timing suite (the 3-scenario quick set missed 8x8-sprite and mid-write cases).

**MODEL 7** (MAME oracle `tb_mame` MODEL 7, no mid-frame writes; clone NMI enabled in 1 / 2 of frames, partial OAM writes
in 1 / 3; frame geometry checked against MAME's `m_vblank_first_scanline` / `m_scanlines_per_frame`): seeds 1-3 x 101
frames = 18.6 M pixels, **0 mismatches, 0 geometry errors**. Earlier run (before the partial-OAM / NMI stimulus): 1 pixel
in 18.6 M, class `s0x254` (MAME moves sprite 0 at x 254 up one line, its Battletoads fudge, which changed which sprites
were the first 8 on the line); the RTL follows the hardware 8-sprite rule. Bench fixes found on the way: `tb_mame` released
reset without a clock edge (the clone's reset mask 0x1E never applied; MODEL 1-6 unaffected, their reset state is 0);
the classifier read the current frame's OAM (the clone shows the previous frame's). Design fix found by the oracle:
MAME's clone `$2006` sets only the VRAM address ("doesn't affect scroll latching") -> separate `vm` register. MAME's NMI
timer does not run in the shim, so NMI is printed (`MB_NMI`), not compared. Mutants (`run_mutants_m7.py`): 13 / 13
caught, control clean. RGB (`run_rgb_mame.sh`): clone palette 0 / 128 mismatches, MODEL 1-6 0 / 3,072.

**Regression of MODEL 1-6 on the MAME oracle** (`run_mame_all.sh 24`): 24 / 92 / 65 / 97 mismatching px (seed 1 no mid,
seed 1 mid, seed 2 no mid, seed 2 mid), identical across MODELs and identical with the pre-change RTL (263790da) built
against the same bench: the changes do not move MODEL 1-6. (The phase-2 table's "24 / 65 / 135 / 77" predates the
phase-3 bench changes.) NES test ROMs (`run_roms.py 0 0`): 50 pass, the 12 others = the recorded baseline (power-up
palette, demos without protocol, MMC1_A12 screen-only, cpu_interrupts_v2 3-5 / sprdma with the harness's default rp2a03
parameters).

# 2026-12-20: MODEL 7 retired (NintendoVS; NintendoPC agreed)

The Vs. SMB bootleg board (NintendoVS `vssmbbl_board`) is now its own TTL video circuit from kevtris' schematic (sim
pixel-exact vs MAME, owner HW-tested), so nothing uses MODEL 7. Removal by constant propagation (`M7` = 0 at every
use): MODELs 0-6 never had `M7` = 1, so their logic is the same expressions. Removed: `col7` / `clone` / `cv_we` /
`cv_addr` / `cv_d` / `cv_q`, the clone OAM bank / pointer / clear, `vm`, `xpage`, the clone timeline, the 512-byte OAM
(256 again), the clone palette (`rom_c`) in `rp2c0xsv_rgb`; bench: MODEL 7 branches of `tb_mame.cpp` (random streams of
MODEL 1-6 unchanged: every removed `R()` call sat behind `MODEL_N == 7 &&`), `tb_rgb_mame.cpp` clone block, `ref_ppu`
case 7 / `ref_geom`, `run_mutants_m7.py`, `tb_common.h` side-port lines; master `chip_pool_pkg` cv fields.
Proof (pre-change RTL vs new, same benches): `run_all.sh` output identical line for line (timing + coverage MODEL 0 / 1,
directed 42 / 42 MODEL 0-6); `run_mame_all.sh` (MODEL 1-6, seeds 1 / 2, midframe 0 / 1) identical; RGB vs MAME 0 / 3072;
`run_mutants.py` 32 / 32; `run_lint.sh` clean (`pal_d[7:3]` now unused: lint pragma).
