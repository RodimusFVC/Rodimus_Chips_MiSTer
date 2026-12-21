# rp2c0xsv status (2026-12-20)

- 2026-12-20 (NintendoVS, agreed with NintendoPC): MODEL 7 RETIRED (the Vs. SMB bootleg board is now its own TTL video
  circuit). Removed: M7 logic, `col7` / `clone` / `cv_*` ports, 512-byte OAM (back to 256), clone palette path,
  master `chip_pool_pkg` cv fields, MODEL 7 bench / mutants. MODELs 0-6: suite, MAME bench and RGB identical to the
  pre-change run, mutants 32 / 32, lint clean. See REPORT.md 2026-12-20.
- 2026-12-19 (NintendoVsPC chip pass): CHR look-ahead outputs (`la_*`, `cpu_rd`) and MODEL 7 (Vs. SMB bootleg clone,
  from MAME's behaviour, owner exception) DONE in sim: timing / directed / NES ROMs / MAME 1-6 unchanged, look-ahead 0
  misses, MODEL 7 vs MAME 18.6 M px 0 mismatches, mutants 32 / 32 + 13 / 13 (MODEL 7). Open: master `chip_pool_pkg`
  types (proposal), Quartus 17 compile, NintendoVsPC's `rtl/rodimus` copy sync (at its wiring step). See REPORT.md.

- Phase 1: DONE (RTL MODEL 0-6, doc timing bench, 42 directed, mutants).
- Phase 2: DONE except the items below. `rp2a03` v2 (OAM DMA, A/B 0 differences), NES test-ROM harness (NROM), MAME function oracle (MODEL 1-6, classified), `rp2c0xsv_rgb` vs MAME 0 / 3072, pool type proposal, 27 / 27 mutants. RTL bug fixed: background shifters (LSB-first, attribute window one tile early).
- Not in a core. Not synthesised in Quartus 17 yet (greps + Verilator lint only).
- Open: MMC1 / MMC3 / CNROM harness models (docs missing); `cpu_interrupts_v2` 3 / 4 / 5 and `sprdma_and_dmc_dma` (CPU / APU / DMC side); mid-line `$2001` enable differs between the doc model and RTL; open questions in `REPORT.md`.
- Phase 3 (2026-12-18): DONE except STOP items. CNROM / MMC1 / MMC3 cart models in the harness, all mapper ROMs pass (MODEL 0 + 1); MAME 220-frame run, 0 unclassified; 8 / 8 cart-A12 mutants + 10 / 10 DMA mutants. STOPPED: `cpu_interrupts_v2` 3 / 4 / 5 are caused by the rp2a03 APU frame-IRQ flag being 1 CPU clock late (scratch patch makes them pass; changes v1 behaviour: owner decision, see REPORT.md phase 3); `sprdma_and_dmc_dma` needs the standalone DMC DMA model + expected output.
