# namco_c123

## From the source header

```
 namco_c123.sv - Namco C123 tilemap generator: 4 scrolling + 2 fixed layers of 8x8 tiles, rendered ahead of the beam
 Based on MAME src/mame/namco/namco_c123tmap.cpp (David Haywood, Phil Stroffolino), namcos1_v.cpp (Ernesto Corvi),
 src/emu/tilemap.cpp (Aaron Giles); BSD-3-Clause
 Registers (8-bit form): scroll X / Y of layers 0-3, per-layer priority / off / palette bank.
 Lines rendered NL - 1 ahead of the beam (frame starts NL lines before the first visible line) into NL line buffers
 (8 banks); per tile: 2 VRAM bytes, the tile's 8-byte mask from a per-column cache, the character row from ROM.
```

## Files

| File | md5 |
|---|---|
| `rtl/namco_c123.sv` | befb39b5 |

Own design 2026-12-02. Parameters: `NL` line buffers (default 4), `QD` tile records in flight (default 16).

## Interface

Pool types `namco_c123_i_t` / `namco_c123_o_t` (master `chip_pool_pkg`, 2026-12-02): 8-bit register bus, half3,
flip, crt_flip (CRT Flip: the output mirrored in place, latched at the frame start; 2026-12-03), xoffs / yoffs, raster hc / vc / ce_pix, VRAM byte port (1-clock read), ROM port (tile word / row / mask-or-char
request with grant, in-order answers of any latency; the board maps the tile word to an address), pixel out
(opaque / priority / pen = bank x 256 + pixel) two clocks after a visible ce_pix. Memory: 8 line-buffer banks + a
256 x 81 mask cache (11 M10K at NL 4). MAME users: namcos1 (8-bit form), namcos2 / namcofl / namconb1 (16-bit
register form: not implemented).

## Verification (`verify/`, see STATUS.md)

Bench reference = the C123 draw as namco_c123tmap.cpp + tilemap.cpp define it (layer order, scroll / dx / dx_flipped /
visible-extent arithmetic, mask rule), compared per pixel. In the NamcoSystem1 core: pacmania attract, 15 frames, every
pixel identical to MAME's own frames with sprites hidden.

## Fleet copies

- Identical: NamcoSystem1
- Different: -

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
