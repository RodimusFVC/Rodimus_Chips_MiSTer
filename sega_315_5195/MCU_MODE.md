# MCU mode: how the Golden Axe lockup was found and fixed

Date 2026-12-01. Confirmed on hardware (MiSTer, SegaSystem16 core) the same day.

**In one line:** after the i8751 has written to the 315-5195, the real chip **ignores every 68000 write to its
registers**. MAME's mapper doesn't have this behaviour, so MAME patches over it with a 68000 freeze. Our mapper was built
from MAME's, so it had neither the behaviour nor the freeze. Golden Axe hung about 6 s after power-on.

## 1. Symptom

Golden Axe (`goldnaxe`, `goldnaxe2`, System 16B with an i8751 MCU) booted and accepted coins, then hung at about 6 s
(frame ~375), whether or not it was coined. The other i8751 sets (altbeast, tturf, wb3, ...) were fine.

## 2. Why only this game: the protection

Golden Axe uses the i8751 and the mapper as protection: the MCU keeps moving where sprite RAM sits in the 68000's
address space.

| Who | What (owner's disassembly, `goldnaxe_mcu.dasm` / `goldnaxe_maincpu.dasm`) |
|---|---|
| i8751 VBLANK interrupt (0ACD) | reads the inputs (`P1 = FF`, then reads P1), transfers them to 68000 work RAM, and raises IRQ4 on the 68000 (register 04 = `0B`) |
| i8751 main loop (07AB-09E3) | about 14 transfers per pass. Every 256 passes (r4:r5 counter) it writes a new memory map (one of 8, table 0522, n = r4 & 7) and then publishes the new sprite base `(n+2)<<4` to work RAM `FFECC4` |
| 68000 IRQ4 (0404 -> 2F60) | reads `FFECC4` **once** (2F80) into A2, then copies the whole sprite list through A2. This takes about 3 ms |

Mapper transfer addresses are 68000 **word** addresses: the MCU's `7FF662` is the 68000's `FFECC4`.

**The race.** Timings are from a sim trace of frame 151, measured from the start of VBLANK:

| Time | Event |
|---|---|
| ~110 us | IRQ4; the 68000 reads the sprite base (still the old one) |
| 803 us | the 68000 starts copying sprites through the old base |
| 1332 us | the i8751 moves the sprite region: **the old base is now unmapped** |
| 1512 us | the i8751 publishes the new base to `FFECC4` (too late for this frame) |
| 3280 us | the copy ends |

From 1332 us to 3280 us, the 68000 writes sprite data to an address range that no longer has a region mapped. On the
315-5195, unmapped space **is the register space**. In our first run, 780 stray writes landed on the mapper's registers
in that one frame, rewrote the memory map, and killed the game.

No software handshake protects the copy: the 68000 never checks whether the base moved. So the real board must survive
those writes in hardware.

## 3. What MAME does

MAME's `segas16b.cpp` `spin_68k_w` freezes the 68000 for 2 ms after every i8751 P1 write. MAME's own comment calls it
"probably a hack" and asks whether "there's some way to steal the bus?". The freeze keeps the 68000 off the bus through
the whole move (79-2079 us), so by the time IRQ4 runs, the new base is already published. It works, but it is a guess at
a mechanism, and P1 is only the input read (`mov p1,#FF` / `mov a,p1`), which has no reason to stop a CPU.

## 4. Dead ends (each one cost a session; listed so nobody repeats them)

| Tried | Result |
|---|---|
| DTACK wait states per region (4 settings) | Still hangs at the same frame. No 68000 speed avoids the overlap, because the copy spans 0.8-3.3 ms |
| 2 ms 68000 hold (BR low after every P1 write, i.e. MAME's freeze moved into the board) | **Worked** (sim, then shipped as an interim fix). But nothing on the board is known to drive BR that way: the trigger was invented |
| Look for a long bus hold in other sources | jotego's s16b mapper (read to understand, no code taken) takes the bus per transfer only (~7 clocks), with no Golden Axe special case. Charles MacDonald's `s16b.txt` real-board notes have nothing on a hold either. Per-transfer bus steals cost the 68000 microseconds, so they can't close a millisecond-long race |

**Lesson:** the hold produced the right picture, but for the wrong reason. Two mechanisms that both fix the symptom are
not the same mechanism.

## 5. The answer: the die trace

Furrtek and Sean Gonsalves traced the real 315-5195 from a die shot (2022). Their schematic and notes are in the
SegaSystem16 core's `Useful Information/schematics/315-5195/`; the relevant pages are 9 MISC, 13 ADDRESS DECODING, 15 CS
AND INTERRUPTS and 17 R/W STATE MACHINE. What they show:

1. **No long bus hold exists.** BR is set by the transfer trigger and released once the chip owns the bus. BGACK is held
   only until the operation ends, unless register 06 D2 (continuous auto-increment) is set. Golden Axe writes register
   06 = `02` once, so it never uses continuous mode. That rules out the hold for good.
2. **MCU mode (page 13, cell K20).** The first write from the MCU port sets a flip-flop that stays set until reset.
   While it is set, **register writes from the 68000 are ignored**; only the MCU can change the registers. Reads still
   work.

That is exactly what the game needs. The stray writes from the stale-base copy hit the registers, the chip ignores
them, and the map stays as the MCU set it. Whatever part of the sprite copy went to the old base is lost for that one
frame (one frame in 256), which nobody can see.

Caveat: K20 sits in a corner of the die that the trace marks "broken area guesses". The trace notes describe the same
behaviour in words, and it fits the game exactly, but it is a reading of a damaged area.

## 6. The fix (`rtl/sega_315_5195.sv`)

```systemverilog
logic        mcu_mode = 1'b0;       // set by the first MCU port write, cleared by rst
logic        op_cpu;                // the op is a CPU register access (set in the op mux)

assign op_wr  = op_go && op_unit && op_we && !(op_cpu && mcu_mode);   // MCU mode: CPU writes ignored
assign op_dma = op_wr && (op_off == 5'h05) && (op_wd == 8'h01 || op_wd == 8'h02);

// in the state always_ff
if (rst)                                        mcu_mode <= 1'b0;
else if (op_go && !op_cpu && !op_p16 && op_we)  mcu_mode <= 1'b1;   // MCU port write
```

- An ignored write is still **acknowledged**: the 68000 gets its DTACK and carries on.
- Because `op_dma` is built from `op_wr`, a 68000 write to register 05 can't start a transfer in MCU mode either.
- Boards without an MCU never write the MCU port, so they never enter MCU mode and behave exactly as before.
- The board needs no help: the System 16B board ties the 68000's BR high again, and the 2 ms hold is gone.

## 7. Verification

| Check | Result |
|---|---|
| `make selftest` (reference = pure MAME) | 49 / 49 |
| `make quick` / `make full` (RTL against MAME + MCU mode, 64 runs) | 0 mismatches, 0 coverage holes |
| Mutants | 27 / 27 caught, including `no_mcu_mode` (gate removed) and `mcu_mode_never_set` |
| SegaSystem16 core, 420 frames | goldnaxe and goldnaxe2 run on. Ignored writes occur only in the map-move frames (goldnaxe frame 151: 780, frame 407: 8). wb3's event log is identical to the run without the fix |
| Long coin-and-play runs against MAME (5900 frames) | goldnaxe / goldnaxe2: all-black pictures 184 -> 7, longest frozen stretch 5490 -> 210 frames (MAME: 244). altbeast6 and tturfu are identical to before the fix |
| **Hardware** | **Built and works (owner, 2026-12-01)** |

How the bench models MCU mode: `verify/ref_board.h` adds the rule on top of MAME's mapper behind the `mcu_lock` switch.
The switch is on for the RTL bench and off for `ref_selftest`, which checks MAME itself.

## 8. Lessons for the next chip

- **A MAME hack marks missing hardware.** `spin_68k_w` was MAME telling us its model of the chip was incomplete.
  Copying the hack into the board would have hidden that.
- **Ask the silicon.** The disassembly proved the board had to survive the stray writes in hardware. The die trace said
  how. Neither guessing nor other emulators could.
- **A write the chip ignores is a behaviour too.** Lockstep benches against MAME only check what MAME does. Behaviours
  MAME lacks need their own model in the reference (here `mcu_lock`) and their own mutants.

## Credits

- Die trace and notes: Furrtek and Sean Gonsalves (2022).
- Real-board notes: Charles MacDonald, `s16b.txt`.
- Golden Axe disassembly and dumps: the owner.
