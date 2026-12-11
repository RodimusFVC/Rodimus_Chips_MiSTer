# namco_cus4xtmap

## From the source header

```
 namco_cus4xtmap.sv - Namco CUS42 + CUS43 tilemap pair: 2 scrolling layers of 8x8 tiles, rendered ahead of the beam
 Based on MAME src/mame/namco/namco_cus4xtmap.cpp (Manuel Abadia, Nicola Salmoria), namcos86_v.cpp (Nicola Salmoria),
 src/emu/tilemap.cpp (Aaron Giles); BSD-3-Clause
 Registers (write only): per layer X scroll high (bits 11-9 = priority) / low, Y scroll.
 Lines rendered NL - 1 ahead of the beam into NL line buffers per layer (8 banks); per tile: 2 VRAM bytes, then the
 pen row from ROM (in-order answers of any latency).
```

## Files

| File | md5 |
|---|---|
| `rtl/namco_cus4xtmap.sv` | 482d2079 |

Own design 2026-12-03. Parameters: `NL` line buffers per layer (default 4), `QD` tile records in flight (default 16).

## Interface

Pool types `namco_cus4xtmap_i_t` / `namco_cus4xtmap_o_t` (master `chip_pool_pkg`, 2026-12-03): write-only register
bus (cs, addr[2:0], din), flip, crt_flip (CRT Flip, latched at the frame start), sx_n / sx_f / sy_n / sy_f (map X / Y at
visible pixel 0 / line 0 before the scroll, normal / flipped, from the board's MAME `set_offset` numbers: namcos86
tilegen 0 = 20 / 20 / 25 / 25, tilegen 1 = 21 / 21 / 25 / 25, baraduke = 26 / 23 / 25 / 25), xoffs / yoffs (raster of
visible pixel 0), raster hc / vc / ce_pix, VRAM byte port (13-bit address, 1-clock read), ROM port (layer / 10-bit code /
row request with grant, in-order answers = 8 pens of 3 bits; the board maps the code (PROM banks, tile bank) and decodes
its ROM format), per-layer pixel out {rendered, priority, colour, pen} two clocks after a visible ce_pix (pen 7 included:
the board does transparency, Baraduke's opaque back layer and the layer order across chips). Memory: 2 x 8 line-buffer
banks. MAME users: namcos86 (2 pairs), baraduke (1 pair).

## Verification (`verify/`, see STATUS.md)

Bench reference = the draw as namco_cus4xtmap.cpp + tilemap.cpp define it, with the raw `set_offset` numbers of the three
boards (the RTL gets the derived sx / sy values), compared per layer and pixel.

## Fleet copies

- Identical: -
- Different: -

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
