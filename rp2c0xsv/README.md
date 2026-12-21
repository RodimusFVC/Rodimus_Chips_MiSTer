# rp2c0xsv

Ricoh RGB PPU (RP2C03 / RP2C04 / RP2C05) in SystemVerilog, cycle accurate, with an RP2C02 mode for testing. Own design
2026-12-18, written from documentation only (clean room). Spec: vault `Projects/Rodimus_Chips_MiSTer/Claude/rp2c0xsv_design_2026-12-18.md`.

Status: **sim-verified** (phases 1-3: doc timing bench, directed tests, MAME function oracle (200+ frames), NES test-ROM harness with NROM / CNROM / MMC1 / MMC3 cart models, mutants); not yet in Quartus / HW, not yet in a core. See `STATUS.md`, `REPORT.md`.

| MODEL | part |
|---|---|
| 0 | RP2C02 (composite, odd-frame skip) - test mode |
| 1 | RP2C03 |
| 2 | RP2C04-0001/2/3 (palette variants via the ROM loader) |
| 3 | RP2C05-01 |
| 4 | RP2C05-02 |
| 5 | RP2C05-03 |
| 6 | RP2C05-04 |

(MODELs 2-6: 2C04 uses the plain register map, MODEL 3-6 use the 2C05 swapped decode and per-variant `$2002` ID bits, `#unverified`; see REPORT.md.)

## MODEL 7 retired (2026-12-20)

MODEL 7 (the Vs. SMB bootleg's 2C04 clone, added 2026-12-19) was removed with its `col7` / `clone` outputs, the `cv_*`
CPU VRAM side port and the 512-byte OAM: the bootleg's board (NintendoVS `vssmbbl_board`) is now its own TTL video
circuit from kevtris' schematic. Agreed by both users of this chip (NintendoVS, NintendoPC). MODELs 0-6 unchanged
(REPORT.md 2026-12-20).

## CHR look-ahead outputs (2026-12-19)

`la_addr / la_valid / la_cpu / cpu_rd`, for boards whose pattern ROM is slow (NintendoVsPC reads CHR from DDR3): every
pattern fetch's address is announced (one-clock `la_valid` pulse on a dot tick) before its read - BG low plane when the
NT byte is captured, high plane one dot later, sprites at the first two dots of their 8-dot slot (3-5 dots ahead); an
address changed by a CPU write in between is re-announced at the fetch's ALE dot (1 dot ahead). `la_cpu = 1`: the
address is `v` after a `$2006` load / `$2007` access / any change outside the fetches = where the next
`$2007` read refills its buffer from; `cpu_rd` marks the PPU-bus read that is that refill. Pool type fields in
`verify/pool_type_proposal.sv` (master package not edited yet).

## Run-time MODEL (2026-12-18)

`MODEL_RT = 1` takes the model from the `model_rt[2:0]` port, latched while `por` / `!rst_n` (one rbf for every PPU type:
NintendoVsPC picks it per game); `MODEL_RT = 0` (default) = the `MODEL` parameter, unchanged (constants fold). Verified:
default suite identical (timing bench 0 mismatches MODEL 0 + 1, directed 42 / 42 on MODEL 0-6); run-time mode built as
MODEL 0 with `model_rt` = 0..6 (`RT=1 verify/run_build.sh <M> <dir>`): the same numbers on every model; mutants 27 / 27.
`rp2c0xsv_fleet` passes `MODEL_RT` and maps `i.model` (master `chip_pool_pkg::rp2c0x_i_t`) to `model_rt`.

## Files

| file | what |
|---|---|
| `rtl/rp2c0xsv.sv` | the PPU core (ports per spec §6, debug ports under `ifdef VERILATOR`) |
| `rtl/rp2c0xsv_rgb.sv` | palette ROM (loaded via `pal_we/pal_a/pal_d`, byte order R,G,B per MAME) + emphasis + 3-bit and 8-bit RGB |
| `rtl/rp2c0xsv_fleet.sv` | wrapper PPU + RGB on the pool types `rp2c0x_i_t` / `rp2c0x_o_t` (proposal in `verify/pool_type_proposal.sv`, not in the master yet) |
| `verify/timing_table.py` | generates `timing_table.csv` (per-dot schedule, a citation per row group) and `timing_sync.csv` |
| `verify/tb_*.h/.cpp` | Verilator bench: dot-level reference model (`tb_ref.h`), random timing bench (`tb_main.cpp`), directed tests (`tb_directed.h`), RGB check (`tb_rgb.cpp`) |
| `verify/run_build.sh`, `run_all.sh`, `run_rgb.sh`, `run_mutants.py` | build one MODEL / run everything / RGB check / planted-bug check (27 mutants; one is caught by a test ROM) |
| `verify/run_lint.sh` | Verilator 4.204 `-Wall` on the PPU, RGB, fleet wrapper and `rp2a03` |
| `verify/pool_type_proposal.sv` | the one pool type pair for the master (`rp2c0x_i_t` / `rp2c0x_o_t`); the master is not edited |
| `verify/mame/ppu2c0x.cpp`, `.h` | MAME's PPU, byte-identical copies (md5 in `REPORT.md`), test oracle only |
| `verify/mame_bench/` | MAME function oracle: `shim/` (device API stand-in), `ref_ppu.*` (C API), `tb_mame.cpp` (per-pixel `col` compare), `tb_rgb_mame.cpp` (RGB tables), `run_mame_build.sh <MODEL>`, `run_mame_all.sh`, `run_mame_long.sh` (phase 3: 220 frames, seeds 1-3), `run_rgb_mame.sh` |
| `verify/nes/` | test-ROM harness: `nes_top.sv` (t65sv + `rp2a03` v2 + PPU + 2 KB RAM + 2 KB CIRAM + cart models NROM / CNROM / MMC1B / MMC3 (+ alternate revision), cart IRQ ANDed into the CPU `/IRQ`), `nes_tb.cpp`, `run_nes_build.sh`, `run_roms.py`, `run_mutants_cart.py` (11 cart / A12 mutants) |

## CPU access timing (phase 2)

`EXEC_HIGH = 1` (default): a CPU register access executes on the second master tick of phi2 (`cs & m2`), read data is held from there. The board must give the real
phi2 (`m2`), a `cs` decode of `$2000-$3FFF`, and `ce_m` on every master tick. `EXEC_HIGH = 0` is the phase-1 legacy instant (tick after m2 falls). `MASK_DELAY = 1`, `NMI_DELAY = 0` are
calibrated against `ppu_vbl_nmi` 05 / 07 / 10 (the test ROM wins over the docs, see `REPORT.md`).

## Run

```
verify/run_all.sh          # MODEL 0..6 build + run, one at a time; timing bench on 0 and 1, directed tests on all
verify/run_rgb.sh          # rp2c0xsv_rgb functional check
verify/run_lint.sh
verify/mame_bench/run_mame_all.sh 24   # MAME oracle, MODEL 1..6 (builds each)
verify/mame_bench/run_mame_long.sh 220 # long run: MODEL 1..6 x seeds 1-3 x (no / mid-frame writes)
verify/mame_bench/run_rgb_mame.sh      # rp2c0xsv_rgb vs MAME init_palette_tables
verify/nes/run_roms.py <MODEL> <PHASE> [substr ...]   # test ROMs from verilator_local_files/rp2c0xsv/testroms (never copied)
python3 -B -I verify/run_mutants.py [name ...]
python3 -B -I verify/nes/run_mutants_cart.py [name ...]   # cart / A12 mutants, caught by the mapper test ROMs
PHASE=2 verify/run_build.sh 0 <objdir>    # other clock-divider phases
```
Scratch and build output go to `/Work/Projects/verilator_local_files/rp2c0xsv/`. The bench needs `RP2_VERIFY_DIR` (set by `run_all.sh`).

## Verification

Numbers are in `REPORT.md`. Short form: 0 mismatches over the random timing bench (MODEL 0 and 1), 42 directed tests pass on all 7 MODELs, MAME oracle: every mismatch in a documented MAME-imprecision class, test ROMs: see the table in `REPORT.md`, 27/27 + 11/11 (cart / A12) mutants caught, lint clean, Quartus 17 greps empty.
Caveat: the doc reference model and the RTL share an author and had the SAME background-shifter bug (found by MAME + the sprite-hit test ROMs in phase 2); the independent checks are the directed tests, MAME and the test ROMs.
