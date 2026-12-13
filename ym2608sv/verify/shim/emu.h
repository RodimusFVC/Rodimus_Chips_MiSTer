// emu.h -- stand-in for MAME's emu.h: just enough of MAME's device / sound / timer / ROM API for MAME's own
// src/devices/sound/ymopn.cpp, ymopn.h and ymfm_mame.h (verify/mame/, unmodified) to compile and run outside MAME.
// Copied from ym2203sv/verify/shim/emu.h (ours); for the YM2608 the device's "internal" memory region (the ADPCM-A
// rhythm ROM) returns real bytes: the bench registers them with shim_set_region("internal", data, size).
//
// Behaviour the reference relies on (everything else is an inert stub):
//  * time: attotime is an exact integer count of HALF chip clocks (the chip clock = shim_clock(), set by the bench
//    before the device is built). attotime::from_ticks(n, f) asserts f == shim_clock() and gives 2 * n. The bench
//    sets machine().time() (bench time convention: chip clock k at 2k, bus events between clocks at odd times).
//  * emu_timer: adjust(d) arms the timer to expire at time() + d; enable(false) disarms it. Nothing fires by itself:
//    the bench calls shim_fire_timers(t) (ref_api), which fires the armed timers due at or before t in time order,
//    with machine().time() = the expiry time during each callback (as MAME's scheduler does).
//  * scheduler().synchronize(): runs the callback at once (MAME runs it at the current time, before anything later).
//  * currently_executing() = false, so ymfm_sync_check_interrupts() calls the engine directly (as MAME does outside a
//    CPU timeslice; MAME's synchronize path from inside a CPU lands at the same time).
//  * devcb_write_line (the IRQ callback) records the last value written (m_state, 1 = asserted).
//  * devcb_read8 / devcb_write8 arrays (Y8950 I/O and keyboard ports) call the bench hooks shim_io_read / shim_io_write
//    with their array index; device_rom_interface (dirom.h) calls shim_rom_read / shim_rom_write.
//  * sound_stream: the bench sets how many samples one sound_stream_update() call makes (always 1 here: the stream is
//    brought up to date every output sample); put_int() records the integer, its divisor and MAME's float.
#ifndef SHIM_EMU_H
#define SHIM_EMU_H

#include <cstdint>
#include <cassert>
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

u32 &shim_clock();

// ----- time: exact half chip clocks -----
class attotime
{
public:
	attotime() : m_t2(0) {}
	explicit attotime(s64 t2) : m_t2(t2) {}
	static attotime from_ticks(u64 ticks, u32 freq) { assert(freq == shim_clock()); return attotime(s64(2 * ticks)); }
	attotime operator+(const attotime &b) const { return attotime(m_t2 + b.m_t2); }
	bool operator<(const attotime &b) const { return m_t2 < b.m_t2; }
	s64 m_t2;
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

// regions registered by the bench (the YM2608's "internal" rhythm ROM)
std::map<std::string, const u8 *> &shim_regions();
std::map<std::string, u32> &shim_region_sizes();
inline void shim_set_region(const char *tag, const u8 *ptr, u32 size = 1)
{
	shim_regions()[tag] = ptr;
	shim_region_sizes()[tag] = size;
}

// bench hooks (Y8950 ports and ADPCM memory)
std::function<u8(int)> &shim_io_read();
std::function<void(int, u8)> &shim_io_write();
std::function<u8(offs_t)> &shim_rom_read();
std::function<void(offs_t, u8)> &shim_rom_write();

// ----- timers / scheduler -----
class emu_timer
{
public:
	void adjust(attotime d, s32 param = 0, attotime = attotime());
	void enable(bool e = true) { m_enabled = e; }
	bool m_enabled = false;
	attotime m_expire;
	s32 m_param = 0;
	u64 m_adjusts = 0;
	std::function<void(s32)> m_cb;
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

inline void emu_timer::adjust(attotime d, s32 param, attotime)
{
	m_adjusts++;
	m_enabled = true;
	m_param = param;
	m_expire = shim_machine().time() + d;
}

// ----- callbacks -----
class device_t;

class devcb_write_line
{
public:
	explicit devcb_write_line(device_t &) {}
	int bind() { return 0; }
	void operator()(int state) { m_state = state; m_calls++; }
	int m_state = 0;
	u64 m_calls = 0;
};

class devcb_read8
{
public:
	devcb_read8() : m_dflt(0) {}
	explicit devcb_read8(device_t &, u8 dflt = 0) : m_dflt(dflt) {}
	u8 operator()(offs_t = 0) { return shim_io_read() ? shim_io_read()(m_index) : m_dflt; }
	int bind() { return 0; }
	template <unsigned N> class array
	{
	public:
		array(device_t &d, u8 dflt = 0)
		{
			for (unsigned i = 0; i < N; i++) { m_e[i] = devcb_read8(d, dflt); m_e[i].m_index = int(i); }
		}
		devcb_read8 &operator[](unsigned i) { return m_e[i]; }
		std::array<devcb_read8, N> m_e;
	};
	u8 m_dflt;
	int m_index = 0;
};

class devcb_write8
{
public:
	devcb_write8() {}
	explicit devcb_write8(device_t &) {}
	void operator()(u8 data) { if (shim_io_write()) shim_io_write()(m_index, data); }
	void operator()(offs_t, u8 data) { (*this)(data); }
	int bind() { return 0; }
	template <unsigned N> class array
	{
	public:
		array(device_t &)
		{
			for (unsigned i = 0; i < N; i++) m_e[i].m_index = int(i);
		}
		devcb_write8 &operator[](unsigned i) { return m_e[i]; }
		std::array<devcb_write8, N> m_e;
	};
	int m_index = 0;
};

// ----- device -----
class device_t
{
public:
	device_t(const machine_config &, device_type, const char *, device_t *, u32 clock) : m_clock(clock) {}
	virtual ~device_t() = default;
	u32 clock() const { return m_clock; }
	running_machine &machine() const { return shim_machine(); }
	template <class C, class B> emu_timer *timer_alloc(void (C::*fn)(s32), const char *, B *obj)
	{
		m_timers.emplace_back(new emu_timer);
		m_timers.back()->m_cb = [fn, obj](s32 p) { (static_cast<C *>(obj)->*fn)(p); };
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


// ----- memory API stand-ins: a region the bench registered (YM2608 "internal"); the YM2610 classes are compiled but
// never built -----
enum endianness_t { ENDIANNESS_LITTLE, ENDIANNESS_BIG };
class memory_region
{
public:
	u8 as_u8(offs_t o) const { return m_data ? m_data[o % m_bytes] : 0; }
	u32 bytes() const { return m_bytes; }
	u8 *base() { return const_cast<u8 *>(m_data); }
	const u8 *m_data = nullptr;
	u32 m_bytes = 1;
};
template <bool Required> class memory_region_finder
{
public:
	memory_region_finder(device_t &, const char *tag)
	{
		auto it = shim_regions().find(tag);
		if (it != shim_regions().end()) { m_r.m_data = it->second; m_r.m_bytes = shim_region_sizes()[tag]; }
	}
	memory_region *operator->() { return &m_r; }
	explicit operator bool() const { return m_r.m_data != nullptr; }
	memory_region m_r;
};
using required_memory_region = memory_region_finder<true>;
using optional_memory_region = memory_region_finder<false>;
class address_space_config
{
public:
	address_space_config(const char *, endianness_t, int, int, int) {}
};
class address_space
{
public:
	u8 read_byte(offs_t) { return 0; }
	void write_byte(offs_t, u8) {}
	void install_rom(offs_t, offs_t, void *) {}
};
class device_memory_interface
{
public:
	using space_config_vector = std::vector<std::pair<int, const address_space_config *>>;
	device_memory_interface(const machine_config &, device_t &) {}
	virtual ~device_memory_interface() = default;
	virtual space_config_vector memory_space_config() const = 0;
	address_space &space(int = 0) { return m_space; }
	bool has_configured_map(int) const { return false; }
	address_space m_space;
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
