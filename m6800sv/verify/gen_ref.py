#!/usr/bin/env python3
# gen_ref.py -- builds verify/m6800_ref.h from MAME's own source (verify/mame/: m6800.cpp, m6800.h, 6800ops.hxx,
# m6801.cpp, m6801.h).  The MAME disassembler (6800dasm.*) is not used.
#
# The device logic is NOT retyped.  Taken verbatim from the copied files:
#   * the enums / #defines in front of the first class of m6800.h and m6801.h, and every class declaration
#     (m6800_cpu_device, m6802, m6808, nsc8105; m6801, m6801u4, hd6801v0, m6803, m6803e, mc68120/1, hd6301,
#     hd6301v1, hd63701v0, hd6303r, hd6301x, hd6301x0, hd63701x0, hd6303x, hd6301y, hd6301y0, hd63701y0, hd6303y),
#     only lines that need MAME's framework removed (disassembler, debugger state export, nvram, validity check,
#     devcb bind helpers, execute_* clock/cycle overrides);
#   * the macro blocks of m6800.cpp (pPC .. BRANCH) and m6801.cpp (CT .. M6801_TX_STATE_*), all of 6800ops.hxx,
#     the cycle tables and opcode (insn) tables of both .cpp files, and every member function of the classes above
#     (constructors, internal maps, device_start / device_reset, execute_set_input, port / timer / SCI handlers,
#     interrupt logic) except the framework-only ones (see SKIP);
#   * `inline` is prefixed to the function and table definitions so the header can be included once per TU.
# Hand-written here (SHIM_HEAD / SHIM_TAIL): the few framework types the verbatim code names (cpu_device, address_map,
# memory_access, devcb, emu_timer, attotime, ...), set_input_line() queued like diexec.cpp (HALT / RESET handled the
# way diexec's empty_event_queue does), the bus (internal map over a bench-owned 64 KB array, every access logged), and
# step() = ONE iteration of m6800_cpu_device::execute_run() (pieces cut from it below, shape asserted).
#
# usage: python3 -B -I gen_ref.py <mame dir> <out header>
import re, sys, os, hashlib

mame, out = sys.argv[1], sys.argv[2]
def rd(n):
    return open(os.path.join(mame, n)).read()
c6800 = rd('m6800.cpp'); h6800 = rd('m6800.h'); ops = rd('6800ops.hxx')
c6801 = rd('m6801.cpp'); h6801 = rd('m6801.h')

# ---------------------------------------------------------------- headers: enums, class declarations
def cut_class(src, name):
    m = re.search(r'^class %s\b[^\n]*\n\{\n.*?^\};\n' % name, src, re.S | re.M)
    assert m, name
    return m.group(0)

DROP_LINE = ('create_disassembler', 'state_string_export', 'memory_space_config', 'execute_min_cycles',
             'execute_max_cycles', 'execute_clocks_to_cycles', 'execute_cycles_to_clocks', 'execute_run()',
             'execute_input_edge_triggered', 'nvram_default', 'nvram_read', 'nvram_write', '.bind()',
             'device_validity_check')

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

CLASSES_6800 = ['m6800_cpu_device', 'm6802_cpu_device', 'm6808_cpu_device', 'nsc8105_cpu_device']
CLASSES_6801 = ['m6801_cpu_device', 'm6801u4_cpu_device', 'hd6801v0_cpu_device', 'm6803_cpu_device',
                'm6803e_cpu_device', 'mc68120_device', 'mc68121_device', 'hd6301_cpu_device', 'hd6301v1_cpu_device',
                'hd63701v0_cpu_device', 'hd6303r_cpu_device', 'hd6301x_cpu_device', 'hd6301x0_cpu_device',
                'hd63701x0_cpu_device', 'hd6303x_cpu_device', 'hd6301y_cpu_device', 'hd6301y0_cpu_device',
                'hd63701y0_cpu_device', 'hd6303y_cpu_device']

enums = h6800[h6800.index('#pragma once\n') + len('#pragma once\n'):h6800.index('class m6800_cpu_device ')]
enums += h6801[h6801.index('#include "cpu/m6800/m6800.h"\n') + len('#include "cpu/m6800/m6800.h"\n'):h6801.index('class m6801_cpu_device ')]
classes = ''
for c in CLASSES_6800:
    classes += clean_decl(cut_class(h6800, c)) + '\n'
for c in CLASSES_6801:
    classes += clean_decl(cut_class(h6801, c)) + '\n'

def inline_defs(txt):
    return re.sub(r'^const ', 'inline const ', txt, flags=re.M)

# ---------------------------------------------------------------- m6800.cpp blocks
a = c6800.index('#define pPPC')
b = c6800.index('/* include the opcode functions */')
macros_6800 = inline_defs(c6800[a:b])
t0 = c6800.index('// to prevent the possibility of MAME locking up')
t1 = c6800.index('DEFINE_DEVICE_TYPE(M6800')
tables_6800 = inline_defs(c6800[t0:t1])

# ---------------------------------------------------------------- m6801.cpp blocks
a = c6801.index('#define CT ')
b = c6801.index('// to prevent the possibility of MAME locking up')
c = c6801.index('void m6801_cpu_device::m6801_io(')
macros_6801 = inline_defs(c6801[a:b])
tables_6801 = inline_defs(c6801[b:c])

# opcode-name arrays (derived mechanically from the insn tables above, for the cycles CSV)
def insn_names(src, tab):
    m = re.search(r'op_func %s\[0x100\] = \{\n(.*?)\n\};' % tab, src, re.S)
    assert m, tab
    names = re.findall(r'&\w+::(\w+)', m.group(1))
    assert len(names) == 256, (tab, len(names))
    return names
names = {'m6800_insn': insn_names(c6800, 'm6800_cpu_device::m6800_insn'),
         'nsc8105_insn': insn_names(c6800, 'm6800_cpu_device::nsc8105_insn'),
         'm6803_insn': insn_names(c6801, 'm6801_cpu_device::m6803_insn'),
         'hd63701_insn': insn_names(c6801, 'm6801_cpu_device::hd63701_insn')}
name_arrays = ''
for k, v in names.items():
    name_arrays += 'static const char *const %s_names[256] = {\n' % k
    for i in range(0, 256, 8):
        name_arrays += '\t' + ', '.join('"%s"' % n for n in v[i:i + 8]) + ',\n'
    name_arrays += '};\n'

# ---------------------------------------------------------------- functions
FUNC = re.compile(r'^(?P<head>(?:template ?<[^>\n]*>\s*)?(?:[A-Za-z_][\w:<>,\s\*&]*?\s+)?'
                  r'(?P<cls>\w+)::(?P<name>~?\w+)\s*\((?:[^()]|\([^()]*\))*\)[^\n{;]*(?:\n\t[:,][^\n]*)*)\n\{\n'
                  r'(?P<body>.*?)^\}\n', re.S | re.M)
TCM = re.compile(r'^(?P<head>TIMER_CALLBACK_MEMBER\((?P<cls>\w+)::(?P<name>\w+)\))\n\{\n(?P<body>.*?)^\}\n', re.S | re.M)
KEEP_CLS = set(CLASSES_6800 + CLASSES_6801)
SKIP = {'create_disassembler', 'state_string_export', 'memory_space_config', 'execute_min_cycles', 'execute_max_cycles',
        'execute_clocks_to_cycles', 'execute_cycles_to_clocks', 'execute_run', 'nvram_default', 'nvram_read',
        'nvram_write', 'device_validity_check'}

def funcs_of(src):
    res = []
    for m in list(FUNC.finditer(src)) + list(TCM.finditer(src)):
        if m.group('cls') not in KEEP_CLS or m.group('name') in SKIP:
            continue
        head = m.group('head')
        if head.startswith('template'):
            text = head + '\n{\n' + m.group('body') + '}\n'
            text = re.sub(r'^(template ?<[^>\n]*>\s*)', r'\1inline ', text)
        else:
            text = 'inline ' + head + '\n{\n' + m.group('body') + '}\n'
        res.append((m.start(), m.group('cls'), m.group('name'), text))
    res.sort()
    return [(c, n, t) for _, c, n, t in res]

f6800 = funcs_of(c6800)
f6801 = funcs_of(c6801)
n6800 = sorted(set('%s::%s' % (c, n) for c, n, _ in f6800))
n6801 = sorted(set('%s::%s' % (c, n) for c, n, _ in f6801))
for need in ('m6800_cpu_device::device_reset', 'm6800_cpu_device::device_start', 'm6800_cpu_device::execute_set_input',
             'm6800_cpu_device::execute_one', 'm6800_cpu_device::check_irq_lines', 'm6800_cpu_device::enter_interrupt',
             'm6800_cpu_device::m6800_cpu_device', 'm6802_cpu_device::ram_map', 'm6800_cpu_device::increment_counter',
             'm6800_cpu_device::eat_cycles', 'm6800_cpu_device::RM16'):
    assert need in n6800, need
for need in ('m6801_cpu_device::device_reset', 'm6801_cpu_device::device_start', 'm6801_cpu_device::execute_set_input',
             'm6801_cpu_device::sci_tick', 'm6801_cpu_device::serial_transmit', 'm6801_cpu_device::check_timer_event',
             'm6801_cpu_device::increment_counter', 'm6801_cpu_device::m6801_io', 'm6801_cpu_device::tcsr_w',
             'm6801u4_cpu_device::check_irq2', 'hd6301x_cpu_device::check_irq2', 'hd6301y_cpu_device::check_irq2',
             'hd6301_cpu_device::take_trap', 'hd6301x_cpu_device::tcsr3_w', 'hd6301y_cpu_device::p6_csr_w',
             'hd6301x_cpu_device::hd6301x_mem', 'hd6301y_cpu_device::hd6301y_mem', 'm6801u4_cpu_device::ocr2h_w',
             'm6801_cpu_device::m6801_cpu_device', 'hd6303y_cpu_device::hd6303y_cpu_device'):
    assert need in n6801, need
for bad in ('nvram_read', 'nvram_write', 'nvram_default', 'disasm', 'validity'):
    assert not any(bad in t for _, _, t in f6800 + f6801), bad

# ---------------------------------------------------------------- execute_run -> step() pieces
er = re.search(r'^void m6800_cpu_device::execute_run\(\)\n\{\n(?P<pre>.*?)\n\tdo\n\t\{\n(?P<body>.*?)\n\t\} while \(m_icount > 0\);\n\}\n',
               c6800, re.S | re.M)
assert er, 'execute_run shape changed'
pre, body = er.group('pre'), er.group('body')
assert pre.split() == ['check_irq_lines();', 'cleanup_counters();'], pre
for needle in ('if (m_wai_state & (M6800_WAI | M6800_SLP))', 'debugger_wait_hook();', 'eat_cycles();', 'execute_one();'):
    assert needle in body, needle
step_pre = pre.strip()
step_body = body.replace('\n\t\t', '\n\t').strip()

SRC_FILES = ('m6800.cpp', 'm6800.h', '6800ops.hxx', 'm6801.cpp', 'm6801.h')
md5s = ' '.join('%s %s' % (n, hashlib.md5(open(os.path.join(mame, n), 'rb').read()).hexdigest()) for n in SRC_FILES)

# macros defined by the cut .cpp / .hxx text: #undef'd again at the end of the header (the enums' #defines stay)
undefs = []
for blob in (macros_6800, ops, macros_6801, tables_6800, tables_6801):
    for m in re.finditer(r'^\s*#\s*define\s+(\w+)', blob, re.M):
        if m.group(1) not in undefs and m.group(1) != 'XX':
            undefs.append(m.group(1))
undef_txt = ''.join('#undef %s\n' % u for u in undefs)

SHIM_HEAD = r'''// m6800_ref.h -- GENERATED by gen_ref.py from MAME's 6800-family sources (verify/mame).  Do not edit; rerun gen_ref.py.
// Reference model for the m6800sv lockstep bench: MAME's m6800 / m6802 / m6808 / nsc8105 and m6801 / hd6301 / hd63701 /
// hd6303 families (m6800.cpp, m6801.cpp), compiled standalone.
// MAME source: license BSD-3-Clause; copyright-holders Aaron Giles (m6800.cpp, m6800.h, 6800ops.hxx, m6801.cpp, m6801.h).
// md5 of the sources: @@MD5@@
//
// Between the VERBATIM markers: MAME's text (class declarations with framework-only lines removed, function bodies
// cut out by pattern and `inline` prefixed, 6800ops.hxx and the macro / table blocks whole).  Outside them: the shim.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <functional>
#include <algorithm>
#include <iterator>
#include <memory>
#include <type_traits>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef uint32_t offs_t;

template <typename T> static inline constexpr unsigned BIT(T x, unsigned n) { return (x >> n) & 1; }

// logging: off
#define LOG(...)        ((void)0)
#define LOGIRQ(...)     ((void)0)
#define LOGTX(...)      ((void)0)
#define LOGTXTICK(...)  ((void)0)
#define LOGRX(...)      ((void)0)
#define LOGRXTICK(...)  ((void)0)
#define LOGPORT(...)    ((void)0)
#define LOGSER(...)     ((void)0)
#define LOGTIMER(...)   ((void)0)

#define NAME(x) x
#define FUNC(x) &x
#define DEVICE_SELF ""
#define ATTR_COLD
#define TIMER_CALLBACK_MEMBER(name) void name(s32)

enum { CLEAR_LINE = 0, ASSERT_LINE = 1, HOLD_LINE = 2 };
// MAME's input line numbers for the special lines (values as in MAME's devcpu.h)
enum { INPUT_LINE_NMI = 32, INPUT_LINE_HALT = 33, INPUT_LINE_RESET = 34 };
enum endianness_t { ENDIANNESS_LITTLE = 0, ENDIANNESS_BIG = 1 };
enum { AS_PROGRAM = 0, AS_OPCODES = 3 };
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2, STATE_GENFLAGS = -3 };
enum { SUSPEND_REASON_HALT = 1, SUSPEND_REASON_RESET = 2, SUSPEND_REASON_DISABLE = 4, SUSPEND_REASON_CLOCK = 8 };

union PAIR
{
	struct { u8 l, h, h2, h3; } b;
	struct { u16 l, h; } w;
	struct { s8 l, h, h2, h3; } sb;
	struct { s16 l, h; } sw;
	u32 d;
	s32 sd;
};

struct machine_config {};
typedef int device_type;
static constexpr device_type M6800 = 1, M6802 = 2, M6808 = 3, NSC8105 = 4, M6801 = 5, M6801U4 = 6, HD6801V0 = 7, M6803 = 8,
	M6803E = 9, MC68120 = 10, MC68121 = 11, HD6301V1 = 12, HD6301X0 = 13, HD6301Y0 = 14, HD63701V0 = 15, HD63701X0 = 16,
	HD63701Y0 = 17, HD6303R = 18, HD6303X = 19, HD6303Y = 20;

class device_t { public: virtual ~device_t() {} };

// time: the shim counts CPU cycles; an attotime is a cycle count here (never = -1)
struct attotime
{
	s64 cyc = -1;
	attotime() {}
	explicit attotime(s64 c) : cyc(c) {}
	bool is_never() const { return cyc < 0; }
	static const attotime never;
};
inline const attotime attotime::never{};

// emu_timer: fires (callback) after the step in which the CPU's cycle count reaches `due`; see README
struct emu_timer
{
	const s64 *now = nullptr;
	s64 due = -1, per = 0;
	std::function<void()> cb;
	void adjust(attotime first, int = 0, attotime period = attotime::never)
	{
		due = first.is_never() ? -1 : *now + first.cyc;
		per = period.is_never() ? 0 : period.cyc;
	}
};

// internal-RAM pointer a map entry's .share() fills in
template <typename T> struct required_shared_ptr
{
	T *p = nullptr;
	required_shared_ptr(device_t &, const char *) {}
	T &operator[](std::size_t i) const { return p[i]; }
};

// address map: MAME's internal_map() functions run verbatim against this recorder
struct address_map_entry {
	offs_t start = 0, end = 0;
	std::function<u8(offs_t)> rd;            // offset within the entry
	std::function<void(offs_t, u8)> wr;
	bool is_ram = false, is_rom = false;
	std::string region_tag; offs_t region_off = 0;
	required_shared_ptr<u8> *share_ptr = nullptr;
	device_t *owner = nullptr;
	template <class C1, class C2> address_map_entry &rw(u8 (C1::*r)(), void (C2::*w)(u8)) {
		C1 *o1 = static_cast<C1 *>(owner); C2 *o2 = static_cast<C2 *>(owner);
		rd = [o1, r](offs_t) { return (o1->*r)(); }; wr = [o2, w](offs_t, u8 d) { (o2->*w)(d); }; return *this; }
	template <class C> address_map_entry &w(void (C::*w_)(u8)) {
		C *o = static_cast<C *>(owner); wr = [o, w_](offs_t, u8 d) { (o->*w_)(d); }; return *this; }
	template <class C> address_map_entry &r(u8 (C::*r_)()) {
		C *o = static_cast<C *>(owner); rd = [o, r_](offs_t) { return (o->*r_)(); }; return *this; }
	address_map_entry &ram() { is_ram = true; return *this; }
	address_map_entry &rom() { is_rom = true; return *this; }
	address_map_entry &region(const char *tag, offs_t off) { region_tag = tag; region_off = off; return *this; }
	address_map_entry &share(required_shared_ptr<u8> &p) { share_ptr = &p; return *this; }
};
struct address_map {
	std::vector<address_map_entry> entries;
	device_t *owner = nullptr;
	address_map_entry &operator()(offs_t s, offs_t e) {
		entries.emplace_back(); entries.back().start = s; entries.back().end = e; entries.back().owner = owner; return entries.back(); }
};
struct address_map_constructor {
	std::function<void(address_map &)> f;
	address_map_constructor() {}
	template <class C, class D> address_map_constructor(void (C::*m)(address_map &), D *o) : f([o, m](address_map &map) { (o->*m)(map); }) {}
};
struct address_space_config {
	address_map_constructor m_internal_map;
	address_space_config() {}
	address_space_config(const char *, endianness_t, int, int, int) {}
	address_space_config(const char *, endianness_t, int, int, int, address_map_constructor m) : m_internal_map(m) {}
};

// memory accessors: every access goes through the device's bus
struct mem_bus { virtual u8 bus_rd(offs_t a) = 0; virtual void bus_wr(offs_t a, u8 d) = 0; virtual ~mem_bus() {} };
template <int H, int W, int S, endianness_t E> struct memory_access {
	struct cache { mem_bus *bus = nullptr; u8 read_byte(offs_t a) { return bus->bus_rd(a); } };
	struct specific { mem_bus *bus = nullptr; u8 read_byte(offs_t a) { return bus->bus_rd(a); } void write_byte(offs_t a, u8 d) { bus->bus_wr(a, d); } };
};

// device callbacks (the bench hangs std::functions on them; unset reads return the constructor default, $FF)
struct devcb_read8 {
	std::function<u8(offs_t, u8)> f; u8 dflt = 0xff;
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
struct devcb_write_line {
	std::function<void(int)> f;
	devcb_write_line(device_t &) {}
	void operator()(int s) { if (f) f(s); }
};
class device_nvram_interface {
public:
	device_nvram_interface(machine_config const &, device_t &) {}
	virtual ~device_nvram_interface() {}
	void nvram_enable_backup(bool) {}
};

struct state_entry_stub {
	template <typename... T> state_entry_stub &mask(T &&...) { return *this; }
	template <typename... T> state_entry_stub &formatstr(T &&...) { return *this; }
	state_entry_stub &noshow() { return *this; }
};
struct space_stub { template <typename T> void cache(T &) {} template <typename T> void specific(T &) {} };
struct shim_machine { bool side_fx_disabled = false; bool side_effects_disabled() const { return side_fx_disabled; } };

// every bus access, in order
struct bus_ev { u16 addr; u8 data; bool write; bool internal; s64 cyc; int seq; };

// cpu_device: what the verbatim code uses of MAME's device / execute interfaces
class cpu_device : public device_t, public mem_bus
{
public:
	cpu_device(machine_config const &, device_type, const char *, device_t *, u32) { mem.assign(0x10000, 0); }
	virtual void execute_set_input(int inputnum, int state) = 0;
	virtual void device_start() = 0;
	virtual void device_reset() = 0;

	// set_input_line(): queued, applied (in order) at the start of the next step() -- what diexec.cpp's
	// set_state_synced() / empty_event_queue() amount to.  RESET / HALT are handled here the way empty_event_queue
	// does (suspend on assert; RESET clear after assert = device reset + resume; HALT clear = resume).
	struct line_ev { int line, state; };
	std::vector<line_ev> m_input_queue;
	u32 m_suspend = 0;
	void set_input_line(int line, int state) { m_input_queue.push_back({line, state}); }
	void flush_input_queue() {
		std::vector<line_ev> q; q.swap(m_input_queue);
		for (auto &e : q) {
			if (e.line == INPUT_LINE_RESET) {
				if (e.state != CLEAR_LINE) suspend(SUSPEND_REASON_RESET, true);
				else if (suspended(SUSPEND_REASON_RESET)) { reset(); resume(SUSPEND_REASON_RESET); }
			} else if (e.line == INPUT_LINE_HALT) {
				if (e.state == ASSERT_LINE) suspend(SUSPEND_REASON_HALT, true);
				else if (e.state == CLEAR_LINE) resume(SUSPEND_REASON_HALT);
			} else
				execute_set_input(e.line, e.state == CLEAR_LINE ? CLEAR_LINE : ASSERT_LINE);
		}
	}
	virtual void reset() { device_reset(); }
	void suspend(u32 r, bool) { m_suspend |= r; }
	void resume(u32 r) { m_suspend &= ~r; }
	bool suspended(u32 mask) const { return (m_suspend & mask) != 0; }

	int standard_irq_callback(int, offs_t) { return 0; }
	void debugger_instruction_hook(offs_t) {}
	void debugger_wait_hook() {}
	template <typename... T> void logerror(T &&...) const {}     // arguments ARE evaluated, as in MAME (see README)
	template <typename... T> void save_item(T &&...) {}
	template <typename... T> state_entry_stub state_add(T &&...) { return state_entry_stub(); }
	space_stub space(int) { return space_stub(); }
	bool has_space(int) const { return false; }
	void set_icountptr(int &) {}
	const char *tag() const { return ":cpu"; }
	bool configured() const { return false; }
	shim_machine &machine() { return m_machine; }
	attotime cycles_to_attotime(u64 c) const { return attotime((s64)c); }

	// timers
	s64 m_now = 0;                                   // CPU cycles consumed so far (timer reference)
	std::vector<std::unique_ptr<emu_timer>> m_timers;
	template <class C, class D> emu_timer *timer_alloc(void (C::*f)(s32), D *o) {
		m_timers.push_back(std::make_unique<emu_timer>()); emu_timer *t = m_timers.back().get();
		t->now = &m_now; t->cb = [o, f]() { (o->*f)(0); }; return t; }
	shim_machine m_machine;

	// the bus: internal map entries first; everything else goes to the bench-owned 64 KB array / hooks
	std::vector<u8> mem;                              // bench-owned external memory
	std::function<u8(u16)> ext_rd;                    // optional: replace mem[] reads
	std::function<void(u16, u8)> ext_wr;              // optional: replace mem[] writes
	std::vector<bus_ev> bus_log; bool log_bus = true;
	s64 m_step_cyc = 0; int m_seq = 0;
	std::vector<std::function<u8()>> m_rd_tab;
	std::vector<std::function<void(u8)>> m_wr_tab;
	std::vector<char> m_mapped;
	std::vector<std::shared_ptr<std::vector<u8>>> m_ram_blocks;
	std::map<std::string, std::vector<u8>> m_regions;
	struct rom_span { u16 start, end; std::string tag; u32 off; };
	std::vector<rom_span> m_rom_spans;
	u8 bus_rd(offs_t a) override {
		a &= 0xffff; u8 d; bool in = m_mapped[a];
		if (in) d = m_rd_tab[a] ? m_rd_tab[a]() : 0; else d = ext_rd ? ext_rd((u16)a) : mem[a];
		if (log_bus) bus_log.push_back({(u16)a, d, false, in, m_step_cyc, m_seq++});
		return d; }
	void bus_wr(offs_t a, u8 d) override {
		a &= 0xffff; bool in = m_mapped[a];
		if (log_bus) bus_log.push_back({(u16)a, d, true, in, m_step_cyc, m_seq++});
		if (in) { if (m_wr_tab[a]) m_wr_tab[a](d); } else if (ext_wr) ext_wr((u16)a, d); else mem[a] = d; }
	void build_bus(address_map &map) {
		m_rd_tab.assign(0x10000, nullptr); m_wr_tab.assign(0x10000, nullptr); m_mapped.assign(0x10000, 0);
		for (auto &e : map.entries) {
			std::shared_ptr<std::vector<u8>> blk;
			if (e.is_ram) { blk = std::make_shared<std::vector<u8>>(e.end - e.start + 1, 0); m_ram_blocks.push_back(blk);
				if (e.share_ptr) e.share_ptr->p = blk->data(); }
			if (e.is_rom) { m_rom_spans.push_back({(u16)e.start, (u16)e.end, e.region_tag, e.region_off});
				auto &v = m_regions[e.region_tag]; if (v.size() < e.region_off + (e.end - e.start + 1)) v.resize(e.region_off + (e.end - e.start + 1), 0); }
			for (offs_t a = e.start; a <= e.end; a++) {
				offs_t off = a - e.start; m_mapped[a] = 1;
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

@@ENUMS@@
// ============================ VERBATIM from MAME ============================
'''

SHIM_TAIL = r'''
// ============================ end VERBATIM ============================

// the opcode-name arrays, cut from the insn tables above (for the cycles CSV)
@@NAMES@@
inline const char *const *insn_names(const m6800_cpu_device::op_func *t)
{
	if (t == m6800_cpu_device::m6800_insn) return m6800_insn_names;
	if (t == m6800_cpu_device::nsc8105_insn) return nsc8105_insn_names;
	if (t == m6801_cpu_device::m6803_insn) return m6803_insn_names;
	if (t == m6801_cpu_device::hd63701_insn) return hd63701_insn_names;
	return nullptr;
}
inline const char *cycle_table_name(const u8 *c)
{
	if (c == m6800_cpu_device::cycles_6800) return "6800";
	if (c == m6800_cpu_device::cycles_nsc8105) return "nsc8105";
	if (c == m6801_cpu_device::cycles_6803) return "6801";
	if (c == m6801_cpu_device::cycles_63701) return "6301";
	return nullptr;
}

@@UNDEFS@@
// output-port / pin event logs
struct port_ev { int port; u8 data; u8 mask; s64 cyc; };   // port 0-3 = P1-P4, 4-6 = P5-P7; data / ddr-mask as MAME passes them
enum { PIN_SC2 = 0, PIN_SERTX = 1, PIN_STBY = 2 };
struct pin_ev { int pin; int state; s64 cyc; };

// the reference device: any of MAME's classes above plus the bench hooks
template <class DEV>
class m6800_ref : public DEV
{
public:
	static constexpr bool is6801 = std::is_base_of_v<m6801_cpu_device, DEV>;
	static constexpr bool isX = std::is_base_of_v<hd6301x_cpu_device, DEV>;
	static constexpr bool isU4 = std::is_same_v<DEV, m6801u4_cpu_device>;
	static constexpr bool isY = std::is_base_of_v<hd6301y_cpu_device, DEV>;
	// names the cut execute_run() pieces use unqualified
	using DEV::m_wai_state; using DEV::check_irq_lines; using DEV::cleanup_counters; using DEV::eat_cycles;
	using DEV::execute_one; using DEV::debugger_wait_hook; using DEV::M6800_WAI; using DEV::M6800_SLP;
	std::vector<port_ev> port_log;
	std::vector<pin_ev> pin_log;
	u8 port_in[7] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};      // value an input-port read sees
	std::function<u8()> port_in_cb[7];                               // or a callback (wins over port_in)
	int last_cycles = 0;
	bool last_irq_entry = false;                                     // the step was an interrupt entry on its own

	m6800_ref() : DEV(machine_config(), ":cpu", nullptr, 1000000)
	{
		if constexpr (is6801) {
			for (int i = 0; i < 4; i++) {
				this->m_out_port_func.e[i].f = [this, i](offs_t, u8 d, u8 m) { port_log.push_back({i, d, m, this->m_step_cyc}); };
				this->m_in_port_func.e[i].f = [this, i](offs_t, u8) { return port_in_cb[i] ? port_in_cb[i]() : port_in[i]; };
			}
			this->m_out_sc2_func.f = [this](int s) { pin_log.push_back({PIN_SC2, s, this->m_step_cyc}); };
			this->m_out_sertx_func.f = [this](int s) { pin_log.push_back({PIN_SERTX, s, this->m_step_cyc}); };
			this->m_standby_func.f = [this](int s) { pin_log.push_back({PIN_STBY, s, this->m_step_cyc}); };
		}
		if constexpr (isX) {
			for (int i = 0; i < 3; i++)
				this->m_out_portx_func.e[i].f = [this, i](offs_t, u8 d, u8 m) { port_log.push_back({4 + i, d, m, this->m_step_cyc}); };
			for (int i = 0; i < 2; i++)
				this->m_in_portx_func.e[i].f = [this, i](offs_t, u8) { return port_in_cb[4 + i] ? port_in_cb[4 + i]() : port_in[4 + i]; };
		}
	}

	// power-on: build the internal map, device_start().  Fill ROM / mem[] afterwards, then reset().
	void power_up()
	{
		this->m_cprogram.bus = this; this->m_copcodes.bus = this; this->m_program.bus = this;
		address_map map; map.owner = this;
		if (this->m_program_config.m_internal_map.f) this->m_program_config.m_internal_map.f(map);
		this->build_bus(map);
		this->device_start();
	}
	void reset() override { this->m_suspend = 0; this->m_input_queue.clear(); this->m_step_cyc = this->m_now; this->m_seq = 0; DEV::reset(); }

	// no-side-effect access for the bench (does not log, does not clear flags): internal map, else mem[]
	u8 peek(u16 a) { bool l = this->log_bus; this->log_bus = false; this->m_machine.side_fx_disabled = true;
		u8 d = this->bus_rd(a); this->m_machine.side_fx_disabled = false; this->log_bus = l; return d; }
	// load without logging: internal ROM span if the address is in one, else mem[]
	void poke(u16 a, u8 d) {
		for (auto &s : this->m_rom_spans) if (a >= s.start && a <= s.end) { this->m_regions[s.tag][s.off + (a - s.start)] = d; return; }
		this->mem[a] = d; }
	void load(u16 a, std::initializer_list<int> bytes) { for (int b : bytes) poke(a++, (u8)b); }
	bool in_rom(u16 a) const { for (auto &s : this->m_rom_spans) if (a >= s.start && a <= s.end) return true; return false; }
	std::vector<u8> &rom() { return this->m_regions[""]; }           // internal ROM image (MCU models with ROM)
	u8 *iram() { return this->m_ram_blocks.at(0)->data(); }          // first internal RAM block

	// ONE iteration of execute_run() with a one-cycle budget (m_icount = 1) -- what a timeslice aborted after every
	// instruction does.  The queued input-line events are applied first (diexec: before execute_run).  If the IRQ /
	// NMI check at the top of execute_run (check_irq_lines() / cleanup_counters()) took an interrupt entry, that
	// entry is the step; otherwise the loop body runs once (one instruction, or one idle cycle-eat in WAI / SLP).
	int step()
	{
		auto &m_icount = this->m_icount;
		this->flush_input_queue();
		this->m_step_cyc = this->m_now; this->m_seq = 0;
		last_irq_entry = false; last_cycles = 0;
		if (this->m_suspend) return 0;                              // HALT / RESET asserted / standby
		m_icount = 1;
		@@PRE@@
		if (m_icount != 1) last_irq_entry = true;
		else {
			@@BODY@@
		}
		last_cycles = 1 - m_icount;
		this->m_now += last_cycles;
		run_timers();
		return last_cycles;
	}
	void run_timers()
	{
		for (auto &t : this->m_timers)
			while (t->due >= 0 && this->m_now >= t->due) {
				s64 d = t->due; t->due = t->per > 0 ? d + t->per : -1;
				this->m_step_cyc = d; t->cb();
			}
	}
	s64 cycles_total() const { return this->m_now; }

	// register / peripheral state (MAME's members are all public in this header; these are conveniences)
	u8 a() const { return this->m_d.b.h; }
	u8 b() const { return this->m_d.b.l; }
	u16 d() const { return this->m_d.w.l; }
	u16 x() const { return this->m_x.w.l; }
	u16 sp() const { return this->m_s.w.l; }
	u16 pc() const { return this->m_pc.w.l; }
	u8 cc() const { return this->m_cc; }
	struct snap_t {
		u16 pc, sp, x; u8 a, b, cc, wai; s64 cycles;
		u8 ddr[4], data[4]; u8 p3csr, tcsr, ram_ctrl; u16 counter, ocr, icr; u8 trcsr, rmcr, rdr, tdr, rsr, tshr;   // 6801 family
		u8 ddrx[2], datax[3], tcsr2, t2cnt, tconr, tcsr3; u16 ocr2;                                              // 6301X / Y
		u8 tcr[2], tsr; u16 ocr3;                                                                                 // 6801U4
		u8 p6csr;                                                                                                 // 6301Y
	};
	snap_t snap() const
	{
		snap_t s; std::memset(&s, 0, sizeof s);
		s.pc = pc(); s.sp = sp(); s.x = x(); s.a = a(); s.b = b(); s.cc = cc(); s.wai = this->m_wai_state; s.cycles = this->m_now;
		if constexpr (is6801) {
			for (int i = 0; i < 4; i++) { s.ddr[i] = this->m_port_ddr[i]; s.data[i] = this->m_port_data[i]; }
			s.p3csr = this->m_p3csr; s.tcsr = this->m_tcsr; s.ram_ctrl = this->m_ram_ctrl; s.counter = this->m_counter.w.l;
			s.ocr = this->m_output_compare[0].w.l; s.icr = this->m_input_capture; s.trcsr = this->m_trcsr; s.rmcr = this->m_rmcr;
			s.rdr = this->m_rdr; s.tdr = this->m_tdr; s.rsr = this->m_rsr; s.tshr = this->m_tshr;
		}
		if constexpr (isX) {
			for (int i = 0; i < 2; i++) s.ddrx[i] = this->m_portx_ddr[i];
			for (int i = 0; i < 3; i++) s.datax[i] = this->m_portx_data[i];
			s.tcsr2 = this->m_tcsr2; s.t2cnt = this->m_t2cnt; s.tconr = this->m_tconr; s.tcsr3 = this->m_tcsr3;
			s.ocr2 = this->m_output_compare[1].w.l;
		}
		if constexpr (isU4) {
			s.tcr[0] = this->m_tcr[0]; s.tcr[1] = this->m_tcr[1]; s.tsr = this->m_tsr;
			s.ocr2 = this->m_output_compare[1].w.l; s.ocr3 = this->m_output_compare[2].w.l;
		}
		if constexpr (isY) s.p6csr = this->m_p6csr;
		return s;
	}
};
'''

text = SHIM_HEAD.replace('@@MD5@@', md5s).replace('@@ENUMS@@', enums)
text += classes + '\n'
text += '// ---- m6800.cpp: macros / flag tables ----\n' + macros_6800 + '\n'
text += '// ---- 6800ops.hxx ----\n' + ops + '\n'
text += '// ---- m6801.cpp: macros ----\n' + macros_6801 + '\n'
text += '// ---- m6800.cpp: cycle / insn tables ----\n' + tables_6800 + '\n'
text += '// ---- m6801.cpp: cycle / insn tables ----\n' + tables_6801 + '\n'
text += '// ---- m6800.cpp: functions ----\n'
for c, n, t in f6800:
    text += t + '\n'
text += '// ---- m6801.cpp: functions ----\n'
for c, n, t in f6801:
    text += t + '\n'
tail = SHIM_TAIL.replace('@@NAMES@@', name_arrays).replace('@@UNDEFS@@', undef_txt)
tail = tail.replace('@@PRE@@', step_pre.replace('\n\n', '\n\t\t')).replace('@@BODY@@', step_body.replace('\n', '\n\t\t'))
text += tail
open(out, 'w').write(text)
print('wrote %s: %d lines; m6800.cpp functions %d, m6801.cpp functions %d' % (out, text.count('\n'), len(f6800), len(f6801)))
