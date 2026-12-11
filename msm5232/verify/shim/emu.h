// emu.h -- stand-in for MAME's emu.h: just enough of MAME's device / sound API for MAME's own
// src/devices/sound/msm5232.cpp / .h (verify/mame/, unmodified) to compile and run outside MAME.
//
// Behaviour the reference relies on (everything else is an inert stub):
//  * device_t::clock() = the clock given to the constructor (the chip clock in Hz).
//  * sound_stream: the bench calls sound_stream_update() itself, one sample per call (samples() = 1), i.e. the stream
//    is always up to date when a write arrives (MAME's write() calls m_stream->update() first, which brings it up to
//    the write's time). put_int() records the integer and its divisor, put() records the float (output 10).
//    set_sample_rate() records the rate (set_clock path).
//  * devcb_write_line (the GATE callback) records the last value written and counts the calls.
#ifndef SHIM_EMU_H
#define SHIM_EMU_H

#include <cstdint>
#include <cstdio>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef u32      offs_t;
typedef float    sample_t;

#define ATTR_COLD
#define NAME(x) x
#define BIT(x, n) (((x) >> (n)) & 1)

class machine_config {};
typedef int device_type;
#define DECLARE_DEVICE_TYPE(Type, Class) extern device_type const Type;
#define DEFINE_DEVICE_TYPE(Type, Class, Shortname, Fullname) device_type const Type = 0;

class device_t
{
public:
	device_t(const machine_config &, device_type, const char *, device_t *, u32 clock) : m_clock(clock) {}
	virtual ~device_t() {}
	u32 clock() const { return m_clock; }
	template <typename T> void save_item(T &&, int = 0) {}
	virtual void device_start() {}
	virtual void device_stop() {}
	virtual void device_reset() {}
	virtual void device_post_load() {}
	u32 m_clock;
};

class sound_stream
{
public:
	int samples() const { return 1; }
	void update() { m_updates++; }
	void set_sample_rate(u32 r) { m_rate = r; }
	void put_int(int out, int idx, int v, int max) { (void)idx; m_int[out] = v; m_div[out] = max; }
	void put(int out, int idx, sample_t v) { (void)idx; m_flt[out] = v; }
	int m_int[16] = {};
	int m_div[16] = {};
	sample_t m_flt[16] = {};
	u32 m_rate = 0;
	u64 m_updates = 0;
};

class device_sound_interface
{
public:
	device_sound_interface(const machine_config &, device_t &) {}
	virtual ~device_sound_interface() {}
	sound_stream *stream_alloc(int ins, int outs, u32 rate) { (void)ins; m_outs = outs; m_s.m_rate = rate; return &m_s; }
	virtual void sound_stream_update(sound_stream &) = 0;
	sound_stream m_s;
	int m_outs = 0;
};

class devcb_write_line
{
public:
	explicit devcb_write_line(device_t &) {}
	devcb_write_line &bind() { return *this; }
	void operator()(int st) { m_state = st; m_calls++; }
	int m_state = 0;
	u64 m_calls = 0;
};

#endif
