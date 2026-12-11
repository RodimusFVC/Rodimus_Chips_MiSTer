# fd1089 — verification report

Run 2026-11-26 on the laptop, Verilator 4.204, g++, python3. No Quartus run, no hardware.
`rtl/fd1089.sv` md5 `cd30ed15c1fa484511c196832a56db50`. Build output in `../build` (scratch).

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall`, `fd1089` STAGES=1 and STAGES=2, and `tb_top` (no lint_off) | clean, no warnings |
| `gen_fd1089.py --check` (tables in the RTL = `fd1089.cpp`, re-parsed; every row a permutation of 0..7) | OK: base 256, addr_param 16, data_param 16 |
| `gen_fd1089.py --check-ref` (`fd1089_ref.h` carries MAME's 3 tables + 5 function bodies verbatim) | 8 / 8 OK |
| `ref_selftest` (reference vs hand-derived values) | 59 checks, 0 failed |
| Lockstep STAGES=1 (latency 1) | **0 mismatches**, 93,886,080 vectors |
| Lockstep STAGES=2 (latency 2) | **0 mismatches**, 93,886,080 vectors |
| Mutation controls (26 single-bug RTL copies, STAGES variants where the code is live) | **26 / 26 caught**, 0 survivors |
| Quartus 17 compile / hardware | not yet |

### Vectors per class (each variant)

| Class | Vectors | What |
|---|---:|---|
| decode | 67,108,864 | chip {A, B} × key byte 0..255 × {opcode, data} × every 16-bit word (2 × 256 × 2 × 65,536); the word address is randomised each vector (it must not matter) |
| keyaddr | 16,777,216 | every word address 0..2^23-1 × {opcode, data}: `key_a` vs the index MAME's `decrypt_one` reads |
| passthru | 4,000,000 | chip 0 and 3, random everything: `dout == din` |
| e2e | 6,000,000 | 3 random 8 KB keys (1/8 of the bytes 0), random addresses / words / chip / op; the caller's 1-clock ROM and key ports modelled, op / chip held for the access; `dout` = MAME `decrypt_one(addr, word, key, op)` at the contracted latency, and stable while the inputs are held |
| **total** | **93,886,080** | |

## Method

1. **Reference.** `verify/fd1089_ref.h`: MAME's `fd1089.cpp` text — the three tables, `rearrange_key`, both `decode`s,
   `decrypt_one`, `decrypt` — extracted by `gen_fd1089.py --write-ref` (not retyped) and re-compared by `--check-ref`
   (whitespace-normalised). Our shell replaces only MAME's `m68000_device` base and regions (a `m_key` pointer) and
   supplies `BIT` / `bitswap<N>` / integer-type shims.
2. **Reference self-test.** `ref_selftest.cpp`: `rearrange_key(0x01)` opcode → `0x1d`, data → `0xe0`; `decode(0, 0x01)`
   opcode A `0xb6`, B `0x01`, data A `0x0f`; `decrypt_one` words `0xb440` / `0x0c48` (all worked by hand from the
   source before running); mask `0xfc48` untouched bits; key 0 = pass-through for every word / chip / space; key
   index bits (address bits 1, 3, 5, 9, 16..23 → index bits 0..3, 4..11, and the unused bits 2, 4, 8 map to nothing);
   A and B differ on > 1000 (value, key) pairs.
3. **decode.** The reference is MAME's `decrypt_one` itself with a key array filled with the key byte. The RTL gets
   that byte on `key_d`. One vector per clock, the expected value compared `LAT - 1` clocks later through a queue,
   flushed at the end so no vector is left uncompared.
4. **keyaddr.** The reference index is read out of MAME's unchanged `decrypt_one`: 12 key arrays whose byte `i` is bit `j`
   of `i & 0xfff`, plus one whose byte is `i >= 0x1000`; a probe word that decode changes under key 1 reveals which
   byte was read (13 probes per address). Sanity: the probe's opcode / data half must be the opposite of `op`.
5. **e2e.** Models the caller: clock 0 presents `a`/`op`/`chip` and reads `key_a`; clocks 1..3 present `din` (ROM
   word) and `key_d = key[key_a]`, address / op / chip held. Checked at clock `LAT`, then once more after a further
   held clock (output must not move).
6. **Mutants** (`run_mutants.py`, `--first`): 4 key-address mutants (op/data half, an index bit, the high byte, bit 8
   ↔ 9), 3 table mutants (base entry, addr_param row, data_param xor), addr_param index slice, permute slice, 2
   `rearrange_key` mutants, opcode/data swap, 0x34 xor, key-0 bypass dropped, chip 0 / chip 3 bypass dropped, A/B
   swapped, merge bit positions swapped, FD1089A family flip / `0xc0` xor, FD1089B xor / swap condition, wrong
   latency (extra register), and three STAGES=2 pipeline-register mutants (op, bypass, din). Each caught at the first
   mismatch; the first-mismatch line per mutant is in the run output.

## Bench notes

- Verilator samples flops before freshly set inputs settle combinationally unless `eval()` runs between the input
  change and the clock edge; `clock_once()` does that (the first run showed 12 % "mismatches" that were this
  bench artefact, the RTL was right).
- The lockstep proves the module equals MAME's model for every (chip, key, op, word) and every address; it does not
  show MAME's model equals the real silicon (the model is MAME's, accepted as authoritative).

## Open

- Quartus 17 compile / fmax for STAGES=1 and STAGES=2 (owner).
- Not yet exercised on a real game's key.
