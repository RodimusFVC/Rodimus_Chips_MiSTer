#!/usr/bin/env python3
# gen_ref.py -- builds verify/m68705_ref.h from MAME's own source (verify/mame/: m6805.cpp, m6805.h, m6805defs.h,
# 6805ops.hxx, m68705.cpp, m68705.h).
#
# The device logic is NOT retyped.  Taken verbatim from the copied files:
#   * the class declarations m6805_base_device (m6805.h), m6805_timer, m6805_hmos_device, m68705_device,
#     m68705p_device, m68705p3_device, m68705p5_device, m68705u_device, m68705r_device, m68705r3_device (m68705.h),
#     only lines that need MAME's framework removed
#     (disassembler, debugger state export, nvram, ROM region definitions, devcb bind helpers);
#   * m6805defs.h (macros, rm16 / push / pull helpers), the opcode / cycle tables and every function of
#     m6805_base_device in m6805.cpp, all of 6805ops.hxx, and every function of the classes above in m68705.cpp
#     (constructors, internal_map, port / timer / PCR / EPROM handlers, interrupt, execute_set_input, resets, starts);
#   * the enums M6805_VECTOR_* / M6805_INT_MASK (m68705.cpp) and the line #defines.
# Hand-written here (SHIM_HEAD / SHIM_TAIL): the few framework types the verbatim code names (cpu_device,
# address_map, memory_access, devcb, required_region_ptr ...), with set_input_line() queuing events the way
# diexec.cpp does (applied after the running iteration, see README), and step() = one iteration of
# m6805_base_device::execute_run() (checked against it below).
#
# usage: python3 -B -I gen_ref.py <mame dir> <out header>
import re, sys, os, hashlib

mame, out = sys.argv[1], sys.argv[2]
def rd(n):
    return open(os.path.join(mame, n)).read()
src_cpp  = rd('m6805.cpp')
src_h    = rd('m6805.h')
src_defs = rd('m6805defs.h')
src_ops  = rd('6805ops.hxx')
src_hcpp = rd('m68705.cpp')
src_hh   = rd('m68705.h')

# ---------------------------------------------------------------- class declarations
def cut_class(src, name):
    m = re.search(r'^class %s\b[^\n]*\n\{\n.*?^\};\n' % name, src, re.S | re.M)
    assert m, name
    return m.group(0)

DROP_LINE = ('create_disassembler', 'state_string_export', 'memory_space_config', 'execute_min_cycles',
             'execute_max_cycles', 'execute_clocks_to_cycles', 'execute_cycles_to_clocks', 'execute_run()',
             'execute_input_edge_triggered', 'device_rom_region', 'nvram_default', 'nvram_read', 'nvram_write', '.bind()', 'parent_rom_device_type')

def clean_decl(txt):
    keep = []
    for ln in txt.split('\n'):
        if any(t in ln for t in DROP_LINE):
            continue
        ln = re.sub(r'\boverride\b', '', ln)
        ln = ln.replace('ATTR_COLD', '')
        ln = ln.replace('protected:', 'public:').replace('private:', 'public:')
        keep.append(ln)
    return '\n'.join(keep)

classes = clean_decl(cut_class(src_h, 'm6805_base_device')) + '\n'
for c in ('m6805_timer', 'm6805_hmos_device', 'm68705_device', 'm68705p_device', 'm68705p3_device', 'm68705p5_device',
          'm68705u_device', 'm68705r_device', 'm68705r3_device'):
    classes += clean_decl(cut_class(src_hh, c)) + '\n'

# line #defines and the vector enum
defines = '\n'.join(re.findall(r'^#define M6805_IRQ_LINE\s.*$', src_h, re.M)) + '\n'
defines += '\n'.join(re.findall(r'^#define (?:M6805_INT_TIMER|M68705_\w+_LINE|M68705_INT_TIMER)\s.*$', src_hh, re.M)) + '\n'
vec_enum = re.search(r'^enum : u16 \{\n\tM68705_VECTOR_BOOTSTRAP.*?\n\};\n\nconstexpr u16 M6805_INT_MASK\s*=\s*0x03;\n',
                     src_hcpp, re.S | re.M).group(0)

# ---------------------------------------------------------------- m6805defs.h body
d0 = src_defs.index('#define SP_MASK')
d1 = src_defs.rindex('#endif')
defs_body = src_defs[d0:d1]

# ---------------------------------------------------------------- opcode / cycle tables (m6805.cpp)
t0 = src_cpp.index('#define OP(name)')
t1 = src_cpp.index('#undef XX')
tables = src_cpp[t0:t1] + '#undef XX\n'

# ---------------------------------------------------------------- functions
FUNC = re.compile(r'^(?P<head>(?:template ?<[^>\n]*>\s*)?(?:[A-Za-z_][\w:<>,\s\*&]*?\s+)?'
                  r'(?P<cls>\w+)::(?P<name>~?\w+)\s*\((?:[^()]|\([^()]*\))*\)[^\n{;]*(?:\n\t[:,][^\n]*)*)\n\{\n'
                  r'(?P<body>.*?)^\}\n', re.S | re.M)
KEEP_CLS = {'m6805_base_device', 'm6805_hmos_device', 'm68705_device', 'm68705p_device', 'm68705p3_device',
            'm68705p5_device', 'm6805_timer', 'm68705u_device', 'm68705r_device', 'm68705r3_device'}
SKIP = {'create_disassembler', 'state_string_export', 'memory_space_config', 'execute_min_cycles', 'execute_max_cycles',
        'execute_clocks_to_cycles', 'execute_cycles_to_clocks', 'execute_run', 'device_rom_region', 'nvram_default',
        'nvram_read', 'nvram_write'}

def funcs_of(src):
    res = []
    for m in FUNC.finditer(src):
        if m.group('cls') not in KEEP_CLS or m.group('name') in SKIP:
            continue
        head = m.group('head')
        if head.startswith('template'):
            text = head + '\n{\n' + m.group('body') + '}\n'
            text = re.sub(r'^(template ?<[^>\n]*>\s*)', r'\1inline ', text)
        else:
            text = 'inline ' + head + '\n{\n' + m.group('body') + '}\n'
        res.append((m.group('cls'), m.group('name'), text))
    return res

f_cpp = funcs_of(src_cpp)
f_hcpp = funcs_of(src_hcpp)
names_cpp = sorted(set('%s::%s' % (c, n) for c, n, _ in f_cpp))
names_hcpp = sorted(set('%s::%s' % (c, n) for c, n, _ in f_hcpp))
for need in ('m6805_base_device::device_reset', 'm6805_base_device::interrupt', 'm6805_base_device::execute_set_input',
             'm6805_base_device::m6805_base_device', 'm6805_base_device::device_start', 'm6805_base_device::test_il'):
    assert need in names_cpp, need
for need in ('m6805_hmos_device::interrupt', 'm6805_hmos_device::execute_set_input', 'm6805_hmos_device::burn_cycles',
             'm6805_hmos_device::device_reset', 'm6805_hmos_device::internal_map', 'm6805_hmos_device::port_r',
             'm6805_hmos_device::port_latch_w', 'm6805_hmos_device::port_ddr_w', 'm6805_hmos_device::port_cb_w',
             'm68705_device::device_reset', 'm68705_device::device_start', 'm68705_device::execute_set_input',
             'm68705_device::pcr_w', 'm68705_device::pcr_r', 'm68705_device::eprom_r', 'm68705_device::eprom_w',
             'm68705_device::internal_map', 'm68705p_device::internal_map', 'm68705p_device::m68705p_device',
             'm68705p5_device::get_mask_options', 'm68705p3_device::get_mask_options',
             'm6805_timer::tcr_w', 'm6805_timer::update', 'm6805_timer::timer_w',
             'm6805_hmos_device::acr_r', 'm6805_hmos_device::acr_w', 'm6805_hmos_device::arr_r',
             'm68705u_device::internal_map', 'm68705u_device::m68705u_device', 'm68705r_device::internal_map',
             'm68705r_device::m68705r_device', 'm68705r3_device::m68705r3_device', 'm68705r3_device::get_mask_options'):
    assert need in names_hcpp, need

# ---------------------------------------------------------------- execute_run -> step()
er = re.search(r'^void m6805_base_device::execute_run\(\)\n\{\n(?P<pre>.*?)\n\tdo\n\t\{\n(?P<body>.*?)\n\t\}\n\twhile \(m_icount > 0\);\n\}\n',
               src_cpp, re.S | re.M)
assert er, 'execute_run shape changed'
pre, body = er.group('pre'), er.group('body')
for needle in ('if (m_pending_interrupts != 0)', 'interrupt();', 'rdop<false>(PC++)', '(this->*m_params.m_ops[ireg])();',
               'm_icount -= m_params.m_cycles[ireg];', 'burn_cycles(m_params.m_cycles[ireg]);'):
    assert needle in body, needle
assert 'S = SP_ADJUST( S );' in pre
step_body = pre.strip() + '\n' + body.replace('\t\t', '\t')
step_body = step_body.replace('u8 const ireg =', 'u8 const ireg = m_last_ireg =')

md5s = ' '.join('%s %s' % (n, hashlib.md5(open(os.path.join(mame, n), 'rb').read()).hexdigest()[:8])
                for n in ('m6805.cpp', 'm6805.h', 'm6805defs.h', '6805ops.hxx', 'm68705.cpp', 'm68705.h'))

SHIM_HEAD = r'''// m68705_ref.h -- GENERATED by gen_ref.py from MAME's m6805 sources (verify/mame).  Do not edit; rerun gen_ref.py.
// Reference model for the mc68705p3 lockstep bench: MAME's m68705p5_device / m68705p3_device / m68705r3_device, compiled standalone.
// MAME source: license BSD-3-Clause; copyright-holders Aaron Giles, Vas Crabb (m6805.*, 6805ops.hxx),
// Aaron Giles (m6805defs.h), Vas Crabb (m68705.*).
// @@MD5@@
//
// Between the VERBATIM markers: MAME's text (class declarations with framework-only lines removed, function bodies
// cut out by pattern and `inline` prefixed, 6805ops.hxx and m6805defs.h whole).  Outside them: the shim.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <functional>
#include <algorithm>
#include <iterator>
#include <memory>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef uint32_t offs_t;

template <typename T> static inline constexpr unsigned BIT(T x, unsigned n) { return (x >> n) & 1; }

// logging: off
#define VERBOSE 0
#define LOG_GENERAL (1U << 0)
#define LOG_INT     (1U << 1)
#define LOG_IOPORT  (1U << 2)
#define LOG_TIMER   (1U << 3)
#define LOG_EPROM   (1U << 4)
#define LOG_AD      (1U << 5)
#define LOG(...)        ((void)0)
#define LOGINT(...)     ((void)0)
#define LOGIOPORT(...)  ((void)0)
#define LOGTIMER(...)   ((void)0)
#define LOGEPROM(...)   ((void)0)
#define LOGAD(...)      ((void)0)

#define NAME(x) x
#define FUNC(x) &x
#define DEVICE_SELF ""
#define ATTR_COLD
#define DECLARE_ENUM_BITWISE_OPERATORS(x)

enum { CLEAR_LINE = 0, ASSERT_LINE = 1, HOLD_LINE = 2 };
enum endianness_t { ENDIANNESS_LITTLE = 0, ENDIANNESS_BIG = 1 };
enum { AS_PROGRAM = 0 };
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2, STATE_GENFLAGS = -3 };

union PAIR
{
	struct { u8 l, h, h2, h3; } b;
	struct { u16 l, h; } w;
	struct { s8 l, h, h2, h3; } sb;
	struct { s16 l, h; } sw;
	u32 d;
	s32 sd;
};

struct emu_fatalerror { template <typename... T> emu_fatalerror(T &&...) {} };
template <typename... T> [[noreturn]] static inline void fatalerror(T &&...) { fprintf(stderr, "fatalerror\n"); abort(); }
namespace util { template <typename... T> std::string string_format(T &&...) { return std::string(); } }

struct machine_config {};
typedef int device_type;
static constexpr device_type M68705P3 = 1, M68705P5 = 2, M68705R3 = 3;

class device_t { public: virtual ~device_t() {} };

// address map: MAME's internal_map() functions run verbatim against this recorder
struct address_map_entry {
	offs_t start = 0, end = 0;
	std::function<u8(offs_t)> rd;            // offset within the entry
	std::function<void(offs_t, u8)> wr;
	bool is_ram = false, is_rom = false;
	std::string region_tag; offs_t region_off = 0;
	device_t *owner = nullptr;
	template <class C> address_map_entry &rw(u8 (C::*r)(), void (C::*w)(u8)) {
		C *o = static_cast<C *>(owner); rd = [o, r](offs_t) { return (o->*r)(); }; wr = [o, w](offs_t, u8 d) { (o->*w)(d); }; return *this; }
	template <class C> address_map_entry &rw(u8 (C::*r)(offs_t), void (C::*w)(offs_t, u8)) {
		C *o = static_cast<C *>(owner); rd = [o, r](offs_t a) { return (o->*r)(a); }; wr = [o, w](offs_t a, u8 d) { (o->*w)(a, d); }; return *this; }
	template <class C> address_map_entry &w(void (C::*w_)(u8)) {
		C *o = static_cast<C *>(owner); wr = [o, w_](offs_t, u8 d) { (o->*w_)(d); }; return *this; }
	template <class C> address_map_entry &r(u8 (C::*r_)()) {
		C *o = static_cast<C *>(owner); rd = [o, r_](offs_t) { return (o->*r_)(); }; return *this; }
	template <class R, class W> address_map_entry &lrw8(R r_, W w_) {
		rd = [r_](offs_t) { return (u8)r_(); }; wr = [w_](offs_t, u8 d) { w_(d); }; return *this; }
	address_map_entry &ram() { is_ram = true; return *this; }
	address_map_entry &rom() { is_rom = true; return *this; }
	address_map_entry &region(const char *tag, offs_t off) { region_tag = tag; region_off = off; return *this; }
};
struct address_map {
	std::vector<address_map_entry> entries;
	bool unmap_high = false;
	device_t *owner = nullptr;
	int m_spacenum = AS_PROGRAM;
	void unmap_value_high() { unmap_high = true; }
	address_map_entry &operator()(offs_t s, offs_t e) {
		entries.emplace_back(); entries.back().start = s; entries.back().end = e; entries.back().owner = owner; return entries.back(); }
};
struct address_map_constructor {
	std::function<void(address_map &)> f;
	address_map_constructor() {}
	template <class C> address_map_constructor(void (C::*m)(address_map &), C *o) : f([o, m](address_map &map) { (o->*m)(map); }) {}
};
struct address_space_config {
	address_map_constructor m_internal_map;
	address_space_config(const char *, endianness_t, int, int) {}
	address_space_config(const char *, endianness_t, int, int, int, address_map_constructor m) : m_internal_map(m) {}
};

// memory accessors: every access goes through the device's map
struct mem_bus { virtual u8 bus_rd(offs_t a) = 0; virtual void bus_wr(offs_t a, u8 d) = 0; virtual ~mem_bus() {} };
template <int H, int W, int S, endianness_t E> struct memory_access {
	struct cache { mem_bus *bus = nullptr; u8 read_byte(offs_t a) { return bus->bus_rd(a); } };
	struct specific { mem_bus *bus = nullptr; u8 read_byte(offs_t a) { return bus->bus_rd(a); } void write_byte(offs_t a, u8 d) { bus->bus_wr(a, d); } };
};

// device callbacks
struct devcb_read8 {
	std::function<u8(offs_t, u8)> f; u8 dflt = 0xff;
	bool isunset() const { return !f; }
	u8 operator()(offs_t o = 0, u8 mask = 0xff) { return f ? f(o, mask) : dflt; }
	template <unsigned N> struct array {
		devcb_read8 e[N];
		array(device_t &, u8 d) { for (auto &x : e) x.dflt = d; }
		devcb_read8 &operator[](std::size_t i) { return e[i]; }
	};
};
struct devcb_write8 {
	std::function<void(offs_t, u8, u8)> f;
	void operator()(offs_t o, u8 d, u8 mask = 0xff) { if (f) f(o, d, mask); }
	template <unsigned N> struct array {
		devcb_write8 e[N];
		array(device_t &) {}
		devcb_write8 &operator[](std::size_t i) { return e[i]; }
	};
};
template <typename T> struct required_region_ptr {
	std::vector<T> store;
	required_region_ptr(device_t &, const char *) : store(0x1000, T(0)) {}   // 4K: the R3 user EPROM
	T &operator[](std::size_t i) const { return const_cast<T &>(store[i]); }
	std::size_t bytes() const { return store.size() * sizeof(T); }
};
class device_nvram_interface { public: device_nvram_interface(machine_config const &, device_t &) {} virtual ~device_nvram_interface() {} };

struct state_entry_stub {
	template <typename... T> state_entry_stub &mask(T &&...) { return *this; }
	template <typename... T> state_entry_stub &formatstr(T &&...) { return *this; }
	state_entry_stub &noshow() { return *this; }
	state_entry_stub &callimport() { return *this; }
	state_entry_stub &callexport() { return *this; }
};
struct space_stub { template <typename T> void cache(T &) {} template <typename T> void specific(T &) {} };

// cpu_device: what the verbatim code uses of MAME's device / execute interfaces
class cpu_device : public device_t, public mem_bus
{
public:
	cpu_device(machine_config const &, device_type, const char *, device_t *, u32) {}
	virtual void execute_set_input(int inputnum, int state) = 0;
	virtual void device_start() = 0;
	virtual void device_reset() = 0;

	// set_input_line(): queued, applied (in order) after the running execute_run() iteration -- what diexec.cpp's
	// set_state_synced() / empty_event_queue() amount to for an input the device raises on itself (the queue timer
	// aborts the timeslice; the loop ends after the current iteration).  HOLD_LINE / ASSERT_LINE both apply ASSERT.
	struct line_ev { int line, state; };
	std::vector<line_ev> m_input_queue;
	void set_input_line(int line, int state) { m_input_queue.push_back({line, state}); }
	void flush_input_queue() {
		std::vector<line_ev> q; q.swap(m_input_queue);
		for (auto &e : q) execute_set_input(e.line, e.state == CLEAR_LINE ? CLEAR_LINE : ASSERT_LINE);
	}

	int standard_irq_callback(int, offs_t) { return 0; }
	void debugger_instruction_hook(offs_t) {}
	template <typename... T> void logerror(T &&...) const {}
	template <typename... T> void save_item(T &&...) {}
	template <typename... T> state_entry_stub state_add(T &&...) { return state_entry_stub(); }
	space_stub space(int) { return space_stub(); }
	void set_icountptr(int &) {}
	const char *tag() const { return ":mcu"; }
	bool configured() const { return false; }
	bool started() const { return false; }

	// the bus: an address -> handler table built from internal_map()
	offs_t m_bus_mask = 0x7ff;
	std::vector<std::function<u8()>> m_rd_tab;
	std::vector<std::function<void(u8)>> m_wr_tab;
	std::vector<std::shared_ptr<std::vector<u8>>> m_ram_blocks;
	std::map<std::string, std::vector<u8>> m_regions;
	bool m_unmap_high = false;
	std::function<void(offs_t, u8)> m_wr_hook;
	u8 bus_rd(offs_t a) override { a &= m_bus_mask; return m_rd_tab[a] ? m_rd_tab[a]() : (m_unmap_high ? 0xff : 0x00); }
	void bus_wr(offs_t a, u8 d) override { a &= m_bus_mask; if (m_wr_hook) m_wr_hook(a, d); if (m_wr_tab[a]) m_wr_tab[a](d); }
	void build_bus(address_map &map) {
		m_rd_tab.assign(m_bus_mask + 1, nullptr); m_wr_tab.assign(m_bus_mask + 1, nullptr);
		m_unmap_high = map.unmap_high;
		for (auto &e : map.entries) {
			std::shared_ptr<std::vector<u8>> blk;
			if (e.is_ram) { blk = std::make_shared<std::vector<u8>>(e.end - e.start + 1, 0); m_ram_blocks.push_back(blk); }
			for (offs_t a = e.start; a <= e.end; a++) {
				offs_t off = a - e.start;
				if (e.is_ram) { m_rd_tab[a] = [blk, off]() { return (*blk)[off]; }; m_wr_tab[a] = [blk, off](u8 d) { (*blk)[off] = d; }; }
				else if (e.is_rom) { std::string t = e.region_tag; offs_t ro = e.region_off + off;
					m_rd_tab[a] = [this, t, ro]() { auto &v = m_regions[t]; return ro < v.size() ? v[ro] : (u8)0; }; m_wr_tab[a] = nullptr; }
				else { auto r = e.rd; auto w = e.wr;
					m_rd_tab[a] = r ? std::function<u8()>([r, off]() { return r(off); }) : nullptr;
					m_wr_tab[a] = w ? std::function<void(u8)>([w, off](u8 d) { w(off, d); }) : nullptr; }
			}
		}
	}
};

@@DEFINES@@
namespace {
@@VECENUM@@
} // anonymous namespace

// ============================ VERBATIM from MAME ============================
'''

SHIM_TAIL = r'''
// ============================ end VERBATIM ============================

// the reference device: MAME's M68705P5 (Taito SJ), M68705P3 (Qix) or M68705R3 (Captain X) plus the bench hooks
template <class DEV>
class m68705_ref : public DEV
{
public:
	struct wr_ev { u16 a; u8 d; long long cyc; };
	long long cyc_base = 0;
	u8 m_last_ireg = 0;
	std::vector<wr_ev> wlog;

	m68705_ref() : DEV(machine_config(), ":mcu", nullptr, 3000000) {}

	// power-on: map, device_start(), then the bench calls power_up() after filling the EPROM image
	void power_up() {
		this->m_cprogram13.bus = this; this->m_program13.bus = this; this->m_cprogram16.bus = this; this->m_program16.bus = this;
		this->m_bus_mask = (1u << this->m_params.m_addr_width) - 1;
		address_map map; map.owner = this;
		this->m_program_config.m_internal_map.f(map);
		this->build_bus(map);
		this->m_wr_hook = [this](offs_t a, u8 d) { wlog.push_back({(u16)a, d, cyc_now()}); };
		this->device_start();
	}
	long long cyc_now() const { return cyc_base - (long long)this->m_icount; }
	std::vector<u8> &ram() { return *this->m_ram_blocks.at(0); }     // $010-$07F
	u8 *user_rom() { return this->get_user_rom(); }

	// one iteration of execute_run(), then the queued input-line events
	void step()
	{
		auto &m_pc = this->m_pc; auto &m_s = this->m_s; auto &m_params = this->m_params; auto &m_icount = this->m_icount;
		auto &m_pending_interrupts = this->m_pending_interrupts;
		(void)m_pc; (void)m_s;
@@STEP@@
		this->flush_input_queue();
	}
	void interrupt() override { DEV::interrupt(); }
	template <bool big> unsigned rdop(u32 addr) { return DEV::template rdop<big>(addr); }
	void burn_cycles(unsigned count) override { DEV::burn_cycles(count); }
	void debugger_instruction_hook(offs_t a) { DEV::debugger_instruction_hook(a); }
};

#undef SP_MASK
#undef SP_LOW
#undef PC
#undef S
#undef A
#undef X
#undef CC
#undef EAD
#undef EA
#undef SIGNED
#undef DIRECT
#undef IMM8
#undef EXTENDED
#undef INDEXED
#undef INDEXED1
#undef INDEXED2
#undef SEC
#undef CLC
#undef SEZ
#undef CLZ
#undef SEN
#undef CLN
#undef SEH
#undef CLH
#undef SEI
#undef CLI
#undef ARGADDR
#undef DIRBYTE
#undef EXTBYTE
#undef IDXBYTE
#undef IDX1BYTE
#undef IDX2BYTE
#undef ARGBYTE
#undef BRANCH
#undef SP_INC
#undef SP_DEC
#undef SP_ADJUST
'''

text = SHIM_HEAD.replace('@@MD5@@', 'md5: ' + md5s).replace('@@DEFINES@@', defines).replace('@@VECENUM@@', vec_enum)
text += classes + '\n'
text += '// ---- m6805defs.h ----\n' + defs_body + '\n'
text += '// ---- m6805.cpp: tables ----\n' + tables + '\n'
text += '// ---- m6805.cpp: functions ----\n'
for c, n, t in f_cpp:
    text += t + '\n'
text += '// ---- 6805ops.hxx ----\n' + src_ops + '\n'
text += '// ---- m68705.cpp: functions ----\n'
for c, n, t in f_hcpp:
    text += t + '\n'
text += SHIM_TAIL.replace('@@STEP@@', '\t\t' + step_body.replace('\n', '\n\t\t'))
open(out, 'w').write(text)
print('wrote %s: %d lines; m6805.cpp functions %d, m68705.cpp functions %d' % (out, text.count('\n'), len(f_cpp), len(f_hcpp)))
print('  m6805.cpp :', ', '.join(names_cpp))
print('  m68705.cpp:', ', '.join(names_hcpp))
