// MAME ppu2c0x function oracle API (own code, MIT, Rodimus).  MAME's ppu2c0x.cpp is compiled verbatim (verify/mame/).
#pragma once
#include <cstdint>
#include <functional>
// type: 0 PPU_2C02, 1 PPU_2C03B, 2 PPU_2C04, 3..6 PPU_2C05_01..04
void* ref_new(int type, const uint8_t* pal192);      // pal192 = 0xC0 bytes (RGB models); may be null for the 2C02
void ref_free(void*);
void ref_set_bus(std::function<uint8_t(uint32_t)> rd, std::function<void(uint32_t, uint8_t)> wr);   // pattern / nametable space (< $3F00)
uint8_t ref_read(void*, int reg);
void ref_write(void*, int reg, uint8_t data);
void ref_tick(void*);                                 // one scanline_tick (renders m_scanline, then advances)
int ref_scanline(void*);
const uint32_t* ref_row(void*, int y);                // 256 pens (identity mode: palette index | emphasis << 6)
int ref_nmi_count();
uint8_t ref_status(void*);                            // m_regs[PPU_STATUS]
uint32_t ref_pen_rgb(void*, int i);                   // set_pen_color value (RGB models, non-identity)
void ref_set_identity(bool on);
void ref_scroll(void*, int* v, int* t, int* x, int* w);   // debug: m_refresh_data / m_refresh_latch / m_x_fine / m_toggle
