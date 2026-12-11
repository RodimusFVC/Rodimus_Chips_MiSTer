# mc8123 — verification report

Run 2026-11-27 on the laptop: Verilator 4.204, g++ 16.2, python3.14. No Quartus run, no hardware.
`rtl/mc8123.sv` md5 `a78f64ce47e3cbe45b80166a0f2c160a`, `rtl/mc8123_fleet.sv` md5 `e5a62293afc77c07ad6cc6ec1d4f928f`,
`verify/mc8123_ref.h` md5 `87a0c16bbd2a68b7812567747e9755a0`. Reference source: MAME 0.289
`src/devices/cpu/z80/mc8123.cpp` md5 `749c1b574bc0298f6b36e07eb81b58ca` (copied unchanged to `verify/mame/`; the same
file as `Arcade-SegaSystem16_MiSTer/Useful Information/mame/mc8123.cpp`). Logs in
`/Work/Projects/verilator_local_files/mc8123/` (`*.log`, `full_results.txt`).

## Result

| Check | Result |
|---|---|
| `gen_mc8123.py --check` (RTL blocks = a fresh translation of `mc8123.cpp`: key index, 7 functions, key decode / case table) | OK |
| `gen_mc8123.py --check-ref` (`mc8123_ref.h` carries MAME's 11 items + `generate_key` verbatim, 18 seed-table rows) | 12 / 12 OK, 18 rows |
| `ref_selftest` (reference vs values worked out by hand from the source) | 32 checks, 0 failed; all 512 (key byte, opcode / data) pairs are permutations |
| `verilator --lint-only -Wall`: `mc8123` STAGES 1 and 2, `tb_top`, `mc8123_fleet` STAGES 1 and 2 against the scratch master package + proposal | clean (no waivers) |
| `fwdref.py rtl/mc8123.sv rtl/mc8123_fleet.sv` | silent |
| Lockstep, STAGES = 1 (latency 1) | **0 mismatches**, 1,016,783,764 compared outputs, 1.07 G clocks |
| Lockstep, STAGES = 2 (latency 2) | **0 mismatches**, 1,017,212,170 compared outputs, 1.13 G clocks |
| t80sv running an encrypted program (4 keys x 3 hookups x 2 latencies) | **24 / 24 runs identical** to the plain-ROM run |
| Mutation controls (31 single-point bugs; 55 builds over the latencies where the code is live) | **31 / 31 caught (55 / 55 builds)**, control passes at both latencies |
| Quartus 17 compile / hardware | not yet |

### Compared outputs per job (each latency)

| Job | Compared | What |
|---|---:|---|
| decode | 131,072 | every key byte 00-FF x every byte x opcode / data; `key_d` driven directly, `a` random (must not matter); ref = MAME `decrypt_internal` |
| keyaddr | 131,072 | every address x opcode / data: `key_a` vs the index MAME's `decrypt()` reads (found by probing it with 13 one-bit key arrays) |
| sweep | 503,316,480 | 15 keys x every address x every byte x opcode / data (33,554,432 per key), `key_d = key[key_a]` through the chip's own `key_a`; ref = MAME `decrypt(addr, byte, opcode)` with that key |
| passthru | 20,000,000 | `en = 0`, everything else random: `dout == din` |
| hold | 20,000,000 (S2: 19,999,999) | random `vin` strobes (1 in 3), garbage on every input between them: `vout` = `vin` delayed, `dout` changes only after a `vin` clock and equals that clock's decode |
| bus | 473,205,140 / 473,633,547 | Z80-like bus traffic, 3 board maps x 2 port models, 12 board / key combinations, 1 M instructions each (below) |

### Keys (`verify/keys.h`; no ROM file is read)

| # | Key | # | Key |
|---|---|---|---|
| 0, 1 | random bytes | 7 | LCG 317-0054 Shinobi sound CPU (seed 088992, bound 1800) |
| 2 | random, 1/8 FF | 8 | LCG 317-0066 Altered Beast sound CPU (ED8600, 1800) |
| 3 | random, 1/2 FF | 9 | LCG Center Court sound CPU (640506, 1800) |
| 4 | all FF (pass-through everywhere) | 10 | LCG 317-0029 Block Gal (091755, 1800; MAME marks the bound uncertain) |
| 5 | all 00 | 11 | LCG 317-0040 Toki no Senshi (068713, 1C00) |
| 6 | ramp `i*37 + i/256` (every byte value in every region) | 12 | LCG 317-0043 Wonder Boy Monster Land (640708, 1C00) |
| | | 13, 14 | LCG 317-0064 Ufo Senshi Yohko Chan (880603, 1C00), 317-5014 DakkoChan (206850, 1C00) |

The LCG keys are built by MAME's own `generate_key()` and seed table (both from the comment at the top of
`mc8123.cpp`, extracted with the reference); they have the structure of the real keys (no FF below the bound, FF from
it). aliensyn7's chip (317-00xx) has no seed in MAME's table.

### Bus traffic (both latencies together; `full_results.txt` has every run)

| Board map | Ports | Opcode fetches, encrypted | Data reads, encrypted | Raw ROM through the chip (`en = 0`) | RAM / I/O (around the chip) | `DD CB d op` 4th-byte reads | Slow-port wait clocks | Held-output checks |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 16B sound (keys 7, 8, 9, 0, 3) | block RAM | 9,318,521 | 10,225,904 | 5,954,097 | 1,188,630 | 368,368 | — | — |
| | slow | 9,301,164 | 9,840,503 | 5,985,832 | 1,561,357 | 368,359 | 215,834,114 | 297,783,279 |
| System 1 Block Gal (keys 10, 1) | block RAM | 3,415,089 | 3,473,769 | 2,424,380 | 1,591,061 | 150,034 | — | — |
| | slow | 3,421,914 | 3,481,010 | 2,429,726 | 1,575,213 | 150,236 | 80,149,247 | 113,171,957 |
| System 2 (keys 11-14, 2) | block RAM | 10,996,541 | 11,825,267 | 0 | 3,860,169 | 368,358 | — | — |
| | slow | 10,999,333 | 11,825,711 | 0 | 3,862,075 | 368,333 | 196,056,698 | 276,862,186 |

Expected values come from MAME's `decode()` run over the board's ROM image with the driver's length (16B and Block Gal
0x8000, System 2 the whole region with banks at 0x10000), read back through the driver's maps (System 2: bank `b` at
`0x10000 + b * 0x4000 + (A & 0x3FFF)`; Block Gal 8000-BFFF and the 16B bank window raw). The board's `en` rule (README
table) is asserted against that on every access. Traffic: M1 fetches at PC with CB / ED / DD / FD prefixes and refresh
cycles, `DD CB d op` with the op byte as a data read, 0-2 operand reads, ROM table reads, RAM reads / writes, stack,
jumps into the fixed ROM, the banked / raw window and RAM, bank switches (16B 8 banks, System 2 4). Block RAM ports:
address in clock 0, ROM and key bytes in clock 1, `vin` tied 1, checked at `1 + STAGES` and while the Z80 waits.
Slow ports: ROM 1-12 and key 1-15 clocks (independent), `vin` in the clock both are present, `en` / `m1` / `a` and the
port inputs randomised right after the `vin` clock, `dout` checked at `vout` and held over the following idle clocks.

### t80sv with an encrypted ROM (`make z80`, `make z80margin`)

The chips repo's t80sv (T80se, Mode 0, T2Write 1, IOWait 1, as the cores use it; read from its folder) runs a
hand-assembled program on the 16B sound map (0000-7FFF ROM through the chip with `en = !A15`, F800-FFFF RAM, I/O
ports): LDIR / CPIR over ROM tables, `(IX+d)` / `(IY+d)`, `DD CB d op` / `FD CB d op` (BIT / SET / RES), CB / ED ops,
CALL / RET / RST / PUSH / POP, LD R / LD A,R, IN / OUT. The plain run (3 M clocks) gives 104,278 bus events (55,045 M1
fetches, 40,306 data reads, 29 I/O reads, 8,898 writes / outs); 84 ROM bytes were only fetched with M1 and 378 only read
as data, none both. Each byte is then encrypted for the key half the CPU used (inverse of MAME's `decrypt()`;
406-460 of the 462 bytes change) and the program runs again through the chip:

| Hookup | Keys 7, 8, 9, 2 at STAGES 1 and 2 |
|---|---|
| block RAM ports, address / M1 latched at the start of each read | identical, all 104,278 events, clock for clock |
| slow ports (ROM 1-12, key 1-15 clocks), CPU clock enable held until `vout` | identical as far as it gets (77-79 k events) |
| block RAM ports fed from the CPU's live address bus and `M1_n` | identical, all 104,278 events |

Smallest CPU clock-enable period (fabric clocks) with the identical trace: latched 3 (STAGES 1) / 4 (STAGES 2); live
bus 2 / 2; slow ports 2 / 2. Three mutant RTL copies (opcode / data swapped, key index A1 / A2 swapped, a type3b
condition) all make this run diverge (events 0, 2 and 17).

## Method

1. **Reference.** `verify/mc8123_ref.h` is generated by `gen_mc8123.py --write-ref` from `verify/mame/mc8123.cpp`: the
   `BITS` helpers, the seven `decrypt_type*`, `decrypt_internal`, `decrypt`, `decode`, and `generate_key` plus the seed
   table from the header comment, cut out by brace matching (not retyped) and re-compared by `--check-ref`. The shell
   replaces only the `z80_device` base and the region finder (`m_key` is a plain pointer) and supplies `BIT` /
   `bitswap<N>` / integer-type shims.
2. **RTL from the same source.** `gen_mc8123.py --write` translates the seven functions mechanically (BIT, BITS,
   bitswap, braces, `^=`; every token checked against an allowed set) and emits the key index and the key decode from
   parsed facts (XOR terms, opcode flips, case table, the `bitswap<12>` of `decrypt()`); `--check` re-does it and
   compares. The pipeline around it is hand-written.
3. **Self-test.** Hand-worked values for key FE / 00 in both spaces, key FF = identity, no other identity key, the key
   index bits (A9 / A7 / A5 / A3 unused, A8 -> bit 5, A14 -> bit 10, opcode / data halves), `decode()`'s bank remap
   (offsets >= C000 as `0x8000 + (offset & 0x3FFF)`), `generate_key(088992)` first byte 3F and the FF fill.
4. **Lockstep.** One vector per clock, expected values compared `STAGES` clocks later through a queue, flushed at the
   end; `vout` checked with every compare. Jobs as in the tables; `run_full.py` runs 86 processes (both latencies).
5. **Mutants** (`run_mutants.py`, `quick --first` per build): key index half / A9 for A8 / A1-A2 swap; key not
   inverted, FF bypass dropped, data param flip dropped, data type flip dropped, opcode / data swapped, a type term, a
   swap term, a param term, case 1 -> type1a, cases 6 / 7 swapped; type0 swap table, type1a param 2 ignored, type1b mask,
   type2a `||` -> `&&`, type2a inner bitswap, type2b param mask, type3a condition bit, type3b `&&` -> `||`, type3b param
   index; `en` ignored, `dout` not held, `vout` not delayed, STAGES 2 `vin` / `m1` / `din` / `en` / key not registered,
   STAGES 1 with an extra register. The first mismatch of each is in `mutants.log`.

## Bench notes

- `eval()` runs between input changes and the clock edge (as in the fd1089 bench), so flops see settled inputs.
- The first mutant run had two survivors at STAGES 2 (`dout` not held, `m1` not held): the input registers' `vin`
  enable was redundant with the output's `vin` gate, so it was removed (inputs now registered every clock) and the
  mutant list got `vin` / `m1` unregistered instead. Behaviour at the ports is unchanged; everything above was rerun on
  the final RTL.
- The lockstep proves the module equals MAME's model for every (key byte, byte, space) and every address; it does not
  show MAME's model equals the silicon (MAME is the accepted reference). MAME's own limits apply: RAM is never
  decrypted (the board routes it around), M1 fetches from 16B F800-FFFF read FF in MAME.

## Open

- Quartus 17 compile: ALMs / fmax at STAGES 1 and 2 (owner).
- First hookups: SegaSystem16 board 2 (six sets) and SegaSystem1-2 (replacing `jtmc8123`); then hardware.
