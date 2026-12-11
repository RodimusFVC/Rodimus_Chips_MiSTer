#!/usr/bin/env python3
"""gen_ref.py <mame dir> <out.h>: build the standalone C++ reference from MAME's own ay8910.h / ay8910.cpp.

The two MAME files are emitted verbatim behind a small shim of the MAME framework (types, device_t,
device_sound_interface, sound_stream, devcb, logging, save states). Only three mechanical edits are made:
  * the #include lines are dropped (the shim provides what emu.h / logmacro.h would);
  * the access labels private: / protected: inside the header become public: so the bench can read internal state;
  * nothing else -- no function body is touched or retyped.
The md5 of each source is written into the output and checked by the bench at start-up.
"""
import hashlib, re, sys

mame_dir, out_path = sys.argv[1], sys.argv[2]
h_src = open(mame_dir + "/ay8910.h").read()
c_src = open(mame_dir + "/ay8910.cpp").read()
h_md5 = hashlib.md5(h_src.encode()).hexdigest()
c_md5 = hashlib.md5(c_src.encode()).hexdigest()

def strip_includes(s):
    return re.sub(r'^\s*#\s*include\s+[<"][^>"]+[>"][^\n]*$', '// (include removed by gen_ref.py)', s, flags=re.M)

h_out = strip_includes(h_src)
n_acc = len(re.findall(r'^(\s*)(private|protected):', h_out, flags=re.M))
h_out = re.sub(r'^(\s*)(private|protected):', r'\1public: // (was \2:, opened by gen_ref.py)', h_out, flags=re.M)
c_out = strip_includes(c_src)
if n_acc == 0:
    sys.exit("gen_ref.py: no access labels found in ay8910.h -- source layout changed?")

SHIM = r'''
// ---------------------------------------------------------------------------------------------------------------------
// Shim of the MAME framework (just what ay8910.cpp / .h use). Behaviour-free: storage, no-op logging and save states.
// ---------------------------------------------------------------------------------------------------------------------
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <vector>
#include <memory>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <functional>
#include <type_traits>

typedef uint8_t  u8;  typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t   s8;  typedef int16_t  s16; typedef int32_t  s32; typedef int64_t  s64;
typedef u32 offs_t;
#define ATTR_COLD

// MAME emucore.h BIT(): (x >> n) & T(1)
template <typename T, typename U> constexpr auto BIT(T x, U n) noexcept { return (x >> n) & T(1); }

[[noreturn]] inline void fatalerror(const char *fmt, ...) { throw std::runtime_error(std::string("fatalerror: ") + fmt); }

template <typename T> std::unique_ptr<T> make_unique_clear(size_t n)
{
    using E = std::remove_extent_t<T>;
    std::unique_ptr<T> p(new E[n]);
    std::memset(p.get(), 0, n * sizeof(E));
    return p;
}

#define LOGMASKED(mask, ...) do { } while (0)
#define NAME(x) x, #x
#define STRUCT_MEMBER(s, m) s, #m

struct device_type_impl { const char *shortname; const char *fullname; };
typedef const device_type_impl *device_type;
#define DECLARE_DEVICE_TYPE(Type, Class) extern const device_type_impl Type##_impl; static const device_type Type = &Type##_impl;
#define DEFINE_DEVICE_TYPE(Type, Class, Short, Full) const device_type_impl Type##_impl = { Short, Full };

struct machine_config { };
struct running_machine { std::string describe_context() const { return std::string(); } };

class sound_stream
{
public:
    using sample_t = float;
    sample_t out[3] = { 0, 0, 0 };
    int nsamples = 1;
    int updates = 0;
    int samples() const { return nsamples; }
    void put(int ch, int idx, sample_t v) { (void)idx; out[ch] = v; }
    void update() { updates++; }
    void set_sample_rate(u32 rate) { (void)rate; }
};

class device_t
{
public:
    device_t(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock)
        : m_shim_type(type), m_shim_tag(tag), m_shim_clock(clock) { (void)mconfig; (void)owner; }
    virtual ~device_t() { }
    virtual void device_start() { }
    virtual void device_reset() { }
    virtual void device_clock_changed() { }
    u32 clock() const { return m_shim_clock; }
    const char *tag() const { return m_shim_tag; }
    const char *name() const { return m_shim_type->fullname; }
    device_type type() const { return m_shim_type; }
    running_machine &machine() const { static running_machine m; return m; }
    template <typename... A> void save_item(A &&...) { }
private:
    device_type m_shim_type;
    const char *m_shim_tag;
    u32 m_shim_clock;
};

class device_sound_interface
{
public:
    device_sound_interface(const machine_config &mconfig, device_t &device) { (void)mconfig; (void)device; }
    virtual ~device_sound_interface() { }
    virtual void sound_stream_update(sound_stream &stream) = 0;
    sound_stream *stream_alloc(int inputs, int outputs, u32 rate)
    {
        (void)inputs; (void)outputs; (void)rate;
        m_shim_stream = std::make_unique<sound_stream>();
        return m_shim_stream.get();
    }
    std::unique_ptr<sound_stream> m_shim_stream;
};

// devcb: an unset callback is an empty std::function (isunset() == true), as in MAME
class devcb_read8
{
public:
    devcb_read8(device_t &owner, u8 dflt) : m_dflt(dflt) { (void)owner; }
    bool isunset() const { return !m_fn; }
    u8 operator()() { return m_fn ? m_fn() : m_dflt; }
    devcb_read8 &bind() { return *this; }
    std::function<u8()> m_fn;
    u8 m_dflt;
};

class devcb_write8
{
public:
    explicit devcb_write8(device_t &owner) { (void)owner; }
    bool isunset() const { return !m_fn; }
    void operator()(u8 data) { if (m_fn) m_fn(data, 0xff); }
    void operator()(offs_t offset, u8 data, u8 mem_mask) { (void)offset; if (m_fn) m_fn(data, mem_mask); }
    devcb_write8 &bind() { return *this; }
    std::function<void(u8, u8)> m_fn;     // (data, mem_mask)
};
'''

out = []
out.append("// GENERATED by verify/gen_ref.py from verify/mame/ay8910.h + verify/mame/ay8910.cpp (MAME 0.289). Do not edit.\n")
out.append("// MAME ay8910.cpp / .h: license BSD-3-Clause, copyright-holders Couriersud.\n")
out.append("#pragma once\n")
out.append('#define AY_REF_H_MD5   "%s"\n#define AY_REF_CPP_MD5 "%s"\n' % (h_md5, c_md5))
out.append(SHIM)
out.append("\n// ===================== ay8910.h (verbatim; includes dropped, access labels opened) =====================\n")
out.append(h_out)
out.append("\n// ===================== ay8910.cpp (verbatim; includes dropped) =====================\n")
out.append(c_out)
open(out_path, "w").write("".join(out))
print("gen_ref.py: wrote %s (ay8910.h md5 %s, ay8910.cpp md5 %s, %d access labels opened)" % (out_path, h_md5, c_md5, n_acc))
