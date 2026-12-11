# sega68k_decrypt

## From the source header

```
 sega68k_decrypt.sv - one decrypt stage for Sega's encrypted 68000s: FD1089A / FD1089B / FD1094
 Copyright (C) 2026 Rodimus
 SPDX-License-Identifier: BSD-3-Clause
 A wrapper around the chips repo's fd1089 and fd1094 modules (both instanced here, not copied).
```

Origin: own design 2026-11-26 (wrapper only; the decryption is `fd1089` / `fd1094` of this repo). Status: 🟡
sim-verified (equivalence against both chips instanced directly), **not yet in Quartus / HW**. First user: Sega System
16A. Meant for every Sega 68000 core with these chips: System 16A / 16B / 18, X-Board, Out Run, Hang-On, System 24.

## What it is

One interface, one key port and **one fixed latency** for the three Sega encrypted 68000s, so a core instances one stage
and picks the chip per set:

| `chip` | Chip | Module |
|---|---|---|
| 0 | not encrypted (pass-through) | — |
| 1 | FD1089A | `fd1089` |
| 2 | FD1089B | `fd1089` |
| 3 | FD1094 | `fd1094` |

## Files

| File | |
|---|---|
| `rtl/sega68k_decrypt.sv` | the wrapper |
| `verify/tb_top.sv`, `verify/tb_sega68k_decrypt.cpp`, `verify/Makefile` | Verilator equivalence: wrapper vs the chips instanced directly |
| `verify/run_mutants.py` | 14 single-bug copies of the wrapper (27 builds over the two latencies) |
| `REPORT.md`, `LICENSE` | |

A core lists **four** files: `fd1089/fd1089.sv`, `fd1094/fd1094_mask.sv`, `fd1094/fd1094.sv` and
`sega68k_decrypt/sega68k_decrypt.sv` (each chip folder byte-identical in `rtl/rodimus/<chip>/`, with its LICENSE).

## Ports

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock, no enable (every chip runs every clock) |
| `chip` | in | 2 | 0 none, 1 FD1089A, 2 FD1089B, 3 FD1094; may change on any clock (each access keeps its own) |
| `op` | in | 1 | 1 = program-space access (`FC[1:0] == 2'b10`) |
| `a` | in | 23 | word address = CPU byte address [23:1], relative to the encrypted ROM's start |
| `din` | in | 16 | encrypted word from the ROM store |
| `key_a` | out | 13 | byte address into the game's 8 KB key region (`maincpu:key`); **combinational** |
| `key_d` | in | 8 | key byte of the previous clock's `key_a` (the caller's ROM port, one clock of latency) |
| `dout` | out | 16 | decrypted word, `LATENCY` clocks after the access, for every `chip` value |
| `ready` | out | 1 | 1 once key[0..3] are fetched after `ev_reset` (rises 6 clocks after the last reset clock) |
| `ev_reset` | in | 1 | CPU reset and power-up reset (pulse or level; give it once after power-up) |
| `ev_iack` / `ev_rte` / `ev_cmp` | in | 1 | FD1094 events, one-clock strobes (interrupt acknowledge / RTE executed / `CMPI.L #imm,Dn` executed) |
| `cmp_reg` / `cmp_imm` | in | 3 / 32 | the CMPI.L register and immediate, valid with `ev_cmp` |
| `fd1094_state` / `fd1094_irq` | out | 8 / 1 | the FD1094's `state()` and IRQ mode (debug) |

Parameter `EXTRA_STAGE` = 0 (default, `LATENCY` 2) or 1 (`LATENCY` 3: FD1094 `EXTRA_STAGE` 1 and FD1089 `STAGES` 2,
a register inside each chip's decode).

## Contract for the caller

```
clock n           : chip, op, a, din presented (the access); key_a = f(a, op), or the FD1094's key fetch
clock n+1         : key_d = the key byte for key_a of clock n; op still the value of clock n
clock n+LATENCY   : dout = the access's decrypted word (chip 0: din)
```

- **One latency for every chip value.** FD1094 runs on its own timing (access in clock n, key byte in n+1). The FD1089
  expects the ROM word in the key byte's clock, so the wrapper registers `din` and `chip` once for it and runs it with
  `STAGES = 1 + EXTRA_STAGE`; its path is then exactly `LATENCY` clocks too. The output select follows each access's
  `chip` down a `LATENCY`-deep pipeline.
- **Hold `op` for one clock after the access.** The FD1089 uses `op` both for the key address (clock n) and for the
  decode (clock n+1): its own contract. The 68000 holds FC for the whole bus cycle, so a board meets it by presenting
  the bus cycle's `op` while the cycle lasts. (The bench skips FD1089 accesses that break it and counts them.)
- **No access while `ready` = 0, for every chip value.** After each `ev_reset` the FD1094 fetches key[0..3] over the one
  key port (5 clocks); the port belongs to that fetch, whatever `chip` says. So switching a set from FD1089 to FD1094
  needs no extra reset: key[0..3] are always loaded from the current key region.
- **What goes through it:** every read of the encrypted ROM. FD1089 decrypts opcode and data reads (two mappings), the
  FD1094 decrypts program-space reads only and passes data reads through (MAME: data reads see the encrypted word).
  RAM / I/O reads bypass the stage (the caller's routing).
- **Key:** the game's 8 KB `maincpu:key` region in the core's shared ROM store; `key_d` = store[`key_base + key_a`] one
  clock later (an M10K loaded at download time is the simplest).
- **Events:** see `fd1094/README.md` (priority, timing: an event acts on the access of the next clock). `vector_fetch`
  is tied to 1 inside (as `fd1094/README.md` "Vector flag" asks). FD1089 / pass-through accesses ignore the events; the
  FD1094 state machine keeps running whatever `chip` is.

## Integration sketch

```systemverilog
sega68k_decrypt u_dec (
    .clk(clk), .chip(game_dec_mode), .op(cpu_fc[1:0] == 2'b10), .a(cpu_addr[23:1]), .din(rom_q),
    .key_a(key_a), .key_d(key_q), .dout(dec_q), .ready(dec_ready),
    .ev_reset(cpu_reset), .ev_iack(iack_start), .ev_rte(1'b0), .ev_cmp(1'b0), .cmp_reg(3'd0), .cmp_imm(32'd0),
    .fd1094_state(), .fd1094_irq());
// key_q = key store[key_a] (one clock); the CPU takes dec_q LATENCY clocks after presenting rom_q
```

## Verification

`make -C verify lint run0 run1 mutants` (build output in `/Work/Projects/verilator_local_files/sega68k_decrypt`,
`OUT=` overrides). Result (`REPORT.md`): 96,000,000 clocks per latency, 83.56 M outputs compared, 0 mismatches at both
latencies; 27 / 27 mutant builds caught; lint clean on Verilator 4.204. Quartus not run.

## Fleet copies

- Arcade-Sega16a (pool slot `sega68k_decrypt_0`, plain dispatcher signals; no master pool type yet).

## License

BSD-3-Clause (our own wrapper; fd1089 / fd1094 carry their own MAME-derived BSD-3-Clause LICENSE). See `LICENSE`.
