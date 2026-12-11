# fd1094

## From the source header

```
 fd1094.sv -- Hitachi FD1094 (encrypted 68000) decryption, decrypt-on-read, plus the chip's state machine.
 Port of MAME src/mame/sega/fd1094.cpp (license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Andreas Naive,
 Charles MacDonald), md5 410ca83a...: decrypt_one(), change_state(), state(), device_reset(), the three callbacks.
 A clocked stage between the core's ROM store and the 68000's data input. Only words fetched from PROGRAM space
 (FC[1:0] == 2'b10) are decrypted; data reads are not. The 8 KB key is NOT in the module: it is a region of the core's
 shared ROM store read through key_addr / key_data (1 clock of latency). After every ev_reset the module fetches
 key[0..3] itself over the same port (5 clocks).
 LATENCY = 2 clocks (EXTRA_STAGE = 0) or 3 (EXTRA_STAGE = 1), the same for every access.
```

The FD1094 is a 68000 with decryption built in. MAME models it as a table of decrypted opcodes per state; this module is
the same function as logic: `decrypt_one(address, word, key byte, state, vector_fetch)` (a handful of conditional bit
swaps / XORs controlled by the key, then the replacement of ~390 (or ~2,560) PC-relative-looking opcodes by `FFFF`),
plus the chip's state (8-bit `state`, `irqmode`) and the four events that change it. First user: Sega System 16A / 16B
(planned). The CPU stays our `m68ksv`, unchanged.

## Interface

`fd1094 #(EXTRA_STAGE)(clk, ev_reset, ev_iack, ev_rte, ev_cmp, cmp_reg[2:0], cmp_imm[31:0], enable, addr[22:0], din[15:0],
opcode, vector_fetch, key_addr[12:0], key_data[7:0], dout[15:0], ready, state_o[7:0], irq_o)`. One clock domain, no clock
enable (the stage may be clocked every `clk`; all events and accesses are per `clk`). Plus `fd1094_mask` (generated
sub-module, the PC-relative opcode sets).

| Port | Dir | Meaning |
|---|---|---|
| `clk` | in | clock |
| `ev_reset` | in | CPU reset (MAME `device_reset`: state 0, IRQ mode off) **and** the power-up reset. Pulse or level; it restarts the key fetch. Must be given once after power-up |
| `ev_iack` | in | interrupt acknowledge cycle seen (FC = 111) -> IRQ mode on (MAME `irq_callback`) |
| `ev_rte` | in | RTE executed -> IRQ mode off (MAME `rte_callback`) |
| `ev_cmp` | in | `CMPI.L #imm, Dn` executed (MAME `cmp_callback`); `cmp_reg` / `cmp_imm` valid in the same clock |
| `cmp_reg[2:0]` | in | `n` of Dn; only D0 does anything |
| `cmp_imm[31:0]` | in | the 32-bit immediate; acts only if `cmp_reg == 0` and `cmp_imm[15:0] == 16'hFFFF`; then `change_state(cmp_imm[31:16])` (bits 25:24 = action, 23:16 = state; bits above 25 ignored, as MAME's `& 0x300` / `& 0xff`) |
| `enable` | in | 0 = pass-through (game not FD1094): `dout = din`. One bitstream serves every game |
| `addr[22:0]` | in | word address = byte address bits [23:1] of the access |
| `din[15:0]` | in | encrypted word from the ROM store |
| `opcode` | in | 1 = program-space access (`FC[1:0] == 2'b10`, MAME's AS_OPCODES routing); 0 = data access, passes through undecrypted |
| `vector_fetch` | in | MAME's `vector_fetch`; **tie to `1'b1`** (see "vector flag") |
| `key_addr[12:0]` | out | key ROM byte address (key region offset), combinational from `addr` in the access cycle (during the key fetch after reset: 0..4) |
| `key_data[7:0]` | in | key byte of the **previous** clock's `key_addr` (ROM read port, one clock of latency) |
| `dout[15:0]` | out | decrypted word, registered, `LATENCY` clocks after the access |
| `ready` | out | 1 once key[0..3] are loaded; accesses presented while 0 are not valid |
| `state_o[7:0]` | out | MAME `state()` = `irqmode ? key[0] : state` (the state in force this clock) |
| `irq_o` | out | MAME `m_irqmode` |

Parameter `EXTRA_STAGE`: 0 = LATENCY 2; 1 = LATENCY 3 (a register before the three fix-ups and the FFFF masking: shorter
critical path, same function). Both are lockstep-verified. **Quartus timing / ALMs are not measured** (no Quartus run was
allowed here): the owner picks the parameter after a compile.

## Timing and caller contract

```
cycle n   : addr / din / opcode / vector_fetch / enable presented; key_addr = f(addr) (combinational)
            the state used = the state held in cycle n
cycle n+1 : key_data = key byte of cycle n's key_addr; decryption evaluated, registered at the end of the cycle
cycle n+2 : dout  (EXTRA_STAGE = 1: n+3)
```

- **Every** access has the same latency (decrypted, data, `enable = 0`): `dout` is a function of the inputs LATENCY clocks
  earlier. There is no valid / handshake: the caller delays its own "data valid" by the same amount.
- **Key timing.** The caller's key ROM port must return `key_data` the clock after `key_addr`. Per decrypted access that is
  one extra ROM byte read (the key byte at `key_addr`) next to the word read: the core's ROM store needs a second read
  slot, or the key region (8 KB) kept in an M10K loaded from the same download (then `key_data` is the BRAM output).
  `key_addr` is an offset into the 8 KB key region; the caller adds the region base.
- **Global key bytes (key[0..3])** are fetched by the chip: after `ev_reset` goes low (last reset clock R) it presents
  `key_addr` 0, 1, 2, 3 on R+1 .. R+4 and captures the returned bytes; `ready` rises in clock R+6. While `ready` = 0 `key_addr`
  belongs to the loader, so **no access may be presented before `ready`** (the CPU is in reset / holding its first
  fetch; in System 16 the reset lasts far longer). The key region must be valid in the ROM store when reset ends.
- **Events** are one-clock strobes, each takes effect for the access presented in the **next** clock (the access in the
  same clock still uses the old state). MAME sequences them the same way (the cache is switched in the callback, words
  already prefetched stay decrypted under the old state). Priority if several are given in one clock (they cannot
  coincide on a real CPU): `ev_reset` > a hitting `ev_cmp` > `ev_iack` > `ev_rte`. An `ev_cmp` that does not hit (not
  D0, low word != FFFF) is no event and shadows nothing.
- **What goes through the chip:** only program-space accesses of an FD1094 game: `opcode = (FC[1:0] == 2'b10)` (this includes
  the extension / immediate words of an instruction and the reset vectors at 000000-000006 - all fetched with FC =
  program; MAME decrypts the whole program region of the ROM, nothing else). **What bypasses it:** data reads (FC =
  user / supervisor data), IACK cycles, anything outside the encrypted ROM region (RAM, I/O), and the key region itself.
  With `enable = 0` everything passes. MAME's FD1094 decrypts opcodes only ("words fetched from data space are not
  affected", `fd1094.cpp` header), so a data read of ROM sees the **encrypted** word.
- **IRQ mode.** While `irq_o` = 1 the state in force is `key[0]` (the key byte at offset 0), not the 8-bit state; the 8-bit
  state is kept and returns after `RTE` / `CMPI.L #$03xxFFFF,D0` / `#$01xxFFFF`.

### Vector flag

MAME's `decrypt_one` takes `vector_fetch`, but its only caller (`decrypt()`, the cache fill, `fd1094.cpp:889`) passes
`byte address < 8`, i.e. **word address 0..3**, for every word - there is no run-time distinction between the reset
vector fetch and a later opcode fetch from 000000-000006. Inside `decrypt_one` the flag changes nothing unless the word
address is <= 3 (all three tests are `address <= n`). So the caller does **not** need to detect vector fetches: tie
`vector_fetch = 1'b1` and the module equals MAME's. (The comment in MAME - the real CPU treats the reset vector fetch
differently from an opcode fetch from 0..6 - is not modelled by MAME; the port exists so a later refinement needs no
interface change.)

## Files

| File | md5 |
|---|---|
| `rtl/fd1094.sv` | 24804e61 |
| `rtl/fd1094_mask.sv` (GENERATED by `verify/gen_mask.py`) | e9b839f9 |
| `verify/fd1094_ref.h` (GENERATED by `verify/mk_ref.py`, MAME's code extracted verbatim) | ab008abb |
| `verify/ref_selftest.cpp`, `tb_fd1094.cpp`, `run_mutants.py`, `cov_report.py`, `dump_mask.cpp`, `gen_mask.py`, `mk_ref.py`, `Makefile` | |

Written 2026-11-26 (new; our own port of the MAME device).

## Verification

`verify/` follows the via6522 layout: `fd1094_ref.h` (MAME's `s_masked_opcodes`, constructor table build, `change_state`,
`decrypt_one`, callbacks - extracted line for line by `mk_ref.py`, anchored on MAME's text), `ref_selftest.cpp` (99
hand-derived checks), `tb_fd1094.cpp` (Verilator lockstep, forks one process per job), `run_mutants.py` (37 single-bug
controls), `cov_report.py` (gcov branch coverage of the reference). Status (`REPORT.md`): 680,916,760 outputs compared and
25,545,294 events, 0 mismatches (both `EXTRA_STAGE`); 37 / 37 mutants; decrypt_one 113 / 113 lines, 120 / 120 branches;
lint clean on Verilator 4.204. Quartus not run (area / fmax unmeasured).

`make -C verify selftest lint build run` (build output in `/Work/Projects/verilator_local_files/fd1094`, `OUT=`
overrides; `X=1` = `EXTRA_STAGE` 1; `make cov` + `python3 -B -I cov_report.py <OUT>/cov`).

## Fleet copies

- None yet. First user: Sega System 16A (planned); 16B uses it on most games. The event sources are the open question: see
  `REPORT.md` "Where the four events come from".

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
