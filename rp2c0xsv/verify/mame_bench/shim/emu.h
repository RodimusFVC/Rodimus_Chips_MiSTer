// emu.h -- stand-in for MAME's emu.h: just enough of MAME's device / memory / palette / timer API for MAME's own
// ppu2c0x.cpp / ppu2c0x.h (verify/mame/, byte-identical copies) to compile and run outside MAME.  Own code, MIT, Rodimus.
//
// What the reference relies on:
//  * the bench calls scanline_tick() itself once per line (the timer callbacks are reached by `protected` -> `public`),
//    and sets shim_in_tick while it runs: emu_timer::remaining() == attotime::zero then (as inside MAME's timer
//    callback), otherwise != zero (a partial-line render()).  Timers never fire on their own.
//  * space().read_byte / write_byte go to bench-supplied functions (the PPU bus: pattern / nametables); $3F00+ is
//    routed to the PPU's own palette_read / palette_write by the bench (MAME's default map does that).
//  * pen_color(i): returns i (identity) when shim_pen_identity is set, so a rendered pixel IS the palette index with
//    emphasis in bits 8:6 (MAME's apply_grayscale_and_emphasis); otherwise the RGB set by set_pen_color.
//  * required_region_ptr<u8>: the 0xC0-byte palette registered with shim_set_palette().
#ifndef SHIM_EMU_H
#define SHIM_EMU_H

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "corefloat.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef u32      offs_t;

#define ATTR_COLD
#define FUNC(x) &x, #x
#define NAME(x) x, #x
#define BIT(x, n) (((x) >> (n)) & 1)

enum { CLEAR_LINE = 0, ASSERT_LINE = 1 };
enum endianness_t { ENDIANNESS_LITTLE, ENDIANNESS_BIG };

// ----- time -----
class attotime {
public:
    attotime() : m_ns(0) {}
    explicit attotime(long long ns) : m_ns(ns) {}
    attotime operator/(int d) const { return attotime(m_ns / d); }
    bool operator==(const attotime &b) const { return m_ns == b.m_ns; }
    bool operator!=(const attotime &b) const { return m_ns != b.m_ns; }
    static const attotime zero, never;
    long long m_ns;
};
inline const attotime attotime::zero = attotime(0);
inline const attotime attotime::never = attotime(-1);

extern bool shim_in_tick;
extern bool shim_pen_identity;
extern const u8 *shim_palette_ptr;
extern std::function<u8(offs_t)> shim_bus_read;
extern std::function<void(offs_t, u8)> shim_bus_write;
extern int shim_nmi_count;

class emu_timer {
public:
    void adjust(attotime, s32 = 0, attotime = attotime()) {}
    attotime remaining() const { return shim_in_tick ? attotime::zero : attotime(1); }
};

// ----- device types / config -----
class machine_config {};
typedef int device_type;
#define DECLARE_DEVICE_TYPE(Type, Class) extern device_type const Type;
#define DEFINE_DEVICE_TYPE(Type, Class, Shortname, Fullname) device_type const Type = 0;

struct finder_base { static constexpr const char *DUMMY_TAG = "dummy"; };

class cpu_device { public: attotime cycles_to_attotime(int c) { return attotime(c * 559); } };
template <class T> class required_device {
public:
    template <class O> required_device(O &, const char *) {}
    T *operator->() { return &m_t; }
    template <class X> void set_tag(X &&) {}
    T m_t;
};
template <class T> class required_region_ptr {
public:
    template <class O> required_region_ptr(O &, const char *) {}
    const T &operator[](size_t i) const { return shim_palette_ptr[i]; }
};

// ----- rgb -----
class rgb_t {
public:
    rgb_t() : m_v(0) {}
    rgb_t(int r, int g, int b) : m_v(((u32)(r & 255) << 16) | ((u32)(g & 255) << 8) | (u32)(b & 255)) {}
    explicit rgb_t(u32 v) : m_v(v) {}
    operator u32() const { return m_v; }
    u32 m_v;
};
inline int pal3bit(int v) { v &= 7; return (v << 5) | (v << 2) | (v >> 1); }
inline int pal2bit(int v) { v &= 3; return (v << 6) | (v << 4) | (v << 2) | v; }

template <typename... B> inline u32 bitswap_n(u32 val, B... b) {
    int pos[] = {b...}; u32 r = 0; int n = (int)sizeof...(b);
    for (int i = 0; i < n; i++) r |= ((val >> pos[i]) & 1u) << (n - 1 - i);
    return r;
}
template <int N, typename... B> inline u32 bitswap(u32 val, B... b) { static_assert(sizeof...(b) == N, "bitswap arity"); return bitswap_n(val, b...); }

// ----- bitmap -----
class rectangle {};
class screen_device { public: attotime time_until_pos(int) { return attotime(); } };
class bitmap_rgb32 {
public:
    void allocate(int w, int h) { m_w = w; m_h = h; m_d.assign((size_t)w * h + 64, 0); }
    u32 &pix(int y, int x) { return m_d[(size_t)y * m_w + x + 32]; }
    u32 &pix(int y) { return pix(y, 0); }
    int width() const { return m_w; }
    int height() const { return m_h; }
    int m_w = 0, m_h = 0;
    std::vector<u32> m_d;
};
inline void copybitmap(bitmap_rgb32 &, bitmap_rgb32 &, bool, bool, int, int, const rectangle &) {}

// ----- memory -----
struct exec_stub { void adjust_icount(int) {} };
struct dev_stub { exec_stub &execute() { static exec_stub e; return e; } };
class address_space {
public:
    dev_stub &device() { static dev_stub d; return d; }
    u8 read_byte(offs_t a) { return shim_bus_read(a); }
    void write_byte(offs_t a, u8 d) { shim_bus_write(a, d); }
};
class address_map_entry { public: void ram() {} template <class A, class B> void rw(A, const char *, B, const char *) {} };
class address_map { public: address_map_entry operator()(offs_t, offs_t) { return address_map_entry(); } };
class address_map_constructor { public: template <class F, class O> address_map_constructor(F, const char *, O) {} address_map_constructor() {} };
class address_space_config {
public:
    address_space_config(const char *, endianness_t, int, int, int, address_map_constructor) {}
};
typedef std::vector<std::pair<int, const address_space_config *>> space_config_vector_t;

class device_t;
class device_memory_interface {
public:
    typedef space_config_vector_t space_config_vector;
    device_memory_interface(const machine_config &, device_t &) {}
    virtual ~device_memory_interface() {}
    virtual space_config_vector memory_space_config() const = 0;
    bool has_configured_map(int) const { return false; }
    address_space &space() { return m_space; }
    address_space m_space;
};
class device_video_interface {
public:
    device_video_interface(const machine_config &, device_t &) {}
    screen_device &screen() { return m_screen; }
    screen_device m_screen;
};
class device_palette_interface {
public:
    device_palette_interface(const machine_config &, device_t &) {}
    virtual ~device_palette_interface() {}
    virtual u32 palette_entries() const noexcept = 0;
    void set_pen_color(int i, rgb_t c) { if ((size_t)i >= m_pens.size()) m_pens.resize(i + 1); m_pens[i] = c; }
    rgb_t pen_color(int i) { return shim_pen_identity ? rgb_t((u32)i) : m_pens[i]; }
    std::vector<rgb_t> m_pens;
};

// ----- callbacks -----
class devcb_write_line {
public:
    template <class D> explicit devcb_write_line(D &) {}
    int bind() { return 0; }
    void operator()(int v) { if (v == ASSERT_LINE) shim_nmi_count++; }
};
template <class Sig> class device_delegate;
template <class R, class... A> class device_delegate<R(A...)> {
public:
    template <class D> explicit device_delegate(D &) {}
    template <class T> void set(T &&) {}
    void resolve() {}
    bool isnull() const { return true; }
    R operator()(A...) const { return R(); }
};

// ----- device_t -----
class device_t {
public:
    device_t(const machine_config &, device_type, const char *tag, device_t *, u32) : m_tag(tag) {}
    virtual ~device_t() {}
    virtual void device_start() {}
    virtual void device_config_complete() {}
    const char *tag() const { return m_tag; }
    template <class F, class O> emu_timer *timer_alloc(F, const char *, O) { static emu_timer t[16]; static int n = 0; return &t[(n++) & 15]; }
    template <class... A> void logerror(const char *, A...) {}
    template <class... A> void save_item(A &&...) {}
    template <class... A> void save_pointer(A &&...) {}
    const char *m_tag;
};
#define TIMER_CALLBACK_MEMBER(name) void name(s32 param)

template <class T> std::unique_ptr<T> make_unique_clear(size_t n) { return std::unique_ptr<T>(new typename std::remove_extent<T>::type[n]()); }

struct profiler_scope {};
struct profiler_t { template <class X> profiler_scope start(X) { return profiler_scope(); } };
extern profiler_t g_profiler;
enum { PROFILER_USER1 = 1 };

// the bench drives timer callbacks and the protected members directly
#define protected public
#define private public

#endif
