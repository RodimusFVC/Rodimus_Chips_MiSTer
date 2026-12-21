// MAME ppu2c0x function oracle API implementation (own code, MIT, Rodimus).
#include "emu.h"
#include "ppu2c0x.h"
#include "ref_ppu.h"

bool shim_in_tick = false;
bool shim_pen_identity = true;
const u8 *shim_palette_ptr = nullptr;
std::function<u8(offs_t)> shim_bus_read;
std::function<void(offs_t, u8)> shim_bus_write;
int shim_nmi_count = 0;
profiler_t g_profiler;

static ppu2c0x_device* g_dev = nullptr;

void* ref_new(int type, const uint8_t* pal192) {
    shim_palette_ptr = pal192;
    machine_config mc;
    ppu2c0x_device* d = nullptr;
    switch (type) {
        case 0: d = new ppu2c02_device(mc, "ppu", nullptr, 0); break;
        case 1: d = new ppu2c03b_device(mc, "ppu", nullptr, 0); break;
        case 2: d = new ppu2c04_device(mc, "ppu", nullptr, 0); break;
        case 3: d = new ppu2c05_01_device(mc, "ppu", nullptr, 0); break;
        case 4: d = new ppu2c05_02_device(mc, "ppu", nullptr, 0); break;
        case 5: d = new ppu2c05_03_device(mc, "ppu", nullptr, 0); break;
        case 6: d = new ppu2c05_04_device(mc, "ppu", nullptr, 0); break;
    }
    g_dev = d;
    d->device_config_complete();
    d->device_start();
    return d;
}
void ref_free(void* p) { delete static_cast<ppu2c0x_device*>(p); }
void ref_set_bus(std::function<uint8_t(uint32_t)> rd, std::function<void(uint32_t, uint8_t)> wr) {
    // MAME's default map: $0000-$3EFF RAM (the bench's memory), $3F00-$3FFF the PPU's own palette handlers
    shim_bus_read = [rd](offs_t a) -> u8 { return a >= 0x3f00 ? g_dev->palette_read(a - 0x3f00) : rd(a); };
    shim_bus_write = [wr](offs_t a, u8 d) { if (a >= 0x3f00) g_dev->palette_write(a - 0x3f00, d); else wr(a, d); };
}
uint8_t ref_read(void* p, int reg) { return static_cast<ppu2c0x_device*>(p)->read(reg); }
void ref_write(void* p, int reg, uint8_t data) { static_cast<ppu2c0x_device*>(p)->write(reg, data); }
void ref_tick(void* p) { shim_in_tick = true; static_cast<ppu2c0x_device*>(p)->scanline_tick(0); shim_in_tick = false; }
int ref_scanline(void* p) { return static_cast<ppu2c0x_device*>(p)->m_scanline; }
const uint32_t* ref_row(void* p, int y) { return &static_cast<ppu2c0x_device*>(p)->m_bitmap.pix(y, 0); }
int ref_nmi_count() { return shim_nmi_count; }
uint8_t ref_status(void* p) { return static_cast<ppu2c0x_device*>(p)->m_regs[2]; }
uint32_t ref_pen_rgb(void* p, int i) { return static_cast<ppu2c0x_device*>(p)->m_pens[i]; }
void ref_set_identity(bool on) { shim_pen_identity = on; }
void ref_scroll(void* p, int* v, int* t, int* x, int* w) {
    auto* d = static_cast<ppu2c0x_device*>(p);
    *v = d->m_refresh_data; *t = d->m_refresh_latch; *x = d->m_x_fine; *w = d->m_toggle ? 1 : 0;
}
