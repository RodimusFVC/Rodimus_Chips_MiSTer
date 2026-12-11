# sega_315_5195 — REPORT

Date 2026-11-27. Reference: MAME `sega_315_5195_mapper_device` + the System 16B `memory_mapper()` callback
(`315_5195.cpp` md5 bc8079c6..., `315_5195.h` 4722ac72..., `segas16b.cpp` ad7e292c..., md5s of all four inputs in
`verify/ref_5195.h`), extracted verbatim by `verify/gen_ref.py` (class, 22 member functions, the ROM board enum,
`memory_mapper`, `init_generic` + 5 variants) behind a shim for MAME's address space. Tools: Verilator 4.204, g++ 16.2.

## Reference selftest (`make selftest`)

49 / 49 checks of the reference + bench board against values worked out by hand from the sources: the reset map,
moving region 0, 512 KB windows (base bits ignored, ROM mirrored), UDS-only writes ignored, open bus at the PC (CPU
port) and `FF` (MCU port), register 02 reset line and status, the sound latch both ways (incl. UDS-only read without
side effect), register 04 levels (`0B` -> 4, `07` ignored, `00` -> 7, acknowledge), work RAM mirror, transfer write and
read (A24 dropped), transfer read of an unused register (`FF`, open-bus byte), the 5704 write-only region, the 5358 ROM
clamp (region 1 past the ROM end, region 2 with no ROM, both still swallowing writes), tile / text RAM split by size,
priority (lower index wins), reset leaving a held interrupt.

## Lockstep (`make full`, 16 processes, ~10 s)

The bench is a System 16B board around the chip + `sega_315_5195_s16b`: CPU and MCU requesters, a board memory answering
`acc_req` after 0 / 1 / 2 / 3 / 12 wait clocks, sound-latch reads / writes, interrupt acknowledges (random levels), resets,
random program-ROM sizes (64 KB-1 MB, incl. sizes that cut ROM regions short) and work-RAM sizes, all six ROM boards.
MAME is applied at the clock the contract says each access takes effect; compared are every board access (target, word
address, direction, data, byte mask) in order, every read value, the ack timing (pass-through in the same clock,
register ops one clock later, transfers after their last access) and, after every clock outside a transfer, the outputs
(`pbf`, `mcu_int`, `snd_dout`, `ipl` against MAME's 68000 line states, `cpu_rst`, `rsize`, `irq_set` count) and the registers.

| | |
|---|---|
| runs | 64 (directed x 8, every size / base x 4, overlaps x 4, random x 48 x 8 M clocks over 4 board configs each), **0 failed** |
| clocks | 389,874,830 |
| operations | **151,379,465** = CPU region reads 21,837,805 + writes 23,599,583, CPU register reads 11,777,199 + writes 14,928,380, MCU reads 14,062,162 + writes 23,314,014, latch reads 15,220,553 + writes 15,219,192, iacks 11,413,516, resets 7,061 |
| transfers | 1,838,182 (629,924 of them reached the board) |
| board accesses compared | 46,067,312 |
| values compared | 7,483,155,512 |
| board configurations | 596 |
| **mismatches** | **0** |
| coverage | 154 / 154 bins hit |

| bins | hits |
|---|---|
| region n won a read, n = 0..7 | 4,114,179 / 2,352,385 / 1,287,515 / 3,531,186 / 3,125,072 / 2,770,598 / 2,455,907 / 2,200,963 |
| region n won a write | 4,467,345 / 3,876,713 / 2,874,440 / 3,090,539 / 2,740,528 / 2,432,296 / 2,166,460 / 1,951,262 |
| region n won at size code s (32 bins) | min 804,454, max 3,232,609 |
| register 00-1F read (32 bins) | min 417,692, max 3,235,135 |
| register 00-1F written (32 bins) | min 194,791, max 2,691,261 |
| overlap (2+ regions cover, lowest claimed wins) | 17,343,120 |
| read fell through a covering region | 4,515,460 |
| write fell through a covering region | 636,682 |
| read fell through a ROM region (no ROM there / write-only) | 1,920,082 |
| open bus via a CPU register read | 8,231,376 |
| open bus via a transfer read | 665,169 |
| UDS-only register read (FF00, no effect) | 1,865,896 |
| UDS-only register write (no effect) | 2,235,536 |
| transfer read of a region | 362,473 |
| transfer write to a region | 267,451 |
| transfer read of the registers | 783,630 |
| transfer write to the registers | 424,628 |
| nested transfer (write to 05 = 02) | 7,962 |
| latch read + register 03 write, one clock | 101,425 |
| register 03 read + latch write, one clock | 109,901 |
| iack of the held level | 1,747,228 |
| iack of another level | 9,666,288 |
| iack + register 04 write, one clock | 75,725 |
| cpu_rst rises | 264,232 |
| cpu_rst falls | 264,219 |
| ROM board 171-5358 small | 93 |
| ROM board 171-5358 | 86 |
| ROM board 171-5521 | 94 |
| ROM board 171-5704 | 157 |
| ROM board 171-5797 | 80 |
| ROM board Korean | 86 |
| board target none (absorbed write) | 8,518,569 |
| board target IO | 4,217,586 |
| board target PAL | 4,692,882 |
| board target TILE | 2,374,371 |
| board target TEXT | 2,905,048 |
| board target SPR | 5,948,753 |
| board target WRAM | 6,721,589 |
| board target ROM | 6,924,514 |
| board target tile bank | 1,293,837 |
| board target compare chip 2 | 865,346 |
| board target math | 985,180 |
| board target YM2413 | 619,637 |
| transfer address bit 24 dropped | 770,973 |
| pass-through with board wait states | 79,519,993 |
| CPU waits for an MCU op | 14,628,605 |
| MCU waits for a CPU access | 2,468,957 |

Directed (`directed`): for each of the 6 ROM boards x 6 ROM sizes: accesses right after reset, the standard 16B layout
(from MAME's hard-wired bootleg map: ROM at 0, tile `0x400000` / text `0x410000`, sprites `0x440000`, palette `0x840000`,
I/O `0xC40000`, work RAM `0xFF0000`, tile bank / chips at `0x3E0000` / `0x3F0000`, ROM regions per board) written as byte
writes at `0xFE00xx` ascending and descending, every region swept at its boundaries (`0`, `0x7FE`, `0x800`, `0xFFE`, `0x1000`,
`0x3FFE`, `0x4000`, `0xFFFE`, `0x10000`, ...), i8751-style traffic (IRQ levels, sound bytes, 68000 reset hold / release,
transfers to and from work RAM, status reads), 12 nested transfers, MAME's OutRun-bootleg register image
(`init_outrunb`) through the MCU port, then random traffic. `sizes`: every size code x every base (256) of every region
over the reset layout, accesses inside, below and above each window; then 3,000 random reprogrammings per ROM board.
`overlap`: every pair of regions x every size pair on the same base (or one base bit apart), accesses where they overlap,
for every ROM board.

## Mutants (`make mutants`)

25 single-point RTL bugs (priority 1 over 0, claim ignored, 512 KB mask wrong, base bit 7 ignored, size-1 offset wrong,
size register bits 2-1, status on any bit, MCU port reading open bus, UDS-only writes hitting the registers, `xxxxx111`
setting a level, level not inverted, acknowledge of any level clearing, reset clearing the held interrupt, latch read
beating a same-clock write, register-03 read keeping `mcu_int`, `pwrite` dropping the byte, transfer write using the read
address, transfer register read high byte, transfer writing the high byte, no nested transfer, transfer open bus as on the
MCU port, MCU overtaking a waiting CPU, pass-through ack before the board's ack, A24 kept, transfer byte enables from the
CPU): **25 / 25 caught**, control passes. Log: `.../sega_315_5195/mutants.txt`.

## Lint / checks

* `verilator --lint-only -Wall` (4.204): `rtl/sega_315_5195.sv`, `rtl/sega_315_5195_s16b.sv`, `verify/tb_top.sv`,
  `rtl/sega_315_5195_fleet.sv` (against the master package; scratch step removed 2026-12-01): clean.
* `fwdref.py` on the three RTL files: prints nothing. `t48sv/verify/lint/q17_check.py`: 0 findings (the master `tools/` has
  no Quartus-17 checker).

## Not measured / limits

* No Quartus run. Expected for the mapper: ~240 registers, 8 masked 8-bit window compares, an 8-way priority encoder, the
  20-bit offset mux, the register read mux; ~250-350 ALMs, no DSP, no memory. The 16B helper: three 23-bit ROM-size
  compares and small muxes (~60-100 ALMs). The pass-through decode path (`cpu_a` -> window compare -> helper claim ->
  priority -> `acc_off` -> board address) is combinational: check it at the board's clock.
* Boot sequences of the real games are in their ROMs (not in MAME, and ROMs are not read here); the bench uses MAME's
  bootleg / explicit images and exhaustive size / base / overlap sweeps instead.
* Open bus: the chip uses the board's `obus` byte; the bench supplies MAME's value and keeps the 68000 PC off register
  offsets 00-03 (where MAME's open-bus fetch would read a register, and 03 would clear `mcu_int`).
