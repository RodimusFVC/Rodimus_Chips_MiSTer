// MAME framework shim for the MB88xx differential test suite.
//
// Purpose: let MAME's cpu/mb88xx sources compile and run COMPLETELY UNMODIFIED
// as the oracle. Nothing here reimplements MB88 behaviour -- this is only the
// slice of MAME framework surface that mb88xx.cpp / mb88dasm.cpp actually touch.
// A hand-transcribed oracle would carry hand-transcribed bugs, which is the whole
// reason the z8002 suite was built this way.
//
// Two shim-specific tricks make the oracle observable without touching MAME:
//
//   1. Every MB88 state member is `private`, so a subclass cannot read it.
//      But device_start() calls save_item(NAME(m_PC)) etc. for ALL of them, and
//      the shim owns both NAME() and save_item(). NAME(x) is redefined to capture
//      (name, address, size), so save_item builds a complete name -> address map
//      of the oracle's entire architectural state. No `#define private public`
//      hack, no ODR violation.
//
//   2. set_icountptr(m_icount) hands us the cycle counter, so step() can run
//      exactly one instruction and report the cycles MAME charged for it.
//
// Ports are real here (unlike the z8002 shim's stubs): the K/R/SI inputs carry
// per-test seeded values, and O/P/R/SO writes are logged so they can be diffed
// against the RTL's port activity.

#ifndef MAME_SHIM_EMU_H
#define MAME_SHIM_EMU_H

#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <memory>
#include <ostream>
#include <utility>

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using s8  = int8_t;
using s16 = int16_t;
using s32 = int32_t;
using s64 = int64_t;
using offs_t = uint32_t;

#define ATTR_COLD
#define ATTR_PRINTF(x, y)

enum endianness_t { ENDIANNESS_LITTLE, ENDIANNESS_BIG };

template <typename T, typename U> constexpr T BIT(T x, U n) { return (x >> n) & T(1); }

// mb88xx.cpp uses these two out of MAME's util layer.
template <typename... A>
inline std::string string_format(const char *fmt, A... a)
{
	char b[256];
	snprintf(b, sizeof b, fmt, a...);
	return std::string(b);
}

// Thrown, not aborted: pio_enable() fatalerrors on an unsupported serial-enable
// value, which a randomised pio context can legitimately produce. The suite
// catches this and records the test as EXCLUDED rather than crashing the run.
struct shim_fatal { std::string msg; };
template <typename... A>
[[noreturn]] inline void fatalerror(const char *fmt, A... a)
{
	char b[512];
	snprintf(b, sizeof b, fmt, a...);
	throw shim_fatal{ std::string(b) };
}

// ------------------------------------------------------- disassembler iface
namespace util {

// mb88dasm.cpp formats its output through this.
template <typename... A>
inline void stream_format(std::ostream &os, const char *fmt, A... a)
{
	char b[256];
	snprintf(b, sizeof b, fmt, a...);
	os << b;
}

} // namespace util

// MAME's util::bitswap - used by hmcs40 for the reversed 4-bit immediate,
// op_p's pattern output, and the disassembler.
template <typename T, typename... B>
constexpr T bitswap(T val, B... bits)
{
	constexpr unsigned N = sizeof...(bits);
	const unsigned b[N] = { unsigned(bits)... };
	T out = 0;
	for (unsigned i = 0; i < N; i++)
		out |= T(((val >> b[i]) & 1)) << (N - 1 - i);
	return out;
}
template <unsigned N, typename T, typename... B>
constexpr T bitswap(T val, B... bits)
{
	static_assert(sizeof...(bits) == N, "bitswap: wrong bit count");
	return bitswap<T>(val, bits...);
}

namespace util {

class disasm_interface
{
public:
	virtual ~disasm_interface() = default;

	class data_buffer
	{
	public:
		virtual ~data_buffer() = default;
		virtual u8  r8 (offs_t pc) const = 0;
		virtual u16 r16(offs_t pc) const = 0;
		virtual u32 r32(offs_t pc) const = 0;
		virtual u64 r64(offs_t pc) const = 0;
	};

	static constexpr u32 SUPPORTED  = 0x80000000;
	static constexpr u32 STEP_OUT   = 0x40000000;
	static constexpr u32 STEP_OVER  = 0x20000000;
	static constexpr u32 STEP_COND  = 0x10000000;

	static constexpr u32 NONLINEAR_PC = 0x00000001;
	static constexpr u32 PAGED       = 0x00000002;
	static constexpr u32 PAGED2LEVEL = 0x00000004;

	virtual u32 opcode_alignment() const = 0;
	virtual u32 interface_flags() const { return 0; }
	virtual u32 page_address_bits() const { return 0; }
	virtual u32 page2_address_bits() const { return 0; }
	virtual offs_t pc_linear_to_real(offs_t pc) const { return pc; }
	virtual offs_t pc_real_to_linear(offs_t pc) const { return pc; }
	virtual offs_t disassemble(std::ostream &stream, offs_t pc,
	                           const data_buffer &opcodes, const data_buffer &params) = 0;
};

} // namespace util

static constexpr u32 SUPPORTED = util::disasm_interface::SUPPORTED;
static constexpr u32 STEP_OUT  = util::disasm_interface::STEP_OUT;
static constexpr u32 STEP_OVER = util::disasm_interface::STEP_OVER;
static constexpr u32 STEP_COND = util::disasm_interface::STEP_COND;
static constexpr u32 NONLINEAR_PC = util::disasm_interface::NONLINEAR_PC;
static constexpr u32 PAGED        = util::disasm_interface::PAGED;
static constexpr u32 PAGED2LEVEL  = util::disasm_interface::PAGED2LEVEL;

// ------------------------------------------------------------- device types
struct device_type
{
	// device_add_mconfig writes `HD44801(config, m_mcu, DERIVED_CLOCK(1,1))`;
	// the suite wires the subdevice by hand, so this is inert.
	template <typename... A> void operator()(A &&...) const { }

	const char *name;
	explicit device_type(const char *n = "") : name(n) {}
};

#define DECLARE_DEVICE_TYPE(Type, Class) extern const device_type Type;
#define DEFINE_DEVICE_TYPE(Type, Class, ShortName, FullName) \
	const device_type Type = device_type(ShortName);

class machine_config { };
class device_t;

#define FUNC(x) (&x)

// ------------------------------------------------------------- memory model
// MB88 is Harvard: byte-wide program ROM (up to 11-bit address) and a nibble
// data RAM (up to 7-bit address). Both are plain arrays here; the RTL's
// mb88_core.sv models data RAM as reg [3:0] ram[0:127], same shape.

struct shim_memory
{
	static constexpr u32 PROG_SIZE = 2048;   // 11-bit program space (byte view, for the dasm)
	static constexpr u32 DATA_SIZE = 256;    // 8-bit nibble data space (HMCS44 data_160x4)

	u8  prog[PROG_SIZE];
	u16 wprog[PROG_SIZE];                    // HMCS40 AS_PROGRAM is word-addressed
	u8  data[DATA_SIZE];

	// Data-RAM writes in order. Final RAM content is also compared, but the
	// transaction list catches a right-value/right-place/wrong-time write.
	struct write_rec { u8 addr; u8 val; };
	write_rec writes[64];
	unsigned  n_writes;
	bool      write_overflow;

	void clear()
	{
		memset(prog, 0, sizeof(prog));
		memset(wprog, 0, sizeof(wprog));
		memset(data, 0, sizeof(data));
		clear_writes();
	}
	void clear_writes() { n_writes = 0; write_overflow = false; }
	void log_write(u8 a, u8 v)
	{
		if (n_writes < (sizeof(writes) / sizeof(writes[0]))) writes[n_writes++] = { a, v };
		else write_overflow = true;
	}
};

// ------------------------------------------------------------------- ports
// Inputs are supplied per test; outputs are logged. Distinguishing which port a
// write came from is done by CALL SIGNATURE, not construction order:
//   m_write_o(0, val, mask) -> 3 args -> O      (mb88xx.cpp write_pla)
//   m_write_p(val)          -> 1 arg  -> P
//   m_write_r[i](val)       -> array entry     -> R[i]
//   m_write_so(state)       -> write_line      -> SO
// That stays correct even if MAME reorders the member initialiser list.

struct shim_host
{
	virtual ~shim_host() = default;
	virtual u8   host_rd_r(int idx) = 0;
	virtual void host_wr_r(int idx, u8 data) = 0;
	virtual void host_wr_d(u16 data) = 0;
};

struct shim_ports
{
	// inputs
	u8 k    = 0;
	u8 r_in[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // HMCS40 has R0-R7
	u16 d_in = 0xffff;                          // HMCS40 D port input (CMOS: pulled high)
	int si  = 0;

	enum { PORT_O = 0, PORT_P = 1, PORT_R = 2, PORT_SO = 3, PORT_D = 4 };
	struct wrec { u8 kind; u8 idx; u16 val; };
	wrec     writes[64];
	unsigned n_writes = 0;
	bool     overflow = false;

	shim_host *host = nullptr;   // ALPHA-8201 wrapper, when running the wrapper suite

	void clear_writes() { n_writes = 0; overflow = false; }
	void log(u8 kind, u8 idx, u8 val)
	{
		if (n_writes < (sizeof(writes) / sizeof(writes[0]))) writes[n_writes++] = { kind, idx, val };
		else overflow = true;
	}
};

// A wrapper device (ALPHA-8201) can claim the MCU's R0-R3 / D callbacks. When
// set, the shim devcbs route to it instead of the flat r_in[]/d_in vectors, so
// MAME's alpha8201.cpp receives exactly the calls MAME's devcb binding would make.
// The active port context. The oracle points this at its own instance.
inline shim_ports *&shim_port_ctx() { static shim_ports *p = nullptr; return p; }

class shim_space
{
public:
	void bind(shim_memory *mem, u8 *store, u32 mask, bool log)
	{
		m_mem = mem; m_store = store; m_mask = mask; m_log = log;
	}

	u32 addrmask() const { return m_mask; }

	// HMCS40's AS_PROGRAM is word-addressed (16-bit data, -1 addrshift), so
	// the oracle binds a separate u16 store for it.
	void bind_words(u16 *w, u32 wmask) { m_wstore = w; m_wmask = wmask; }
	u16  read_word(offs_t a) const { return m_wstore ? m_wstore[a & m_wmask] : 0; }
	void write_word(offs_t a, u16 v) { if (m_wstore) m_wstore[a & m_wmask] = v; }

	// HMCS44 data_160x4 (hmcs40.cpp:350-357) is 160 nibbles in a 256-byte
	// space, with 0x40-0x4f and 0xc0-0xcf each mirrored over 0x30. The shim's
	// address_map is inert, so the fold is applied here instead.
	void set_fold_160x4(bool on) { m_fold = on; }
	offs_t fold(offs_t a) const
	{
		if (!m_fold) return a & m_mask;
		a &= 0xff;
		if (a < 0x80) return a;                    // 0x00-0x7f direct (128)
		if (a < 0xc0) return 0x80 | (a & 0x0f);    // 0x80-0x8f mirror 0x30 (16)
		return 0xc0 | (a & 0x0f);                  // 0xc0-0xcf mirror 0x30 (16)
	}
	u8   read_byte(offs_t a) const { return m_store[fold(a)]; }
	void write_byte(offs_t a, u8 v)
	{
		m_store[fold(a)] = v;
		if (m_log) m_mem->log_write(u8(fold(a)), v);
	}

	const shim_space &space() const { return *this; }

	template <typename T> void cache(T &t)    { t.bind(m_mem, m_store, m_mask, m_log); t.bind_words(m_wstore, m_wmask); }
	template <typename T> void specific(T &t) { t.bind(m_mem, m_store, m_mask, m_log); t.bind_words(m_wstore, m_wmask); }

private:
	bool         m_fold  = false;
	u16         *m_wstore = nullptr;
	u32          m_wmask  = 0;
	shim_memory *m_mem   = nullptr;
	u8          *m_store = nullptr;
	u32          m_mask  = 0;
	bool         m_log   = false;
};

using address_space = shim_space;

template <int AddrBits, int DataWidth, int AddrShift, endianness_t Endian>
struct memory_access
{
	using specific = shim_space;
	using cache    = shim_space;
};

// address_map is only exercised by the data_Nbit/program_Nbit config helpers,
// which never run in the suite (the oracle installs memory directly).
class address_map_entry
{
public:
	address_map_entry &ram() { return *this; }
	address_map_entry &rom() { return *this; }
	address_map_entry &mirror(offs_t) { return *this; }
};

class address_map
{
public:
	address_map_entry operator()(offs_t, offs_t) { return address_map_entry(); }
};

class address_map_constructor
{
public:
	address_map_constructor() = default;
	template <typename... A> address_map_constructor(A &&...) { }
};

class address_space_config
{
public:
	address_space_config() = default;
	address_space_config(const char *, endianness_t, int, int, int) { }
	address_space_config(const char *, endianness_t, int, int, int, address_map_constructor) { }
};

using space_config_vector = std::vector<std::pair<int, const address_space_config *>>;

class device_memory_interface
{
public:
	using space_config_vector = ::space_config_vector;
};

enum { AS_PROGRAM = 0, AS_DATA = 1, AS_IO = 2, AS_OPCODES = 3 };

// device_add_mconfig does `dev->read_r<0>().set(FUNC(...))`; bind() returns this.
// device_add_mconfig does `dev->read_r<0>().set(FUNC(alpha_8201_device::mcu_data_r))`.
// FUNC now yields a real pointer-to-member, taken INSIDE the owning class (which has
// access), so the suite can call those private handlers later without a
// `#define private public` hack -- access control applies where the address is taken.
template <typename C> struct shim_cb
{
	static inline u8   (C::*rd)(offs_t)     = nullptr;
	static inline void (C::*wr)(offs_t, u8) = nullptr;
	static inline void (C::*wd)(u16)        = nullptr;
};

struct shim_binder
{
	template <typename C> shim_binder &set(u8   (C::*f)(offs_t))     { shim_cb<C>::rd = f; return *this; }
	template <typename C> shim_binder &set(void (C::*f)(offs_t, u8)) { shim_cb<C>::wr = f; return *this; }
	template <typename C> shim_binder &set(void (C::*f)(u16))        { shim_cb<C>::wd = f; return *this; }
	template <typename... A> shim_binder &set(A &&...) { return *this; }
	template <typename... A> shim_binder &append(A &&...) { return *this; }
};

// ------------------------------------------------------------------- devcb

class devcb_read8
{
public:
	template <typename Owner> devcb_read8(Owner &, u8 defval = 0) : m_defval(defval) { }

	// scalar read8 is only m_read_k
	u8 operator()() const
	{
		shim_ports *p = shim_port_ctx();
		return p ? p->k : m_defval;
	}
	shim_binder bind() { return shim_binder(); }

	template <unsigned N> class array
	{
	public:
		template <typename Owner> array(Owner &, u8 defval = 0) : m_defval(defval) { }
		class entry
		{
		public:
			entry(unsigned i, u8 d) : m_i(i), m_defval(d) { }
			u8 operator()() const
			{
				shim_ports *p = shim_port_ctx();
				return p ? p->r_in[m_i & 7] : m_defval;
			}
			// hmcs40.cpp:390 calls m_read_r[index](index)
			u8 operator()(offs_t) const
			{
				shim_ports *p = shim_port_ctx();
				if (!p) return m_defval;
				if (p->host && (m_i & 7) < 2) return p->host->host_rd_r(m_i & 7);
				return p->r_in[m_i & 7];
			}
			shim_binder bind() { return shim_binder(); }
		private:
			unsigned m_i; u8 m_defval;
		};
		entry operator[](unsigned i) const { return entry(i, m_defval); }
	private:
		u8 m_defval;
	};

private:
	u8 m_defval;
};

class devcb_write8
{
public:
	template <typename Owner> explicit devcb_write8(Owner &) { }

	// 3-arg form = the O port (write_pla)
	void operator()(offs_t, u8 data, u8 = 0xff) const
	{
		if (shim_ports *p = shim_port_ctx()) p->log(shim_ports::PORT_O, 0, data & 0xff);
	}
	// 1-arg form = the P port
	void operator()(u8 data) const
	{
		if (shim_ports *p = shim_port_ctx()) p->log(shim_ports::PORT_P, 0, data & 0x0f);
	}
	shim_binder bind() { return shim_binder(); }

	template <unsigned N> class array
	{
	public:
		template <typename Owner> explicit array(Owner &) { }
		class entry
		{
		public:
			explicit entry(unsigned i) : m_i(i) { }
			void operator()(u8 data) const
			{
				if (shim_ports *p = shim_port_ctx())
					p->log(shim_ports::PORT_R, u8(m_i & 7), data & 0x0f);
			}
			// hmcs40.cpp:403 calls m_write_r[index](index, data)
			void operator()(offs_t, u8 data, u8 = 0xff) const
			{
				shim_ports *p = shim_port_ctx();
				if (!p) return;
				p->log(shim_ports::PORT_R, u8(m_i & 7), data & 0x0f);
				if (p->host && (m_i & 7) < 4) p->host->host_wr_r(m_i & 7, data & 0x0f);
			}
			shim_binder bind() { return shim_binder(); }
		private:
			unsigned m_i;
		};
		entry operator[](unsigned i) const { return entry(i); }
	};
};

// HMCS40's D port is 16 bits wide (hmcs40.h:187-188).
class devcb_read16
{
public:
	template <typename Owner> devcb_read16(Owner &, u16 defval = 0xffff) : m_defval(defval) { }
	u16 operator()() const
	{
		shim_ports *p = shim_port_ctx();
		return p ? p->d_in : m_defval;
	}
	// hmcs40.cpp:409 calls m_read_d(0, 1 << index)
	u16 operator()(offs_t, u16 = 0xffff) const
	{
		shim_ports *p = shim_port_ctx();
		return p ? p->d_in : m_defval;
	}
	shim_binder bind() { return shim_binder(); }
private:
	u16 m_defval;
};

class devcb_write16
{
public:
	template <typename Owner> explicit devcb_write16(Owner &) { }
	// hmcs40.cpp:381 reset_io() calls m_write_d(m_polarity)
	void operator()(u16 data) const
	{
		shim_ports *p = shim_port_ctx();
		if (!p) return;
		p->log(shim_ports::PORT_D, 0, data);
		if (p->host) p->host->host_wr_d(data);
	}
	// hmcs40.cpp:423 write_d() calls m_write_d(0, m_d, mask)
	void operator()(offs_t, u16 data, u16 = 0xffff) const
	{
		shim_ports *p = shim_port_ctx();
		if (!p) return;
		p->log(shim_ports::PORT_D, 0, data);
		if (p->host) p->host->host_wr_d(data);
	}
	shim_binder bind() { return shim_binder(); }
};

class devcb_read_line
{
public:
	template <typename Owner> devcb_read_line(Owner &, int defval = 0) : m_defval(defval) { }
	int operator()() const
	{
		shim_ports *p = shim_port_ctx();
		return p ? p->si : m_defval;
	}
	shim_binder bind() { return shim_binder(); }
private:
	int m_defval;
};

class devcb_write_line
{
public:
	template <typename Owner> explicit devcb_write_line(Owner &) { }
	void operator()(int state) const
	{
		if (shim_ports *p = shim_port_ctx()) p->log(shim_ports::PORT_SO, 0, u8(state & 1));
	}
	shim_binder bind() { return shim_binder(); }
};

// ------------------------------------------------------------------ timers
// The serial engine is out of scope for the suite (see README); the timer is
// allocated but never fires, so serial-dependent opcodes are excluded rather
// than compared against a fabricated schedule.

struct attotime
{
	u64 ticks = 0;
	bool never_flag = false;
	static attotime from_hz(double)  { return attotime{ 0, false }; }
	static const attotime never;
	attotime() = default;
	attotime(u64 a, u64 b) : ticks(b) { (void)a; }
};
inline const attotime attotime::never = attotime{ 0, true };

class emu_timer
{
public:
	void adjust(attotime, int = 0, attotime = attotime()) { }
};

#define TIMER_CALLBACK_MEMBER(name) void name(s32 param)

// ------------------------------------------------------------- device state
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2, STATE_GENFLAGS = -3 };

class device_state_entry
{
public:
	explicit device_state_entry(int index) : m_index(index) { }
	int index() const { return m_index; }

	device_state_entry &mask(u64)               { return *this; }
	device_state_entry &formatstr(const char *) { return *this; }
	device_state_entry &noshow()                { return *this; }
	device_state_entry &callimport()            { return *this; }
	device_state_entry &callexport()            { return *this; }

private:
	int m_index;
};

constexpr int CLEAR_LINE  = 0;
constexpr int ASSERT_LINE = 1;
constexpr int HOLD_LINE   = 2;

// ---- the save_item capture trick (see header comment) ----------------------
struct shim_named
{
	const char *name;
	void       *ptr;
	size_t      size;
};
template <typename T>
inline shim_named shim_make_named(const char *n, T *p) { return shim_named{ n, (void *)p, sizeof(T) }; }

#define NAME(x) shim_make_named(#x, &(x))

// ------------------------------------------------------------- device_t/cpu

#define DERIVED_CLOCK(num, den) (0u)

inline void *&shim_last_reqdev() { static void *p = nullptr; return p; }

template <typename T> struct required_device
{
	template <typename Owner> required_device(Owner &, const char *) { shim_last_reqdev() = this; }
	T  *m_dev = nullptr;
	T  *operator->() const { return m_dev; }
	T  &operator*()  const { return *m_dev; }
	operator T *()   const { return m_dev; }
};

template <typename T> struct shim_unique_clear;
template <typename T> struct shim_unique_clear<T[]>
{ using type = std::unique_ptr<T[]>; };
template <typename T>
inline typename shim_unique_clear<T>::type make_unique_clear(size_t n)
{
	using E = typename std::remove_extent<T>::type;
	auto p = std::unique_ptr<E[]>(new E[n]);
	memset(p.get(), 0, n * sizeof(E));
	return p;
}

class device_t
{
public:
	device_t() = default;
	template <typename... A> device_t(A &&...) { }
	const char *tag() const { return "shim"; }
	void save_item(const shim_named &) { }
	template <typename T> void save_item(const T &) { }
	template <typename... A> void save_pointer(A &&...) { }
	virtual void device_start() { }
	virtual void device_reset() { }
	virtual void device_add_mconfig(machine_config &) { }
	virtual ~device_t() = default;
	machine_config &machine() const { static machine_config m; return m; }
	template <typename... Args> void logerror(Args &&...) const { }
};

class cpu_device : public device_t
{
public:
	cpu_device(const machine_config &, device_type, const char *, device_t *, u32 clk)
		: m_shim_clock(clk) { }

	// The oracle installs its backing store before calling device_start().
	void shim_install_memory(shim_memory *mem)
	{
		m_shim_mem = mem;
		m_shim_spaces[AS_PROGRAM].bind(mem, mem->prog, shim_memory::PROG_SIZE - 1, false);
		m_shim_spaces[AS_PROGRAM].bind_words(mem->wprog, shim_memory::PROG_SIZE - 1);
		m_shim_spaces[AS_DATA].bind(mem, mem->data, shim_memory::DATA_SIZE - 1, true);
	}
	shim_memory *shim_mem() const { return m_shim_mem; }

	address_space &space(int n)        { return m_shim_spaces[n]; }
	bool has_space(int n) const        { return n == AS_PROGRAM || n == AS_DATA; }
	bool has_configured_map(int) const { return false; }

	u32 clock() const { return m_shim_clock; }

	// --- stubs ----------------------------------------------------------
	void debugger_instruction_hook(offs_t) { }
	void debugger_wait_hook() { }
	u8   standard_irq_callback(int, offs_t) { return 0; }
	template <typename... A> emu_timer *timer_alloc(A &&...) { return &m_shim_timer; }

	// --- observability hooks --------------------------------------------
	// alpha8201.cpp calls m_mcu->set_input_line(0, ASSERT/CLEAR_LINE)
	void set_input_line(int line, int state) { execute_set_input(line, state); }

	void set_icountptr(int &ic) { m_shim_icount = &ic; }
	int *shim_icount() const { return m_shim_icount; }

	void save_item(const shim_named &s) { m_shim_saved.push_back(s); }
	template <typename T> void save_item(const T &) { }   // anything not wrapped in NAME()

	// name -> address map of the oracle's whole architectural state
	void *shim_find(const char *name, size_t *size = nullptr) const
	{
		for (const auto &s : m_shim_saved)
			if (!strcmp(s.name, name)) { if (size) *size = s.size; return s.ptr; }
		return nullptr;
	}

	template <typename T>
	device_state_entry &state_add(int index, const char *, T &)
	{
		m_state_entries.push_back(std::make_unique<device_state_entry>(index));
		return *m_state_entries.back();
	}

protected:
	virtual void device_start() { }
	virtual void device_reset() { }

	virtual u32  execute_min_cycles() const noexcept { return 1; }
	virtual u32  execute_max_cycles() const noexcept { return 1; }
	virtual bool execute_input_edge_triggered(int) const noexcept { return false; }
	virtual u64  execute_clocks_to_cycles(u64 c) const noexcept { return c; }
	virtual u64  execute_cycles_to_clocks(u64 c) const noexcept { return c; }
	virtual void execute_run() { }
	virtual void execute_set_input(int, int) { }

	virtual space_config_vector memory_space_config() const { return space_config_vector(); }
	virtual void state_string_export(const device_state_entry &, std::string &) const { }
	virtual void state_import(const device_state_entry &) { }
	virtual void state_export(const device_state_entry &) { }
	virtual std::unique_ptr<util::disasm_interface> create_disassembler() { return nullptr; }

private:
	shim_memory   *m_shim_mem    = nullptr;
	int           *m_shim_icount = nullptr;
	u32            m_shim_clock  = 0;
	emu_timer      m_shim_timer;
	address_space  m_shim_spaces[4];
	std::vector<shim_named> m_shim_saved;
	std::vector<std::unique_ptr<device_state_entry>> m_state_entries;
};

#endif // MAME_SHIM_EMU_H
