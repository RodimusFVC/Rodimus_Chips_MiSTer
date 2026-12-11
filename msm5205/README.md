# msm5205

OKI MSM5205 ADPCM speech synthesizer: 4-bit ADPCM decoder (49-step table, `floor(16 x 1.1^step)`), 12-bit signal
clamped to -2048..2047, 10-bit DAC output (low 2 bits cleared). RTL port of MAME `sound/msm5205.cpp`
(BSD-3-Clause, Aaron Giles), integer arithmetic as MAME.

## Ports

| Port | Dir | |
|---|---|---|
| `clk` | in | fabric clock |
| `step` | in | one-clk strobe = MAME's `update_adpcm` (the VCK edge); the board makes it from its own prescaler / VCK |
| `rst` | in | the RESET pin, sampled only at `step` (MAME checks `m_reset` in `update_adpcm`): signal and step index clear |
| `data[3:0]` | in | the ADPCM nibble; must be valid before `step` (the board latches it, as MAME's `vck_legacy_cb` does) |
| `signal` | out | signed 12-bit, `{sig[11:2], 2'b00}` (10-bit DAC) |

Pool type (master `chip_pool_pkg`): `msm5205_i_t` / `msm5205_o_t`.

## Not modelled (MAME checked)
- 3-bit mode (`m_bitwidth != 4`: MAME `(data & 7) << 1`, itself marked unknown): the board shifts the data.
- VCK / S1-S2 prescaler: the board supplies `step`.
- MSM6585 (12-bit DAC, same core): would need a `DAC_BITS` parameter.

## Files

| File | md5 |
|---|---|
| `rtl/msm5205.sv` | 647d2879 |

Promoted 2026-11-30 from `Arcade-Irem1_MiSTer` (`rtl/sound/msm5205.sv`), byte-identical. The fleet otherwise uses
jotego's `jt5205`; this model is kept because it restored Moon Patrol's "thonk" that was inaudible with `jt5205`
(HW-confirmed in Irem1, 2026-10-25; mechanism unconfirmed). Audit of this file vs the Universal copy (comments-only
difference, every behaviour checked against MAME): `Claude/unify/msm5205.md`.

## Fleet copies

- Identical: Irem1 (`rtl/rodimus/msm5205/`)
- Different: -

## License

BSD-3-Clause (MAME-derived). See `LICENSE`.
