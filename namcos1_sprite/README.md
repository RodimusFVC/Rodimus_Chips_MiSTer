# namcos1_sprite

## From the source header

```
 namcos1_sprite.sv - Namco System 1 sprite generator: 127 sprites of 4 / 8 / 16 / 32 pixels (4 bpp), shadow sprites,
 priority against the tile layers, drawn one line ahead of the beam
 Based on MAME src/mame/namco/namcos1_sprite.cpp (Manuel Abadia, Nicola Salmoria, Ernesto Corvi, BSD-3-Clause),
 src/mame/namco/namcos1_v.cpp (Ernesto Corvi, BSD-3-Clause), src/emu/drawgfx.cpp (Nicola Salmoria, Aaron Giles,
 BSD-3-Clause)
```

## Files

| File | md5 |
|---|---|
| `rtl/namcos1_sprite.sv` | b6e19162 |

Own design 2026-12-02. Parameter `QD` = ROM rows in flight (default 16).

## Interface

Pool types `namcos1_sprite_i_t` / `namcos1_sprite_o_t` (master `chip_pool_pkg`, 2026-12-02): sprite RAM port B
(list reads + the VBLANK copy of bytes 4-9 to 10-15), snoop of the CPU's sprite-RAM writes (copy request 0x7F2, flip
0x7F6), crt_flip (CRT Flip: output mirrored in place, latched at line 0; the tile pixel given must be mirrored too;
2026-12-03), vblank, raster, ROM row port (element / line / half, in-order answers of any latency; the board applies its
bank rule and maps the address), and a resolved pixel out: `pix_sel` tile / sprite pen / shadowed tile, given the tile
pixel's opaque flag and priority in the same clock. Memory: 8 line-buffer banks (128 x 19) + a 16-row queue.
MAME users: namcos1, namcos86, baraduke (the bank / priority / shadow rules of the other two are board-side or not
used; only the System 1 board has run it).

## Order and priority (from drawgfx's priority ops)

Entries are drawn 126 down to 0 and every sprite pixel closes its position to later sprite pixels (mask | 1 << 31),
so the highest-numbered sprite is in front; a shadow pixel closes only to later shadows. Per pixel the chip keeps the
first normal sprite pixel and, before it, the highest priority of any shadow pixel.

## Verification (`verify/`, see STATUS.md)

Bench reference = a literal port of draw_sprites / copy_sprites and the drawgfx priority pixel ops over a random tile
picture, compared per pixel; the copy byte for byte. In the NamcoSystem1 core: pacmania frames vs MAME with sprites.

## Fleet copies

- Identical: NamcoSystem1
- Different: -

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
