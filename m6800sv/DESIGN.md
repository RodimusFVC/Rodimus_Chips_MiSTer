# m6800sv — microarchitecture (DRAFT 2026-12-02, before any RTL)

One synthesizable SystemVerilog core for the Motorola / Hitachi 6800 family, selected by the compile-time parameter
`MODEL` (MC6800, MC6802, MC6802NS, MC6808, MC6801, MC6801U4, MC6803, MC6803NR, MC68701, MC68701U4, HD6301V1,
HD6303R, HD63701V0, HD6301X0, HD6303X, HD63701X0, HD6301Y0, HD6303Y, HD63701Y0). Quartus 17.0, MiSTer Cyclone V,
timing closed at 96 MHz with the CPU speed set by one clock enable. Owner decisions and the model table:
`Claude/m680x_design_2026-12-02.md`. Checkpoint 1 = MC6800 / 6802 / 6808 (first user: Qix sound).

## 1. Block structure

```text
m6800sv                      top: MODEL -> localparams, phase generator, reset sync, generate-if per block
├── m6800sv_core             CPU: registers, ALU, sequencer, bus requests (no knowledge of on-chip peripherals)
│   ├── m6800sv_dec          opcode -> {sequence class, ALU op, register select}   (one table per ISA)
│   ├── m6800sv_seq          sequence-step ROM: {class, step} -> bus + datapath controls (one table per ISA)
│   └── m6800sv_alu          8 / 16-bit ALU, DAA, flags
├── m6800sv_ram              on-chip RAM (6802 128 B with standby / RE; 6801 128 / 192 / 256 B with RAME)  [EN_RAM]
└── m6800sv_mcu              6801 / 6301 on-chip block: register file 00-1F (X / Y: 00-27), mode latch, address
    ├── m6800sv_ports        decode (internal vs external), ports P1-P7 + DDRs, P3 strobes / handshake
    ├── m6800sv_timer        16-bit FRC / OCR / ICR (+ U4 / X / Y extras), timer 2 (X / Y)          [EN_TIMER*]
    └── m6800sv_sci          SCI (+ X / Y clocked sync)                                              [EN_SCI]
```

Rules for every configuration:

- **The core only issues bus cycles.** On-chip registers / RAM / ROM are answered by the top's address decode in the
  same cycle; the core does not know whether a cycle went off-chip (`x_cs`). This keeps one CPU for every MODEL.
- **`MODEL` folds away everything a member doesn't have** (`generate if` on derived localparams); the `EN_*` gates can
  only clear a localparam. Unknown `MODEL` = elaboration error (instantiate an undefined module, as m68ksv does).
- **Each ISA's tables are generated** (`rtl/gen/`, Python, output committed as `.sv`, no `include`, no runtime file
  reads): the step ROM is generated from the transcribed datasheet cycle tables
  (`verify/datasheet/mc6800_cycles.txt`, `mc6801_cycles.txt`, Hitachi table to come), so every bus cycle the CPU makes
  is a datasheet row by construction. The MAME lockstep (`verify/`) is the independent check of behaviour, cycle
  counts and transcription mistakes.

## 2. Clocking and the bus cycle

Inputs `clk`, `cen4`: four enables per E cycle (6801 / 6301 / 6802: the crystal rate; 6800 / 6808: 4 x phi2).
The top counts `cen4` into phase `ph` 0..3: **ph0 = start of the bus cycle (E low)**, ph2 = E rises, ph3 = last
quarter. Outputs `e` / `q` are registered from `ph` (q = the 6809-style quadrature, provided for boards that want it).

| ph | Bus | Core |
|---|---|---|
| 0 | address, R/W, VMA, `x_cs`, write data driven (registered) for the new cycle | step ROM output for this cycle is the control word |
| 1 | — | — |
| 2 | E rises | — |
| 3→0 | **data in sampled** (the enable that ends the cycle = E fall) | datapath update of the finished step, next step / class selected |

Every register-to-register path is one `clk`; `cen4` may come back to back or with gaps (tested with random gaps).
**MR (memory ready, 6802 / 6301X / Y) and HALT freeze the phase generator** (MR: E held high, ph stays 2 while
`mr = 0`; whole cycles only), so no sequence step ever polls a pin.

## 3. Sequencer

Each datasheet table group (e.g. "IDX | STA | 6 cycles") is a **sequence class**. The decoder maps an opcode to its
class; the step ROM holds, per {class, step}: address source (PC, PC+1, FFFF, SP / SP±n, X, EA / EA+1, X + offset
without carry, vector, …), R/W, VMA, which internal latch takes the data (opcode, EA high / low, operand high / low,
stack pop target), the write-data source, an ALU strobe and `last`. Interrupt / reset / WAI-exit / trap / SLP entry
are classes of their own. The ALU executes on the step the datasheet shows the result being needed (RMW: between the
read and the write; 16-bit ops: on the FFFF dead cycle where the 6801 has one).

I-bit timing follows Figure 10 of the 6800 datasheet (ITMP): CLI's clear takes effect one instruction late; SEI and
TAP force I = 1 for their own boundary's interrupt check (TAP whatever A's I bit is); RTI's pulled I is checked at
RTI's own boundary.

## 4. Open before RTL

- 6800 interrupt-entry cycle 2 (unlabeled in Figure 9) and the 6801 / 6301 interrupt, reset and WAI-exit sequences:
  from the MAME reference bus log + the 6801 RM chapters.
- Hitachi HD6301 cycle-by-cycle table (handbook) and the X / Y peripherals.
- Area target: below jt680x (≈ 1.0 k ALM + 16 M10K microcode per instance), measured per MODEL.

## 5. Quartus 17.0 rules

As m68ksv `DESIGN.md` §10 (no genvar loops, no assignment patterns, no size casts, no expression bit-selects, no
`inside`, declare before use, ROMs as initialised synchronous arrays or generated `case` logic, plain `+` / `-`).
