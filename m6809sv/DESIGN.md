# m6809sv — microarchitecture (2026-12-02)

One synthesizable SystemVerilog core for the MC6809 / MC6809E, HD6309 / HD6309E (emulation + native mode) and the
Konami KONAMI-1, selected by `MODEL`. Same ground rules as m6800sv (`../m6800sv/DESIGN.md`): one `clk`, `cen4` (four
enables per E cycle), registered bus outputs valid for the whole E cycle, data sampled at E fall, `MODEL` derives
everything, `EN_*` gates only switch blocks off, generated tables committed as `.sv`, Verilator 4.204 lint-clean,
Quartus 17.0 rules. Owner decisions: `Claude/m680x_design_2026-12-02.md` (§3: models, gates, pool type).
First user: Qix main + data CPUs (MC6809E), replacing `mc6809is`.

## 1. Sequencer from the datasheet flowchart

The MC6809 datasheet gives the bus as a flowchart (Figure 18, `verify/datasheet/mc6809_cycles.txt`), not a table:
an instruction = fetch (+ $10 / $11 prefix, repeatable) + an addressing segment (relative / inherent / immediate /
direct / extended / one of 11 indexed forms + optional indirect) + an operation segment (sheet 5). The step ROM is
built from those segments:

- `rtl/gen/expand_6809.py` turns the segment file + MAME's opcode table (`verify/cycles_6809.csv`, mnemonic / mode per
  page and opcode) into one row list per (page, opcode, indexed form), in the m6800sv row format
  (`group | mnemonics | cycles | cycle# | VMA | address | R/W | data`), so the m6800sv tools (`check_tables.py`,
  `gen_steps.py`-style ROM generation, `gen_bus_expect.py`-style bench tables) apply unchanged.
- The indexed forms are a sub-sequence selected by the postbyte (sheet 4) and shared by every indexed instruction:
  the sequencer runs `IDX_<form>` (+ `INDIRECT`) and then returns to the instruction's operation segment.
- Dead cycles drive $FFFF with R/W = 1, BS = 0 (datasheet: "VMA is an indication of FFFF on the address bus"); MAME
  shows the next byte on some of them (checklist 9 in `Claude/m680x_2026-12-02.md`): the datasheet wins, the bench
  records MAME's address as a known difference.  Settled 2026-12-02 by `verify/dscmp/` (README there): K1-K6 are MAME
  differences from both charts; the two steps where Motorola and Hitachi differ are chosen by MODEL (MC6809 / 6809E /
  KONAMI1 = Motorola, HD6309 = Hitachi; `expand_6809.py` style).

## 2. Bus / pins

MC6809: E and Q generated from `cen4` (internal oscillator ÷ 4 equivalent), MRDY stretches E, DMA/BREQ.
MC6809E: E / Q come from the board, as on the real part (`e_in` / `q_in`, core `EXT_EQ`): each edge names its phase
(Q rise 0, E rise 1, Q fall 2, E fall 3), the internal reset ends at the first E fall after the pin goes high. (Owner
decision 2 first had `cen4` here too; amended 2026-12-02: boards own the E / Q phase -- pause, sub-CPU resets, CPUs
interleaved on shared RAM -- which a counted `cen4` cannot follow.) LIC, AVMA, BUSY, BA, BS as in the
datasheet. KONAMI1: opcode bytes (the fetch cycle after LIC, and the byte after a $10 / $11 prefix) XOR-decrypted
inside the chip by A3 / A1 (MAME `konami1`), `EN_DECRYPT` = 0 turns it into a plain 6809E.

## 3. Reset / interrupts

From Figures 6, 8, 9, 10 (in the segment file): RESET = FFFE x3 after release, vector FFFE / FFFF, VMA, first fetch;
note 1 (date codes 7F / 5A one cycle sooner) is not modelled. NMI edge-latched, FIRQ / IRQ levels sampled at Q fall,
one cycle of synchronisation, NMI ignored until the first LDS.

## 4. As built (2026-12-02)

- The sequencer is hand-written with one state per flowchart segment (`ST_DIR`, `ST_IDXF`, `ST_IND`, `ST_OP`, `ST_PUSH`,
  ...), a step counter `k`, and a combinational block that gives every (state, k) its address source, R/W, dead / BS /
  BUSY / last flags and the next state; the datapath acts at E fall. The segment *content* is checked, not generated:
  the lockstep bench compares every cycle with the C++ port of `expand_6809.py` and every real access with MAME.
- PSH / PUL, interrupt stacking, JSR / BSR pushes share one push loop (mask b7 PC .. b0 CC) and one pull loop.
- TFR / EXG / MUL execute in their first dead cycle, so no instruction changes I / F in its last cycle (the boundary
  check uses this cycle's CC).
- AVMA comes from the next-state logic, which never depends on the byte being read (every first cycle after a fetch,
  a post byte or a prefix is a valid access); SYNC / HALT are not predicted (Figures 7 / 16).
- DMA / BREQ is an overlay that freezes the sequencer (internal clocks stop); MRDY freezes ph3.
- `HITACHI_BUS` (HD6309 chart: BSR "DC @ Sub" = `$FFFF`) and `KONAMI` (opcode decryption) are core parameters.

## 5. Open

- HD6309 native-mode cycle counts: Burke / Simpson / Atkinson tables vs MAME `hd6309`; Hitachi chart for emulation mode.
- Status and numbers: `STATUS.md`.
