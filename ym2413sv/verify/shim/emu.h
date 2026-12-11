// emu.h -- stand-in for MAME's emu.h: just enough of MAME's device / sound / timer / ROM API for MAME's own
// src/devices/sound/ymopl.cpp, ymopl.h and ymfm_mame.h (verify/mame/, unmodified) to compile and run outside MAME.
//
// Behaviour the reference relies on (everything else is an inert stub):
//  * sound_stream: the bench sets how many samples one sound_stream_update() call makes (always 1 here: the stream
//    is brought up to date every output sample, so update() before a register write has nothing left to do);
//    put_int() records the integer, its divisor and MAME's float (double(sample) / max, stored as float).
//  * scheduler().synchronize(): runs the callback at once (MAME runs it before any later sample is computed: the
//    synchronize timer fires at the current time, ahead of the next stream update).
//  * currently_executing() = false, so ymfm_sync_check_interrupts() calls the engine directly (as MAME does outside a
//    CPU timeslice; the OPLL has no interrupt sources either way).
//  * required_region_ptr<u8>: points at the bytes the bench registered with shim_set_region(tag, ptr) (stands in for
//    the ROM region MAME loads before device_start()).
//  * attotime: only feeds ymfm_set_busy_end() / ymfm_is_busy(), which the OPLL never reads back.
#ifndef SHIM_EMU_H
#define SHIM_EMU_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <array>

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
#define FUNC(x) &x, #x
#define NAME(x) x, #x

enum { CLEAR_LINE = 0, ASSERT_LINE = 1 };

class emu_fatalerror
{
public:
	template <typename... Args> emu_fatalerror(const char *, Args &&...) {}
};

// ----- time -----
class attotime
{
public:
	attotime() : m_seconds(0) {}
	explicit attotime(long double s) : m_seconds(s) {}
	static attotime from_ticks(u64 ticks, u32 freq) { return attotime((long double)ticks / (long double)freq); }
	attotime operator+(const attotime &b) const { return attotime(m_seconds + b.m_seconds); }
	bool operator<(const attotime &b) const { return m_seconds < b.m_seconds; }
	long double m_seconds;
};

// ----- device type / config -----
class machine_config {};
typedef int device_type;
#define DECLARE_DEVICE_TYPE(Type, Class) extern device_type const Type
#define DEFINE_DEVICE_TYPE(Type, Class, Shortname, Fullname) device_type const Type = 0;

// ----- ROM definitions (only parsed, never loaded) -----
struct tiny_rom_entry
{
	const char *name;
	const char *hashdata;
	u32 offset;
	u32 length;
	u32 flags;
};
#define CRC(x) "R" #x
#define SHA1(x) "S" #x
#define ROM_NAME(name) rom_##name
#define ROM_START(name) static const tiny_rom_entry ROM_NAME(name)[] = {
#define ROM_REGION(length, tag, flags) { tag, nullptr, 0, length, 1 },
#define ROM_LOAD16_WORD(name, offset, length, hash) { name, hash, offset, length, 2 },
#define ROM_END { nullptr, nullptr, 0, 0, 0 } };

// regions registered by the bench
std::map<std::string, const u8 *> &shim_regions();
inline void shim_set_region(const char *tag, const u8 *ptr) { shim_regions()[tag] = ptr; }

// ----- timers / scheduler -----
class emu_timer
{
public:
	void adjust(attotime, s32 = 0, attotime = attotime()) { m_adjusts++; }
	void enable(bool = true) {}
	u64 m_adjusts = 0;
};

class timer_expired_delegate
{
public:
	template <class C, class B>
	timer_expired_delegate(void (C::*fn)(s32), const char *, B *obj) : m_fn([fn, obj](s32 p) { (static_cast<C *>(obj)->*fn)(p); }) {}
	void operator()(s32 p) const { m_fn(p); }
	std::function<void(s32)> m_fn;
};

class device_scheduler
{
public:
	void synchronize(timer_expired_delegate d, s32 param = 0) { d(param); }
	bool currently_executing() const { return false; }
};

class running_machine
{
public:
	device_scheduler &scheduler() { return m_scheduler; }
	attotime time() const { return m_time; }
	device_scheduler m_scheduler;
	attotime m_time;
};
running_machine &shim_machine();

// ----- callbacks -----
class device_t;

class devcb_write_line
{
public:
	explicit devcb_write_line(device_t &) {}
	int bind() { return 0; }
	void operator()(int) {}
};

class devcb_read8
{
public:
	devcb_read8() : m_dflt(0) {}
	explicit devcb_read8(device_t &, u8 dflt = 0) : m_dflt(dflt) {}
	u8 operator()(offs_t = 0) { return m_dflt; }
	int bind() { return 0; }
	template <unsigned N> class array
	{
	public:
		array(device_t &d, u8 dflt = 0) { for (auto &e : m_e) e = devcb_read8(d, dflt); }
		devcb_read8 &operator[](unsigned i) { return m_e[i]; }
		std::array<devcb_read8, N> m_e;
	};
	u8 m_dflt;
};

class devcb_write8
{
public:
	devcb_write8() {}
	explicit devcb_write8(device_t &) {}
	void operator()(u8) {}
	void operator()(offs_t, u8) {}
	int bind() { return 0; }
	template <unsigned N> class array
	{
	public:
		array(device_t &) {}
		devcb_write8 &operator[](unsigned i) { return m_e[i]; }
		std::array<devcb_write8, N> m_e;
	};
};

// ----- device -----
class device_t
{
public:
	device_t(const machine_config &, device_type, const char *, device_t *, u32 clock) : m_clock(clock) {}
	virtual ~device_t() = default;
	u32 clock() const { return m_clock; }
	running_machine &machine() const { return shim_machine(); }
	template <class C, class B> emu_timer *timer_alloc(void (C::*)(s32), const char *, B *)
	{
		m_timers.emplace_back(new emu_timer);
		return m_timers.back().get();
	}
	template <typename T> void save_item(T &, const char *, int = 0) {}
	virtual void device_start() {}
	virtual void device_reset() {}
	virtual void device_clock_changed() {}
	virtual void device_pre_save() {}
	virtual void device_post_load() {}
	virtual const tiny_rom_entry *device_rom_region() const { return nullptr; }
	u32 m_clock;
	std::vector<std::unique_ptr<emu_timer>> m_timers;
};

template <typename T> class required_region_ptr
{
public:
	required_region_ptr(device_t &, const char *tag) : m_tag(tag) {}
	operator T *() const { return const_cast<T *>(reinterpret_cast<const T *>(shim_regions().at(m_tag))); }
	std::string m_tag;
};

// ----- sound -----
class sound_stream
{
public:
	sound_stream(int outputs, u32 rate) : m_outputs(outputs), m_rate(rate), m_value(outputs), m_max(outputs, 0), m_float(outputs) {}
	void update() { m_updates++; }
	void set_sample_rate(u32 rate) { m_rate = rate; }
	u32 sample_rate() const { return m_rate; }
	u32 output_count() const { return m_outputs; }
	s32 samples() const { return m_samples; }
	void set_samples(s32 n)
	{
		m_samples = n;
		for (u32 o = 0; o < m_outputs; o++) { m_value[o].assign(n, 0); m_float[o].assign(n, 0.0f); }
	}
	void put_int(s32 output, s32 index, s32 sample, s32 max)
	{
		m_value[output][index] = sample;
		m_max[output] = max;
		m_float[output][index] = sample_t(double(sample) / max);
	}
	u32 m_outputs;
	u32 m_rate;
	s32 m_samples = 0;
	u64 m_updates = 0;
	std::vector<std::vector<s32>> m_value;
	std::vector<s32> m_max;
	std::vector<std::vector<sample_t>> m_float;
};

class device_sound_interface
{
public:
	device_sound_interface(const machine_config &, device_t &) {}
	virtual ~device_sound_interface() = default;
	sound_stream *stream_alloc(int, int outputs, u32 rate)
	{
		m_streams.emplace_back(new sound_stream(outputs, rate));
		return m_streams.back().get();
	}
	virtual void sound_stream_update(sound_stream &stream) = 0;
	std::vector<std::unique_ptr<sound_stream>> m_streams;
};

#endif
