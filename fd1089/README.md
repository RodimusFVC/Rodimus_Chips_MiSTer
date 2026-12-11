# fd1089

## From the source header

```
 fd1089.sv — Sega / Hitachi FD1089A / FD1089B encrypted 68000, decrypt on read
 Copyright (C) 2026 Rodimus
 SPDX-License-Identifier: BSD-3-Clause
 Algorithm and tables from MAME src/mame/sega/fd1089.cpp / fd1089.h
 (license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Andreas Naive, Charles MacDonald)
 Tables between the GENERATED markers are written / checked by verify/gen_fd1089.py from fd1089.cpp.
```

Origin: own SystemVerilog port of MAME's FD1089A / FD1089B model (BSD-3-Clause, MAME's copyright holders credited in
`LICENSE`). Status: 🟡 sim-verified against MAME's own code, **not yet in Quartus / HW**. First user: the Sega System 16A core.

## What it is

The FD1089A / B is a 68000 with decryption built in. Word bits 15..10, 6 and 3 (8 bits, mask `0xfc48`) are encrypted; the
other 8 bits pass through. Opcode reads and data reads use different mappings, both chosen per address by an **8 KB
key** (`"maincpu:key"`): byte 0x0000-0x0FFF for opcodes, 0x1000-0x1FFF for data. A key byte of 0x00 means "don't
decrypt" (RAM-like areas). The A and B chips share the key; only the byte mapping differs.

MAME decrypts the whole maincpu ROM region once at start-up (`decrypt(0, romsize, ...)`, region base 0) into two
buffers (opcodes / data). Each word is decoded on its own from `{address, word, key byte, opcode flag}`: **no state,
no history** — that is exactly what makes it a plain decrypt-on-read stage.

## Files

| File | |
|---|---|
| `rtl/fd1089.sv` | the module (tables between `GENERATED` markers) |
| `verify/gen_fd1089.py` | `--write` fills the table blocks, `--check` re-parses `fd1089.cpp` and compares, `--check-ref` / `--write-ref` for the reference header |
| `verify/fd1089_ref.h` | MAME's `rearrange_key` / `decode` (A, B) / `decrypt_one` / `decrypt` and tables, extracted verbatim, with shims |
| `verify/ref_selftest.cpp` | reference vs hand-derived values |
| `verify/tb_top.sv`, `verify/tb_fd1089.cpp`, `verify/Makefile` | exhaustive Verilator lockstep |
| `verify/run_mutants.py` | 26 single-bug mutants |
| `REPORT.md`, `LICENSE` | |

`build/` (created by the Makefile) is scratch; `OUT=` moves it.

## Ports

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; the stage is clocked once per `clk` (no enable) |
| `chip` | in | 2 | 0 = not encrypted (pass-through), 1 = FD1089A, 2 = FD1089B, 3 = reserved (pass-through) |
| `op` | in | 1 | 1 = program-space access (FC[1:0] == 2'b10), selects the opcode mapping and the opcode half of the key |
| `a` | in | 23 | word address = CPU byte address bits [23:1] (see below) |
| `din` | in | 16 | encrypted word from the ROM store |
| `key_d` | in | 8 | key byte for `key_a`, returned by the caller's ROM port one clock after `key_a` |
| `key_a` | out | 13 | byte address into the 8 KB key region; **combinational** from `a` and `op` |
| `dout` | out | 16 | decrypted word (registered) |

Parameter `STAGES` = 1 (default) or 2: latency in clocks (see below).

## Contract for the caller

```
cycle t     : a, op on the ports        -> key_a = { ~op, a[22:15], a[8], a[4], a[2], a[0] }
              caller sends a to the ROM store and key_a (+ key base) to the key store
cycle t+1   : din = ROM word, key_d = key byte (both one clock after their address)
              op and chip still the same as in cycle t
cycle t+STAGES : dout valid (and stays, while the inputs are held)
```

- **Latency = `STAGES` clocks from `din`/`key_d`/`op`/`chip` to `dout`** (default 1, like `sega_decrypt`). `STAGES=2` adds a
  register after the 256-entry base table (cuts the longest path in two). Both are verified.
- **`op` and `chip` must be valid in the same clock as `din` / `key_d`**, not only when `a` was presented. The 68000
  holds FC and the address for the whole bus cycle, so with a one-clock ROM this holds naturally. If the core ever
  issues the next ROM read before consuming the previous word, delay `op` with the data.
- **Which address:** the **CPU byte address [23:1], relative to the start of MAME's `maincpu` region** — MAME decrypts
  the region from offset 0 and indexes the key by that offset. On System 16 the encrypted ROM is mapped at CPU address
  0, so `a = cpu_addr[23:1]` as is. Of those 23 bits only 12 matter (byte-address bits 1, 3, 5, 9 and 23..16); the key
  repeats inside any 64 KB window except bits 1/3/5/9 (hence "weak" in MAME's header). If a core maps the ROM
  elsewhere, subtract the base before `a`.
- **Only ROM reads** go through the chip. The caller routes RAM / I/O / palette etc. reads around it (the chip would
  happily "decrypt" them: key byte 0 is how the real part exempts areas, and that exemption lives in the key data,
  not in the module).
- **The key is not in the chip.** It is the game's 8 KB `key` region, kept in the core's shared ROM store; read
  `key_d` from `key_base + key_a`. A copy of the 8 KB in one M10K loaded at `ioctl` time is the simplest 1-clock
  key port.
- **FC rule (for the integrator):** drive `op = (FC[1:0] == 2'b10)`. MAME's generated 68000 core sends every
  program-space access (instruction fetches **and PC-relative data reads**, i.e. `(d16,PC)` / `(d8,PC,Xn)`) to the
  opcodes address space (`m68000gen.py` fc0/fc1 lines 1378-1379), so those use the opcode mapping too. FC = 2'b01
  (user/supervisor data) and interrupt acknowledge (FC = 3'b111) use the data mapping.
- Pass-through (`chip` = 0 or 3) and "key byte = 0" return `din` unchanged, with the same latency.

## Integration sketch

```systemverilog
wire [12:0] fd_key_a;
wire [15:0] fd_dout;
fd1089 u_fd1089 (
    .clk(clk), .chip(game_fd1089),            // 0 / 1 / 2 from the game table
    .op(cpu_fc[1:0] == 2'b10), .a(cpu_addr[23:1]),
    .din(rom_q), .key_d(key_q), .key_a(fd_key_a), .dout(fd_dout));
// key_q = key store[fd_key_a] (one clock); rom_q = ROM store word for cpu_addr (one clock)
// CPU data input = rom_cs ? fd_dout : (other sources)
```

## Quartus notes

Plain SystemVerilog, only functions with constant `case` tables (one 256 x 8, two 16 x 32) and a `generate if`.
No Quartus run yet; if `STAGES = 1` misses timing at the core's clock, use `STAGES = 2` (the caller then needs
the ROM data one clock later, i.e. the bus cycle's data-valid point moves by one fabric clock).

## License

BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
