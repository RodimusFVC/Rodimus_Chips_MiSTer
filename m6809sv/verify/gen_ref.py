#!/usr/bin/env python3
# gen_ref.py -- builds verify/m6809_ref.h from MAME's own 6809-family source (verify/mame/): m6809.cpp, m6809.h,
# m6809inl.h, hd6309.cpp, hd6309.h, konami1.cpp, konami1.h and the state machines gen/m6809.hxx, gen/hd6309.hxx that
# MAME's own m6809make.py produced from m6809.lst / hd6309.lst (+ base6x09.lst).  No disassembler (6x09dasm.*).
#
# The device logic is NOT retyped.  Taken verbatim from the copied files:
#   * the class declarations (m6809_base_device, mc6809, mc6809e, m6809 | hd6309, hd6309e | konami1), only lines that need
#     MAME's framework removed (disassembler, debugger state export, save-state hooks, execute_run / clock overrides,
#     devcb .bind() helpers, the konami1 disassembler class);  protected: / private: -> public:
#   * all of m6809inl.h;
#   * every member function of m6809.cpp / hd6309.cpp / konami1.cpp except the framework-only ones (see SKIP), with
#     execute_one()'s  #include "cpu/m6809/<x>.hxx"  line replaced by the generated .hxx text;
#   * `inline` is prefixed to function definitions so the header can be included once per TU.
# Instrumented (the ONLY edit of MAME's text, asserted below, marked INSTRUMENTED in the header):
#   the two one-line helpers dummy_read_opcode_arg() / dummy_vma() of m6809.h get `m_dummy = 1;` ... `m_dummy = 0;` around
#   their read_opcode_arg() calls (and a member `m_dummy`), so the bus log can tell a dummy / VMA read from a real
#   operand fetch.  Behaviour is unchanged.
# Hand-written here (SHIM_HEAD / SHIM_TAIL): the few framework types the verbatim code names, the queued input lines,
# the bus (bench-owned 64 KB array, every access logged with its cycle stamp / kind), and step().
#
# usage: python3 -B -I gen_ref.py <mame dir> <out header>
import re, sys, os, hashlib

mame, out = sys.argv[1], sys.argv[2]
def rd(n):
    return open(os.path.join(mame, n)).read()
m6809_cpp = rd('m6809.cpp'); m6809_h = rd('m6809.h'); m6809_inl = rd('m6809inl.h')
hd_cpp = rd('hd6309.cpp'); hd_h = rd('hd6309.h')
kn_cpp = rd('konami1.cpp'); kn_h = rd('konami1.h')
hxx_6809 = rd('gen/m6809.hxx'); hxx_6309 = rd('gen/hd6309.hxx')
lst_6809 = rd('m6809.lst'); lst_6309 = rd('hd6309.lst')

# ---------------------------------------------------------------- declarations
DROP_LINE = ('create_disassembler', 'state_string_export', 'state_import', 'memory_space_config', 'execute_min_cycles',
             'execute_max_cycles', 'execute_clocks_to_cycles', 'execute_cycles_to_clocks', 'execute_run()',
             'execute_input_edge_triggered', '.bind()', 'device_pre_save', 'device_post_load')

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

def between(src, a, b):
    i = src.index(a); j = src.index(b, i)
    return src[i:j]

decl_m6809 = between(m6809_h, 'class m6809_base_device : public cpu_device', '#endif // MAME_CPU_M6809_M6809_H')
decl_hd = between(hd_h, 'class hd6309_device : public m6809_base_device', '#endif // MAME_CPU_M6809_HD6309_H')
decl_kn = between(kn_h, 'class konami1_device : public m6809_base_device', 'DECLARE_DEVICE_TYPE(KONAMI1')
# konami1: drop the nested disassembler class (indented block ending in "\t};")
m = re.search(r'\tclass disassembler : public m6809_disassembler \{\n.*?\n\t\};\n\n', decl_kn, re.S)
assert m, 'konami1 disassembler class shape changed'
decl_kn = decl_kn.replace(m.group(0), '')

# INSTRUMENTED: dummy / VMA reads flagged (see header comment)
L1 = 'inline void dummy_read_opcode_arg(uint16_t delta)        { read_opcode_arg(m_pc.w + delta); }'
L2 = 'inline void dummy_vma(int count)                         { for(int i=0; i != count; i++) { read_opcode_arg(0xffff); } }'
assert decl_m6809.count(L1) == 1 and decl_m6809.count(L2) == 1, 'dummy helpers changed'
decl_m6809 = decl_m6809.replace(L1, 'inline void dummy_read_opcode_arg(uint16_t delta)        { m_dummy = 1; read_opcode_arg(m_pc.w + delta); m_dummy = 0; }  // INSTRUMENTED')
decl_m6809 = decl_m6809.replace(L2, 'inline void dummy_vma(int count)                         { m_dummy = 1; for(int i=0; i != count; i++) { read_opcode_arg(0xffff); } m_dummy = 0; }  // INSTRUMENTED\n\tint m_dummy = 0;  // INSTRUMENTED')

inl = m6809_inl[m6809_inl.index('#include "m6809.h"\n') + len('#include "m6809.h"\n'):]

decls = clean_decl(decl_m6809) + '\n' + inl + '\n' + clean_decl(decl_hd) + '\n' + clean_decl(decl_kn) + '\n'

# ---------------------------------------------------------------- member functions (cut by header line .. first "^}")
def chunks(src, qual):
    res = []
    for m in re.finditer(r'^(?:[^\s/#][^\n]*?[\s*&])?%s\(' % re.escape(qual), src, re.M):
        e = src.index('\n}\n', m.start()) + 3
        res.append(src[m.start():e])
    assert res, qual
    return res

def inl_def(txt):
    return txt if txt.startswith('inline ') else 'inline ' + txt

def execute_one(src, inc, hxx):
    c = chunks(src, '%s::execute_one' % ('hd6309_device' if 'hd6309' in inc else 'm6809_base_device'))
    assert len(c) == 1
    line = '#include "%s"' % inc
    assert c[0].count(line) == 1, inc
    return c[0].replace(line, hxx)

f_m6809 = []
for q in ('m6809_base_device::m6809_base_device', 'm6809_base_device::device_start', 'm6809_base_device::device_reset',
          'm6809_base_device::execute_set_input', 'm6809_base_device::inputnum_string',
          'm6809_base_device::read_tfr_exg_816_register', 'm6809_base_device::read_exg_168_register',
          'm6809_base_device::write_exgtfr_register', 'm6809_base_device::log_illegal',
          'm6809_base_device::mi_default::read', 'm6809_base_device::mi_default::read_opcode',
          'm6809_base_device::mi_default::read_opcode_arg', 'm6809_base_device::mi_default::write',
          'mc6809_device::mc6809_device', 'mc6809e_device::mc6809e_device', 'm6809_device::m6809_device'):
    f_m6809 += [inl_def(c) for c in chunks(m6809_cpp, q)]
f_m6809.append(inl_def(execute_one(m6809_cpp, 'cpu/m6809/m6809.hxx', hxx_6809)))

f_hd = []
for q in ('hd6309_device::hd6309_device', 'hd6309e_device::hd6309e_device', 'hd6309_device::device_start',
          'hd6309_device::device_reset', 'hd6309_device::read_operand', 'hd6309_device::write_operand',
          'hd6309_device::bittest_register', 'hd6309_device::bittest_source', 'hd6309_device::bittest_dest',
          'hd6309_device::bittest_set', 'hd6309_device::read_exgtfr_register', 'hd6309_device::write_exgtfr_register',
          'hd6309_device::tfr_read', 'hd6309_device::tfr_write', 'hd6309_device::register_register_op',
          'hd6309_device::muld', 'hd6309_device::divq', 'hd6309_device::divd'):
    f_hd += [inl_def(c) for c in chunks(hd_cpp, q)]
f_hd.append(inl_def(execute_one(hd_cpp, 'cpu/m6809/hd6309.hxx', hxx_6309)))

f_kn = []
for q in ('konami1_device::konami1_device', 'konami1_device::device_start', 'konami1_device::set_encryption_boundary',
          'konami1_device::mi_konami1::mi_konami1', 'konami1_device::mi_konami1::read_opcode'):
    f_kn += [inl_def(c) for c in chunks(kn_cpp, q)]

# everything cut must be framework-free
funcs_txt = '\n'.join(f_m6809 + f_hd + f_kn)
for bad in ('disasm', 'state_add_', 'device_pre_save', 'memory_space_config'):
    assert bad not in funcs_txt, bad
assert funcs_txt.count('hxx"') == 0

# ---------------------------------------------------------------- mnemonic / mode tables, derived mechanically from the .lst
REGS = {'m_q.r.a': 'A', 'm_q.r.b': 'B', 'm_q.r.e': 'E', 'm_q.r.f': 'F', 'm_q.p.d': 'D', 'm_q.p.w': 'W', 'm_x': 'X',
        'm_y': 'Y', 'm_u': 'U', 'm_s': 'S', 'm_v': 'V', 'm_md': 'MD'}
def page_tables(lst):
    secs = {}
    for name, start, end in (('MAIN', 'MAIN:\n', 'DISPATCH10:\n'), ('P10', 'DISPATCH10:\n', 'DISPATCH11:\n'),
                             ('P11', 'DISPATCH11:\n', '\n#include "base6x09.lst"' if '#include "base6x09.lst"' in lst else '\nPUSH_REGISTERS:')):
        a = lst.index(start); b = lst.index(end, a) if end in lst[a:] else len(lst)
        secs[name] = lst[a:b]
    tabs = []
    for name in ('MAIN', 'P10', 'P11'):
        mn = [''] * 256; mo = [''] * 256
        for ln in secs[name].split('\n'):
            mm = re.match(r'\s*((?:case 0x[0-9A-Fa-f]{2}:\s*)+)(.*)', ln)
            if not mm:
                continue
            ops = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{2})', mm.group(1))]
            rest = mm.group(2)
            toks = re.findall(r'%(\w+)', rest)
            if not toks or toks[-1].startswith('DISPATCH'):
                continue
            h = toks[-1]
            reg = ''
            for k, v in REGS.items():
                if re.search(r'set_regop(?:8|16)\(%s\)' % re.escape(k), rest):
                    reg = v
            sm = re.search(r'set_([abefw])\(\)', rest)
            if sm: reg = sm.group(1).upper()
            modes = []
            if 'IMM_IM' in toks: modes.append('imm')
            if 'DIRECT' in toks: modes.append('dir')
            elif 'INDEXED' in toks: modes.append('idx')
            elif 'EXTENDED' in toks: modes.append('ext')
            elif 'set_imm()' in rest: modes.append('imm')
            elif 'LBRANCH' in toks or h == 'LBSR': modes.append('lrel')
            elif 'BRANCH' in toks or h == 'BSR': modes.append('rel')
            stem = h if h == 'X18' else re.sub(r'(8|16)$', '', h)     # X18 = undocumented opcode $18, not an 8-bit op
            if h == 'JSR_ind': stem = 'JSR'                             # 6309 indexed JSR (same instruction, 1 cycle shorter natively)
            if h.startswith('LEA_'): stem = 'LEA'
            if reg and (h.endswith('8') or h.endswith('16') or h.startswith('LEA_')) or (reg and 'set_regop' not in rest):
                stem += reg
            if 'register_register_op()' in rest:                 # 6309 ADDR ADCR SUBR SBCR ANDR ORR EORR CMPR
                stem = h + 'R'; modes = ['rr']
            for o in ops:
                mn[o] = stem; mo[o] = '+'.join(modes) if modes else 'inh'
        tabs.append((mn, mo))
    return tabs
tab6809 = page_tables(lst_6809)
tab6309 = page_tables(lst_6309)
# the 6809 .lst has the register ops as `set_a(); %NEG8` etc.; the BRANCH rows use set_cond() -> stem BRANCH: name them
def cond_names(tabs, lst):
    # branch mnemonics from the case order: 0x20.. = BRA BRN BHI BLS BCC BCS BNE BEQ BVC BVS BPL BMI BGE BLT BGT BLE
    names = ['BRA', 'BRN', 'BHI', 'BLS', 'BCC', 'BCS', 'BNE', 'BEQ', 'BVC', 'BVS', 'BPL', 'BMI', 'BGE', 'BLT', 'BGT', 'BLE']
    for i in range(16):
        assert tabs[0][0][0x20 + i] == 'BRANCH', (i, tabs[0][0][0x20 + i])
        tabs[0][0][0x20 + i] = names[i]
        if tabs[1][0][0x20 + i] == '' and i == 1 - 1:     # 6309: $10 $20 (LBRA) is not on page $10 (LBRA is $16)
            continue
        assert tabs[1][0][0x20 + i] == 'LBRANCH', (i, tabs[1][0][0x20 + i])
        tabs[1][0][0x20 + i] = 'L' + names[i]
    assert tabs[0][0][0x16] == 'LBRANCH'; tabs[0][0][0x16] = 'LBRA'
cond_names(tab6809, lst_6809); cond_names(tab6309, lst_6309)

def arr(name, tabs, idx):
    s = 'static const char *const %s[3][256] = {\n' % name
    for p in range(3):
        s += '{\n'
        for i in range(0, 256, 8):
            s += '\t' + ', '.join('"%s"' % tabs[p][idx][j] for j in range(i, i + 8)) + ',\n'
        s += '},\n'
    return s + '};\n'
name_arrays = (arr('m6809_mnemonic', tab6809, 0) + arr('m6809_mode', tab6809, 1) +
               arr('hd6309_mnemonic', tab6309, 0) + arr('hd6309_mode', tab6309, 1))

SRC = ('m6809.cpp', 'm6809.h', 'm6809inl.h', 'm6809.lst', 'base6x09.lst', 'm6809make.py', 'hd6309.cpp', 'hd6309.h',
       'hd6309.lst', 'konami1.cpp', 'konami1.h', 'gen/m6809.hxx', 'gen/hd6309.hxx')
md5s = '\n'.join('//   %-16s %s' % (n, hashlib.md5(open(os.path.join(mame, n), 'rb').read()).hexdigest()) for n in SRC)

SHIM_HEAD = r'''// m6809_ref.h -- GENERATED by gen_ref.py from MAME's 6809-family sources (verify/mame).  Do not edit; rerun gen_ref.py.
// Reference model for the m6809sv lockstep bench: MAME's MC6809 / MC6809E / M6809 (legacy), HD6309 / HD6309E and
// KONAMI-1 (m6809.cpp, hd6309.cpp, konami1.cpp), compiled standalone.  The state machines (gen/*.hxx) were produced by
// MAME's own m6809make.py from m6809.lst / hd6309.lst.
// MAME source: license BSD-3-Clause; copyright-holders Nathan Woods (m6809.*, hd6309.*), Tim Lindner (hd6309.cpp),
// Olivier Galibert (konami1.*, m6809make.py).
// md5 of every source / generated file:
@@MD5@@
//
// Between the VERBATIM markers: MAME's text (class declarations with framework-only lines removed, m6809inl.h, member
// function bodies cut out by pattern and `inline` prefixed, the generated .hxx state machines).  The only edit of that
// text: the two helpers dummy_read_opcode_arg() / dummy_vma() set a flag m_dummy around their read (lines tagged
// INSTRUMENTED).  Outside the markers: the shim.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <type_traits>
#include <initializer_list>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-label"   // MAME's cpp has the same pragma: the generated state machine has unused labels
#endif

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef uint32_t offs_t;

template <typename T> static inline constexpr unsigned BIT(T x, unsigned n) { return (x >> n) & 1; }

#define LSB_FIRST 1
#define ATTR_FORCE_INLINE
#define ATTR_COLD
#define UNEXPECTED(x) (x)
#define NAME(x) x
#define LOGMASKED(...) ((void)0)
[[noreturn]] inline void fatalerror_impl(const char *m) { std::fprintf(stderr, "fatalerror: %s\n", m); std::abort(); }
#define fatalerror(...) fatalerror_impl(__VA_ARGS__)
template <typename T, typename U> static inline T downcast(U *p) { return static_cast<T>(p); }

enum { CLEAR_LINE = 0, ASSERT_LINE = 1, HOLD_LINE = 2 };
// MAME's input line numbers for the special lines (values as in MAME's devcpu.h)
enum { INPUT_LINE_NMI = 32, INPUT_LINE_HALT = 33, INPUT_LINE_RESET = 34 };
enum endianness_t { ENDIANNESS_LITTLE = 0, ENDIANNESS_BIG = 1 };
enum { AS_PROGRAM = 0, AS_OPCODES = 3 };
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2, STATE_GENFLAGS = -3 };
enum { SUSPEND_REASON_HALT = 1, SUSPEND_REASON_RESET = 2 };

union PAIR16
{
	struct { u8 l, h; } b;
	struct { s8 l, h; } sb;
	u16 w;
	s16 sw;
};

struct machine_config {};
typedef int device_type;
static constexpr device_type MC6809 = 1, MC6809E = 2, M6809 = 3, HD6309 = 4, HD6309E = 5, KONAMI1 = 6;

class device_t { public: virtual ~device_t() {} };

// memory access kinds (what MAME's memory_interface calls): data = read_memory / write_memory,
// opcode = read_opcode (opcode byte and $10 / $11 page prefix bytes), arg = read_opcode_arg (operand bytes, dummy / VMA reads)
enum { BK_DATA = 0, BK_OPCODE = 1, BK_ARG = 2 };
struct mem_bus { virtual u8 bus_rd(offs_t a, int kind) = 0; virtual void bus_wr(offs_t a, u8 d) = 0; virtual ~mem_bus() {} };
template <int H, int W, int S, endianness_t E> struct memory_access {
	struct cache { mem_bus *bus = nullptr; int kind = BK_DATA; u8 read_byte(offs_t a) { return bus->bus_rd(a, kind); } };
	struct specific { mem_bus *bus = nullptr; int kind = BK_DATA; u8 read_byte(offs_t a) { return bus->bus_rd(a, kind); } void write_byte(offs_t a, u8 d) { bus->bus_wr(a, d); } };
};

// device callbacks: the bench hangs std::functions on them
struct devcb_write_line {
	std::function<void(int)> f;
	devcb_write_line(device_t &) {}
	void operator()(int s) { if (f) f(s); }
};
struct devcb_read8 {
	std::function<u8(offs_t)> f;
	devcb_read8(device_t &, int) {}
	bool isunset() const { return !f; }
	u8 operator()(offs_t a) { return f(a); }
};
struct state_entry_stub {
	template <typename... T> state_entry_stub &mask(T &&...) { return *this; }
	template <typename... T> state_entry_stub &formatstr(T &&...) { return *this; }
	state_entry_stub &noshow() { return *this; }
	state_entry_stub &callimport() { return *this; }
};
struct space_stub {
	mem_bus *bus;
	template <typename T> void cache(T &c) { c.bus = bus; }
	template <typename T> void specific(T &c) { c.bus = bus; }
};
struct address_space_config { address_space_config(const char *, endianness_t, int, int) {} };   // only used by the dropped memory_space_config()
struct shim_machine { const char *describe_context() const { return ""; } };

// every bus access, in order.  cyc = the cycle number (1-based) within the step at which MAME performs the access
// (the cycle that MAME's eat(1) just charged); seq = order within the step.
struct bus_ev { u16 addr; u8 data; bool write; int cyc; u8 kind; bool dummy; bool lic; int seq; };
enum { PIN_LIC = 0, PIN_SYNCACK = 1 };
struct pin_ev { int pin; int state; int cyc; };

// cpu_device: what the verbatim code uses of MAME's device / execute interfaces
class cpu_device : public device_t, public mem_bus
{
public:
	cpu_device(machine_config const &, device_type, const char *, device_t *, u32) { mem.assign(0x10000, 0); }
	virtual void execute_set_input(int inputnum, int state) = 0;
	virtual void device_start() = 0;
	virtual void device_reset() = 0;

	// set_input_line(): queued, applied (in order) at the start of the next step() -- what diexec.cpp's
	// set_state_synced() / empty_event_queue() amount to.  RESET / HALT are handled here the way empty_event_queue does
	// (suspend on assert; RESET clear after assert = device reset + resume; HALT clear = resume).
	struct line_ev { int line, state; };
	std::vector<line_ev> m_input_queue;
	u32 m_suspend = 0;
	void set_input_line(int line, int state) { m_input_queue.push_back({line, state}); }
	void flush_input_queue() {
		std::vector<line_ev> q; q.swap(m_input_queue);
		for (auto &e : q) {
			if (e.line == INPUT_LINE_RESET) {
				if (e.state != CLEAR_LINE) m_suspend |= SUSPEND_REASON_RESET;
				else if (m_suspend & SUSPEND_REASON_RESET) { reset(); m_did_reset = true; m_suspend &= ~SUSPEND_REASON_RESET; }
			} else if (e.line == INPUT_LINE_HALT) {
				if (e.state == ASSERT_LINE) m_suspend |= SUSPEND_REASON_HALT;
				else if (e.state == CLEAR_LINE) m_suspend &= ~SUSPEND_REASON_HALT;
			} else
				execute_set_input(e.line, e.state == CLEAR_LINE ? CLEAR_LINE : ASSERT_LINE);
		}
	}
	virtual void reset() { device_reset(); }

	// hooks the verbatim code calls
	int m_irq_cb_line = -1;                            // last standard_irq_callback() line this step
	int m_exception = 0;                               // last debugger_exception_hook() number this step
	bool m_wait_hit = false; int m_wait_used = 0;      // eat_remaining() (SYNC / CWAI wait) reached this step
	bool m_did_reset = false;                          // a RESET release was applied by flush_input_queue()
	int standard_irq_callback(int line, offs_t) { m_irq_cb_line = line; return 0; }
	void debugger_instruction_hook(offs_t) {}
	void debugger_exception_hook(int n) { m_exception = n; }
	void debugger_wait_hook() { if (!m_wait_hit) { m_wait_hit = true; m_wait_used = m_budget - (m_icount_ptr ? *m_icount_ptr : 0); } }
	template <typename... T> void logerror(T &&...) const {}     // arguments ARE evaluated, as in MAME
	template <typename... T> void save_item(T &&...) {}
	template <typename... T> state_entry_stub state_add(T &&...) { return state_entry_stub(); }
	space_stub space(int) { return space_stub{this}; }
	bool has_space(int) const { return false; }
	void set_icountptr(int &p) { m_icount_ptr = &p; }
	shim_machine &machine() { return m_machine; }
	shim_machine m_machine;
	int *m_icount_ptr = nullptr;
	int m_budget = 0;                                  // m_icount at the start of the step
	int cyc_now() const { return m_icount_ptr ? m_budget - *m_icount_ptr : 0; }

	// the bus: bench-owned 64 KB array (optionally hooked); every access is logged
	std::vector<u8> mem;
	std::function<u8(u16)> ext_rd;
	std::function<void(u16, u8)> ext_wr;
	std::vector<bus_ev> bus_log; bool log_bus = true;
	int m_seq = 0; int *m_dummy_ptr = nullptr; bool m_lic = false;
	u8 bus_rd(offs_t a, int kind) override {
		a &= 0xffff; u8 d = ext_rd ? ext_rd((u16)a) : mem[a];
		if (log_bus) bus_log.push_back({(u16)a, d, false, cyc_now(), (u8)kind, m_dummy_ptr && *m_dummy_ptr, m_lic, m_seq++});
		return d; }
	void bus_wr(offs_t a, u8 d) override {
		a &= 0xffff;
		if (log_bus) bus_log.push_back({(u16)a, d, true, cyc_now(), (u8)BK_DATA, false, m_lic, m_seq++});
		if (ext_wr) ext_wr((u16)a, d); else mem[a] = d; }
};

// ============================ VERBATIM from MAME ============================
'''

SHIM_TAIL = r'''
// ============================ end VERBATIM ============================

// mnemonic / mode of every opcode of the three pages (0 = none, 1 = $10, 2 = $11), derived mechanically from the .lst
// files (handler name + register it is set up with, e.g. LD8 + A -> LDA; informational, for the cycles CSVs).  "" = the
// opcode has no case on that page (6809: falls back to page 0 with an extra fetch; 6309: illegal-instruction trap).
@@NAMES@@
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// the reference device: any of MAME's classes above plus the bench hooks
template <class DEV>
class m6809_ref : public DEV
{
public:
	static constexpr bool is6309 = std::is_base_of_v<hd6309_device, DEV>;
	static constexpr bool isKonami = std::is_base_of_v<konami1_device, DEV>;
	static constexpr int BUDGET = 0x20000000;          // m_icount at the start of a step (never runs out, see README)
	std::vector<pin_ev> pin_log;                       // LIC / SYNC-acknowledge transitions
	int last_cycles = 0;
	bool last_irq_entry = false;                       // the step was an interrupt entry (IRQ / FIRQ / NMI / CWAI wake) on its own
	int last_irq_line = -1;                            // which: M6809_IRQ_LINE / M6809_FIRQ_LINE / INPUT_LINE_NMI
	int last_exception = 0;                            // EXCEPTION_SWI .. EXCEPTION_XRES (debugger_exception_hook) in this step
	bool last_wait = false;                            // the step ended in the SYNC / CWAI wait loop
	bool last_halted = false;                          // HALT / RESET asserted: nothing executed, 1 idle cycle charged
	s64 m_total = 0;

	m6809_ref() : DEV(machine_config(), ":cpu", nullptr, 1000000)
	{
		this->m_lic_func.f = [this](int s) { this->m_lic = s != 0; pin_log.push_back({PIN_LIC, s, this->cyc_now()}); };
		this->m_syncack_write_func.f = [this](int s) { pin_log.push_back({PIN_SYNCACK, s, this->cyc_now()}); };
	}

	// device_start(), then tag the three access paths of MAME's memory interface (arg / opcode / data)
	void power_up()
	{
		this->device_start();
		this->m_mintf->cprogram.kind = BK_ARG;
		this->m_mintf->csprogram.kind = BK_OPCODE;
		this->m_mintf->program.kind = BK_DATA;
		this->m_dummy_ptr = &this->m_dummy;
	}

	// memory (bench owned: r.mem[]); poke / load do not log
	void poke(u16 a, u8 d) { this->mem[a] = d; }
	u8 peek(u16 a) const { return this->mem[a]; }
	void load(u16 a, std::initializer_list<u8> v) { for (u8 b : v) this->mem[a++] = b; }
	void load(u16 a, const std::vector<u8> &v) { for (u8 b : v) this->mem[a++] = b; }

	// device_reset(), then the reset-vector fetch (MAME runs it as the first state of the next execute_one(): 4 cycles).
	// Returns its cycles; its bus accesses are in bus_log (stamps 1..4), call bus_log.clear() before / after as needed.
	void reset() override { reset_fetch(); }
	int reset_fetch()
	{
		this->device_reset();
		last_irq_entry = false; last_wait = false; last_halted = false; last_exception = 0; last_irq_line = -1;
		this->m_irq_cb_line = -1; this->m_exception = 0;
		last_cycles = run_one(); m_total += last_cycles;
		return last_cycles;
	}

	// ONE step = run to the next instruction boundary: one instruction, or one interrupt entry, or the reset-vector fetch,
	// or one idle cycle inside the SYNC / CWAI wait loop, or one idle cycle while HALT / RESET is asserted.
	int step()
	{
		this->flush_input_queue();
		last_irq_entry = false; last_wait = false; last_halted = false; last_exception = 0; last_irq_line = -1;
		this->m_irq_cb_line = -1; this->m_exception = 0;
		if (this->m_did_reset) { this->m_did_reset = false; return last_cycles; }   // RESET released: the step IS the reset-vector fetch (4 cycles)
		if (this->m_suspend) { last_halted = true; last_cycles = 1; m_total += 1; return 1; }
		last_cycles = run_one();
		m_total += last_cycles;
		last_irq_entry = this->m_irq_cb_line >= 0; last_irq_line = this->m_irq_cb_line;
		last_exception = this->m_exception;
		if (this->m_wait_hit) last_wait = true;
		return last_cycles;
	}
	s64 cycles_total() const { return m_total; }

	// state
	u8 a() const { return this->m_q.r.a; }
	u8 b() const { return this->m_q.r.b; }
	u16 d() const { return this->m_q.r.d; }
	u8 e() const { return this->m_q.r.e; }
	u8 f() const { return this->m_q.r.f; }
	u16 w() const { return this->m_q.r.w; }
	u32 q() const { return this->m_q.q; }
	u16 x() const { return this->m_x.w; }
	u16 y() const { return this->m_y.w; }
	u16 u() const { return this->m_u.w; }
	u16 s() const { return this->m_s.w; }
	u8 dp() const { return this->m_dp; }
	u8 cc() const { return this->m_cc; }
	u16 pc() const { return this->m_pc.w; }
	u16 v() const { if constexpr (is6309) return this->m_v.w; else return 0; }
	u8 md() const { if constexpr (is6309) return this->m_md; else return 0; }
	void set_pc(u16 x_) { this->m_pc.w = x_; } void set_x(u16 x_) { this->m_x.w = x_; } void set_y(u16 x_) { this->m_y.w = x_; }
	void set_u(u16 x_) { this->m_u.w = x_; } void set_s(u16 x_) { this->m_s.w = x_; }
	void set_a(u8 x_) { this->m_q.r.a = x_; } void set_b(u8 x_) { this->m_q.r.b = x_; }
	void set_d(u16 x_) { this->m_q.r.d = x_; } void set_dp(u8 x_) { this->m_dp = x_; } void set_cc(u8 x_) { this->m_cc = x_; }
	void set_e(u8 x_) { this->m_q.r.e = x_; } void set_f(u8 x_) { this->m_q.r.f = x_; } void set_w(u16 x_) { this->m_q.r.w = x_; }
	void set_v(u16 x_) { if constexpr (is6309) this->m_v.w = x_; }
	void set_md(u8 x_) { if constexpr (is6309) this->m_md = x_; }
	// the 6309 mode bit as MAME's hd6309_native_mode() sees it ($11 $3D LDMD)
	bool native() { return this->hd6309_native_mode(); }

private:
	int run_one()
	{
		this->m_budget = BUDGET; this->m_icount = BUDGET; this->m_seq = 0; this->m_wait_hit = false;
		// execute_one() runs ONE segment of MAME's state machine (a `return` inside %DIRECT / %NEG8 ... continues with the
		// state pushed by push_state() on the next call); the instruction is complete when the state stack is empty again.
		do this->execute_one(); while (this->execution_state_pending() && !this->m_wait_hit);
		int used = BUDGET - this->m_icount;
		if (this->m_wait_hit) { used = this->m_wait_used; if (used == 0) used = 1; }   // the wait loop eats the whole budget: report 1 idle cycle
		return used;
	}
};
'''

txt = SHIM_HEAD.replace('@@MD5@@', md5s) + decls + '\n' + '\n'.join(f_m6809 + f_hd + f_kn) + SHIM_TAIL.replace('@@NAMES@@', name_arrays)
open(out, 'w').write(txt)
print('wrote', out, len(txt.split('\n')), 'lines')
