#!/usr/bin/env python3
# gen_ref.py -- builds v35_ref.h from MAME's own NEC V25 / V35 source (v35ref/mame/: v25.cpp, v25.h, v25instr.h,
# v25instr.hxx, v25priv.ipp, v25sfr.cpp, necinstr.h, necinstr.hxx, necmacro.h, necmodrm.h, necea.h).
# The MAME disassembler (necdasm.*) is not used.
#
# The device logic is NOT retyped.  Taken verbatim from the copied files:
#   * the enums / #defines in front of the class in v25.h, and the declarations of v25_common_device, v25_device and
#     v35_device, minus only the lines that need MAME's framework (disassembler, debugger state export, memory-space
#     config, execute_* clock / cycle overrides, devcb .bind() helpers, device_post_load) -- plus ONE injected block of
#     three declarations (ref_step_one / ref_psw / ref_rb, see INJECT) so the cut code can live inside the class;
#   * v25priv.ipp (enums, register macros, cycle macros, flag macros) from its namespace on, the typedefs / serial
#     tables / parity helper of v25.cpp, the dispatch table v25instr.h, the macro files necmacro.h, necea.h, necmodrm.h
#     (EA functions + tables), the two opcode files necinstr.hxx and v25instr.hxx WHOLE, and every member function of
#     v25.cpp and v25sfr.cpp except the framework-only ones (see SKIP);
#   * `inline` is prefixed to the table / function definitions so the header can be included once per TU;
#   * ref_step_one() = the body of v25_common_device::execute_run(), cut from it (shape asserted): the halt / wake
#     preamble followed by ONE iteration of its `while (m_icount>0)` loop.
# Hand-written here (SHIM_HEAD / SHIM_MID / SHIM_TAIL): the framework types the verbatim code names (cpu_device,
# address_map, address_space, devcb, emu_timer, attotime, ...), the three bench-owned memory spaces with a full access
# log, the timer scheduler, set_input_line() queued like diexec.cpp, and the v25_ref<DEV> bench wrapper.
# necinstr.h (the V30 dispatch table) is not used by V25 / V35 (v25instr.h has its own); only its md5 is recorded.
#
# usage: python3 -B -I gen_ref.py <mame dir> <out header>
import re, sys, os, hashlib

mame, out = sys.argv[1], sys.argv[2]

def rd(n):
    return open(os.path.join(mame, n)).read()

v25h = rd('v25.h'); v25c = rd('v25.cpp'); sfr = rd('v25sfr.cpp'); ipp = rd('v25priv.ipp')
tab_h = rd('v25instr.h'); v25hxx = rd('v25instr.hxx')
nechxx = rd('necinstr.hxx'); necmacro = rd('necmacro.h'); necea = rd('necea.h'); necmodrm = rd('necmodrm.h')

SRC_FILES = ('v25.cpp', 'v25.h', 'v25instr.h', 'v25instr.hxx', 'v25priv.ipp', 'v25sfr.cpp', 'necinstr.h',
             'necinstr.hxx', 'necmacro.h', 'necmodrm.h', 'necea.h')
EXPECT_MD5 = {
    'v25.cpp': 'a71564fbfe013d8b4c63332cf2d4e1b6', 'v25.h': '2f83fa6420dc2d4c3ac768901a39b150',
    'v25instr.h': '02407f3a544551cce76de0d618a50f5d', 'v25instr.hxx': 'd63721c71326cc6f0bde10d5d2469ac6',
    'v25priv.ipp': 'ed5314188272abd86c9c5d9c6fb3cbc4', 'v25sfr.cpp': 'c1f86278cdca5d2ea0b972971339c272',
    'necinstr.h': 'c7512824229b2909078baa83da1ee1d4', 'necinstr.hxx': '48871daf31e25d92e7aaf80e912b0360',
    'necmacro.h': '983550c7a04e7f123a8a2fcbb61b1e0c', 'necmodrm.h': '69e1c07935c07a8a4b0746b4a057874a',
    'necea.h': '9a45560c3b9fe3e9fe7655dff135d6c0'}
md5 = {n: hashlib.md5(open(os.path.join(mame, n), 'rb').read()).hexdigest() for n in SRC_FILES}
for n in SRC_FILES:
    assert md5[n] == EXPECT_MD5[n], 'MAME source %s changed (md5 %s): re-audit the cuts, then update EXPECT_MD5' % (n, md5[n])
md5s = ' '.join('%s %s' % (n, md5[n]) for n in SRC_FILES)

# licence holders, copied exactly from the source headers
for n in ('v25.cpp', 'v25.h', 'v25instr.h', 'v25instr.hxx', 'v25priv.ipp', 'v25sfr.cpp'):
    assert rd(n).startswith('// license:BSD-3-Clause\n// copyright-holders:Bryan McPhail, Alex W. Jackson\n'), n
for n in ('necinstr.h', 'necinstr.hxx', 'necmacro.h', 'necmodrm.h', 'necea.h'):
    assert rd(n).startswith('// license:BSD-3-Clause\n// copyright-holders:Bryan McPhail\n'), n

# ---------------------------------------------------------------- v25.h: enums + class declarations
a = v25h.index('#include "necdasm.h"\n') + len('#include "necdasm.h"\n')
b = v25h.index('class v25_common_device ')
enums = v25h[a:b]
assert 'NEC_INPUT_LINE_INTP0' in enums and 'V25_PENDING' in enums

def cut_class(src, name):
    m = re.search(r'^class %s\b[^\n]*\n\{\n.*?^\};\n' % name, src, re.S | re.M)
    assert m, name
    return m.group(0)

DROP_LINE = ('create_disassembler', 'get_mode', 'state_string_export', 'state_import', 'state_export', 'memory_space_config',
             'memory_translate', 'execute_min_cycles', 'execute_max_cycles', 'execute_clocks_to_cycles',
             'execute_cycles_to_clocks', 'execute_default_irq_vector', 'execute_input_edge_triggered', 'execute_run',
             '.bind()', 'device_post_load')

INJECT = ('\t// ---- injected by gen_ref.py (not MAME): bodies are generated below, see ref_step_one / ref_psw / ref_rb ----\n'
          '\tvoid ref_step_one();\n\tuint16_t ref_psw() const;\n\tuint8_t ref_rb() const;\n')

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

common = cut_class(v25h, 'v25_common_device')
hdr = 'class v25_common_device : public cpu_device, public nec_disassembler::config\n'
assert common.startswith(hdr)
common = 'class v25_common_device : public cpu_device\n' + common[len(hdr):]
common = clean_decl(common)
assert '.bind()' not in common and 'create_disassembler' not in common and 'execute_run' not in common
common = common.replace('public:\n', 'public:\n' + INJECT, 1)
assert INJECT in common
classes = common + '\n' + clean_decl(cut_class(v25h, 'v25_device')) + '\n' + clean_decl(cut_class(v25h, 'v35_device')) + '\n'

# ---------------------------------------------------------------- v25.cpp blocks
def between(src, start, end_marker, include_end=True):
    i = src.index(start)
    j = src.index(end_marker, i)
    return src[i:j + (len(end_marker) if include_end else 0)]

typedefs = between(v25c, 'typedef uint8_t BOOLEAN;', 'typedef uint32_t DWORD;\n')
assert typedefs.count('\n') == 4
logdef = '#define LOG_BUSLOCK (1 << 1)\n'
assert logdef in v25c
ipp_body = ipp[ipp.index('namespace {'):]
assert ipp_body.rstrip().endswith('} // anonymous namespace')
m = re.search(r'^static const uint32_t s_serial_irq\[2\]\[3\] =\n\{.*?\n\};\n', v25c, re.S | re.M)
assert m; serial_tab = m.group(0)
m = re.search(r'^// PRTY1:PRTY0 selects.*?^static uint8_t v25_parity_bit.*?^\}\n', v25c, re.S | re.M)
assert m; parity_fn = m.group(0)
alias = between(v25c, '// TODO: make V25 a subclass instead\n', '#define nec_common_device v25_common_device\n')
assert alias.count('\n') == 2
assert 'static uint8_t parity_table[256];\n' in v25c
parity_table = 'static uint8_t parity_table[256];\n'

# tables / macro files, `inline` prefixed where the definition needs it
assert tab_h.count('const v25_common_device::nec_ophandler v25_common_device::s_nec_instruction[256] =') == 1
dispatch = tab_h.replace('const v25_common_device::nec_ophandler v25_common_device::s_nec_instruction[256] =',
                         'inline const v25_common_device::nec_ophandler v25_common_device::s_nec_instruction[256] =')
ea, n1 = re.subn(r'^uint32_t nec_common_device::EA_', 'inline uint32_t nec_common_device::EA_', necea, flags=re.M)
assert n1 == 24, n1
ea, n2 = re.subn(r'^const nec_common_device::nec_eahandler nec_common_device::s_GetEA\[192\]=',
                 'inline const nec_common_device::nec_eahandler nec_common_device::s_GetEA[192]=', ea, flags=re.M)
assert n2 == 1

# the two opcode files, whole; definitions made inline
assert '#define OP(num,func_name) void nec_common_device::func_name()\n' in nechxx
nec_ops = nechxx.replace('#define OP(num,func_name) void nec_common_device::func_name()\n',
                         '#define OP(num,func_name) inline void nec_common_device::func_name()\n')
nec_ops, n3 = re.subn(r'^(void|uint8_t) nec_common_device::', r'inline \1 nec_common_device::', nec_ops, flags=re.M)
assert n3 == 15, n3     # 14 void + start_rep
assert len(re.findall(r'^OP\(', nechxx, re.M)) >= 200

# ---------------------------------------------------------------- member functions (v25.cpp + v25sfr.cpp)
FUNC = re.compile(r'^(?P<head>(?:[A-Za-z_][\w:<>,\s\*&]*?\s+)?'
                  r'(?P<cls>\w+)::(?P<name>~?\w+)\s*\((?:[^()]|\([^()]*\))*\)[^\n{;]*(?:\n\t(?:[:,]|//)[^\n]*)*)\n\{\n'
                  r'(?P<body>.*?)^\}\n', re.S | re.M)
TCM = re.compile(r'^(?P<head>TIMER_CALLBACK_MEMBER\((?P<cls>\w+)::(?P<name>\w+)\))\n\{\n(?P<body>.*?)^\}\n', re.S | re.M)
KEEP_CLS = {'v25_common_device', 'v25_device', 'v35_device'}
SKIP = {'memory_space_config', 'create_disassembler', 'state_string_export', 'state_import', 'state_export',
        'memory_translate', 'execute_run'}

def funcs_of(src):
    res = []
    for mm in list(FUNC.finditer(src)) + list(TCM.finditer(src)):
        assert '\n' not in mm.group('head').split(')')[0], mm.group('name')   # no merged matches
        if mm.group('cls') not in KEEP_CLS or mm.group('name') in SKIP:
            continue
        res.append((mm.start(), mm.group('cls'), mm.group('name'), 'inline ' + mm.group('head') + '\n{\n' + mm.group('body') + '}\n'))
    res.sort()
    return [(c, n, t) for _, c, n, t in res]

f_cpp = funcs_of(v25c)
f_sfr = funcs_of(sfr)

def count_defs(src):
    return (len(re.findall(r'^(?!\s|//|#|static|const|typedef)[^\n]*\b(?:v25_common_device|v25_device|v35_device)::\w+\s*\(', src, re.M))
            + len(re.findall(r'^TIMER_CALLBACK_MEMBER\(', src, re.M)))
skipped = lambda src: len(re.findall(r'^[^\n]*\bv25_common_device::(?:%s)\s*\(' % '|'.join(SKIP), src, re.M))
assert len(f_cpp) + skipped(v25c) == count_defs(v25c), (len(f_cpp), skipped(v25c), count_defs(v25c))
assert len(f_sfr) + skipped(sfr) == count_defs(sfr), (len(f_sfr), skipped(sfr), count_defs(sfr))
names_cpp = set('%s::%s' % (c, n) for c, n, _ in f_cpp)
names_sfr = set('%s::%s' % (c, n) for c, n, _ in f_sfr)
for need in ('v25_common_device::v25_common_device', 'v25_device::v25_device', 'v35_device::v35_device',
             'v25_common_device::device_start', 'v25_common_device::device_reset', 'v25_common_device::execute_set_input',
             'v25_common_device::nec_interrupt', 'v25_common_device::nec_bankswitch', 'v25_common_device::external_int',
             'v25_common_device::dma_process', 'v25_common_device::v25_timer_callback',
             'v25_common_device::serial_tx_callback', 'v25_common_device::serial_rx_callback',
             'v25_common_device::fetchop', 'v25_common_device::do_prefetch', 'v25_common_device::io_read_word',
             'v25_common_device::serial_bit_time'):
    assert need in names_cpp, need
for need in ('v25_common_device::ida_sfr_map', 'v25_common_device::v25_read_byte', 'v25_common_device::v25_write_word',
             'v25_common_device::tmc0_w', 'v25_common_device::prc_w', 'v25_common_device::idb_w',
             'v25_common_device::exic0_w', 'v25_common_device::wtc_w'):
    assert need in names_sfr, need
for bad in ('disasm', 'state_add_', 'validity'):
    assert not any(bad in t for _, _, t in f_cpp + f_sfr), bad
assert len(f_cpp) + len(f_sfr) > 120

# every function the class declares must have a definition somewhere (cpp, sfr, the two op files, the EA file)
defined = set(n for _, n, _ in f_cpp + f_sfr)
defined |= set(re.findall(r'^OP\([^,]*,\s*(\w+)\s*\)', nechxx + v25hxx, re.M))
defined |= set(re.findall(r'^inline (?:void|uint8_t) nec_common_device::(\w+)\(', nec_ops, re.M))
defined |= set(re.findall(r'^inline uint32_t nec_common_device::(\w+)\(', ea, re.M))
declared = set()
for ln in common.split('\n'):
    mm = re.match(r'\t(?:virtual |static |inline )?[\w:<>\*& ]+?\s+\**(\w+)\(', ln)
    if mm and not ln.strip().startswith(('typedef', 'auto', 'template')) and '{' not in ln:
        declared.add(mm.group(1))
missing = sorted(d for d in declared if d not in defined and d not in ('ref_step_one', 'ref_psw', 'ref_rb'))
assert not missing, missing

# ---------------------------------------------------------------- execute_run -> ref_step_one()
er = re.search(r'^void v25_common_device::execute_run\(\)\n\{\n(?P<pre>.*?)\n\twhile\(m_icount>0\)\n\t\{\n(?P<body>.*?)\n\t\}\n\}\n',
               v25c, re.S | re.M)
assert er, 'execute_run shape changed'
pre, body = er.group('pre'), er.group('body')
assert pre.lstrip().startswith('int pending = m_pending_irq & m_unmasked_irq;'), pre[:80]
assert pre.rstrip().endswith('return;\n\t}'), pre[-40:]
assert pre.count('m_halted') >= 8 and 'm_icount = 0;' in pre
for needle in ('dma_process();', 'external_int();', 'cont_rep();', 's_nec_instruction[fetchop()]', 'do_prefetch();',
               'dma_requested(0)', 'access_to_be_redone()', 'continue;', 'debugger_instruction_hook'):
    assert needle in body, needle
step_fn = ('inline void v25_common_device::ref_step_one()\n{\n' + pre.rstrip('\n') + '\n\n'
           '\t// one iteration of: while(m_icount>0) { ... }   (`continue` -> falls out of the do/while(0))\n'
           '\tdo\n\t{\n' + body + '\n\t} while (0);\n}\n')

# ---------------------------------------------------------------- name tables for the cycle CSV (mechanical)
hnames = re.findall(r'&v25_common_device::(\w+),?\s*/\*', tab_h)
assert len(hnames) == 256, len(hnames)
op_note = {}
for src in (nechxx, v25hxx):
    for mm in re.finditer(r'^OP\(\s*0x([0-9a-f]{2}),\s*(\w+)\s*\)(.*)$', src, re.M):
        rest = mm.group(3)
        lm = re.search(r'logerror\("(?:%06x: )?([^"\\]*)', rest)
        if lm and rest.rstrip().endswith('}'):
            op_note[mm.group(2)] = lm.group(1).strip()
op_note['i_invalid'] = 'Invalid Opcode'
m0f = re.search(r'^OP\( 0x0f, i_pre_v25  \) \{.*?^\}\n', v25hxx, re.S | re.M)
assert m0f
LABEL = {0x28: 'rol4', 0x2a: 'ror4', 0x2d: 'brkcs', 0x31: 'ins', 0x33: 'ext', 0x9e: 'stop'}
MACROS = ('ADD4S', 'SUB4S', 'CMP4S', 'MOVSPA', 'MOVSPB', 'RETRBI', 'TSKSW', 'FINT')
case0f = {}
for mm in re.finditer(r'^\s*case 0x([0-9a-f]{2})\s*:(.*)$', m0f.group(0), re.M):
    op, rest = int(mm.group(1), 16), mm.group(2)
    cm = re.search(r'/\*\s*(\w+)\s*\*/\s*$', rest)
    mac = [x for x in MACROS if re.search(r'\b%s\b' % x, rest)]
    if 'BITOP_BYTE' in rest or 'BITOP_WORD' in rest:
        assert cm, hex(op)
        mn = '%s1.%s.%s' % (cm.group(1).lower(), 'b' if 'BITOP_BYTE' in rest else 'w', 'cl' if 'Breg(CL)' in rest else 'imm')
    elif mac:
        mn = mac[0].lower()
    elif op in LABEL:
        mn = LABEL[op]
    else:
        raise AssertionError('no mnemonic for 0F %02x: %s' % (op, rest))
    lm = re.search(r'logerror\("(?:%06x: )?([^"\\]*)', rest)
    case0f[op] = (mn, lm.group(1).strip() if lm else '')
assert len(case0f) == 30, sorted(hex(k) for k in case0f)

def carr(name, vals):
    s = 'static const char *const %s[256] = {\n' % name
    for i in range(0, 256, 8):
        s += '\t' + ', '.join('"%s"' % v.replace('"', "'") for v in vals[i:i + 8]) + ',\n'
    return s + '};\n'
name_tables = (carr('v25_insn_names', hnames)
               + carr('v25_insn_notes', [op_note.get(h, '') for h in hnames])
               + carr('v25_0f_names', [case0f[i][0] if i in case0f else '' for i in range(256)])
               + carr('v25_0f_notes', [case0f[i][1] if i in case0f else '' for i in range(256)]))

# ---------------------------------------------------------------- macros defined by cut text: #undef'd again at the end
SHIM_MACROS = ['LOG', 'LOGMASKED', 'NAME', 'FUNC', 'DEVICE_SELF', 'ATTR_COLD', 'TIMER_CALLBACK_MEMBER', 'NATIVE_ENDIAN_VALUE_LE_BE']
undefs = []
for blob in (ipp_body, necmacro, necmodrm, nec_ops, v25hxx, tab_h, logdef, alias):
    for mm in re.finditer(r'^\s*#\s*define\s+(\w+)', blob, re.M):
        if mm.group(1) not in undefs:
            undefs.append(mm.group(1))
for u in SHIM_MACROS:
    if u not in undefs:
        undefs.append(u)
assert 'OP' in undefs and 'PC' in undefs and 'CLK' in undefs and 'nec_common_device' in undefs
undef_txt = ''.join('#undef %s\n' % u for u in undefs)

SHIM_HEAD = r'''// v35_ref.h -- GENERATED by gen_ref.py from MAME's NEC V25 / V35 sources (v35ref/mame).  Do not edit; rerun gen_ref.py.
// Reference model for the x86sv V35 lockstep bench: MAME's v25_device / v35_device (v25.cpp, v25sfr.cpp, ...), compiled
// standalone.  Include in exactly ONE translation unit.
// MAME source: license BSD-3-Clause; copyright-holders Bryan McPhail, Alex W. Jackson (v25.cpp, v25.h, v25instr.h,
// v25instr.hxx, v25priv.ipp, v25sfr.cpp); Bryan McPhail (necinstr.h, necinstr.hxx, necmacro.h, necmodrm.h, necea.h).
// md5 of the sources: @@MD5@@
//
// Between the VERBATIM markers: MAME's text (class declarations with framework-only lines removed, function bodies cut
// out by pattern and `inline` prefixed, the opcode / macro / table files whole).  Outside them: the shim.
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
#include <initializer_list>
#include <bit>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef uint32_t offs_t;

template <typename T, typename U> static inline constexpr T BIT(T x, U n) { return (x >> n) & 1; }
template <typename T, typename U, typename V> static inline constexpr T BIT(T x, U n, V w) { return (x >> n) & ((T(1) << w) - 1); }
template <typename T, typename U> static inline constexpr T make_bitmask(U n) { return T(n >= sizeof(T) * 8 ? ~T(0) : ((T(1) << n) - 1)); }

// logging: off (arguments are still evaluated for logerror(), as in MAME; LOG* macros are not)
#define LOG(...)        ((void)0)
#define LOGMASKED(...)  ((void)0)
#define NAME(x) x
#define FUNC(x) &x
#define DEVICE_SELF ""
#define ATTR_COLD
#define TIMER_CALLBACK_MEMBER(name) void name(s32 param)
#define NATIVE_ENDIAN_VALUE_LE_BE(le, be) (le)

enum { CLEAR_LINE = 0, ASSERT_LINE = 1, HOLD_LINE = 2, PULSE_LINE = 3 };
// numeric values of the special lines are the shim's own labels (the MAME code only uses the names)
enum { INPUT_LINE_NMI = 32, INPUT_LINE_RESET = 33, INPUT_LINE_HALT = 34 };
enum endianness_t { ENDIANNESS_LITTLE = 0, ENDIANNESS_BIG = 1 };
enum { AS_PROGRAM = 0, AS_DATA = 1, AS_IO = 2, AS_OPCODES = 3 };
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2, STATE_GENFLAGS = -3 };
enum { SUSPEND_REASON_HALT = 1, SUSPEND_REASON_RESET = 2, SUSPEND_REASON_DISABLE = 4, SUSPEND_REASON_CLOCK = 8 };

struct machine_config {};
typedef int device_type;
static constexpr device_type V25 = 1, V35 = 2;

class device_t
{
public:
	virtual ~device_t() {}
	std::map<std::string, void **> shared;        // shared-pointer registry: required_shared_ptr -> .share("tag")
};

// ---- time: the shim's attotime is a count of CLKIN clocks (what MAME's clocks_to_attotime() of this device is); one CPU
// ---- cycle ("state") is m_PCK clocks.  never = -1.
struct attotime
{
	s64 cyc = -1;
	attotime() {}
	explicit attotime(s64 c) : cyc(c) {}
	bool is_never() const { return cyc < 0; }
	template <typename I> attotime operator*(I n) const { return is_never() ? *this : attotime(cyc * (s64)n); }
	template <typename I> attotime operator/(I n) const { return is_never() ? *this : attotime(cyc / (s64)n); }
	static const attotime never;
};
inline const attotime attotime::never{};

class cpu_device;
struct emu_timer
{
	cpu_device *owner = nullptr;
	s64 due = -1, per = 0;                        // absolute CLKIN clock of expiry (-1 = off), period (0 = one shot)
	s32 param = 0;
	std::function<void(s32)> cb;
	inline void adjust(attotime first, int p = 0, attotime period = attotime::never);
};

// internal-RAM pointer a map entry's .share("tag") fills in
template <typename T> struct required_shared_ptr
{
	T *p = nullptr;
	required_shared_ptr(device_t &d, const char *tag) { d.shared[tag] = reinterpret_cast<void **>(&p); }
	T &operator[](std::size_t i) const { return p[i]; }
};

// ---- address map: MAME's ida_sfr_map() runs verbatim against this recorder
struct address_map_entry
{
	offs_t start = 0, end = 0;
	device_t *owner = nullptr;
	bool is_ram = false; std::string share_tag;
	bool w16 = false;                             // 16-bit handlers (offset = word offset within the entry)
	std::function<u8(offs_t)> rd8;                // offset = byte offset within the entry
	std::function<void(offs_t, u8)> wr8;
	std::function<u16(offs_t)> rd16;
	std::function<void(offs_t, u16, u16)> wr16;   // offset, data, mask
	address_map_entry &ram() { is_ram = true; return *this; }
	address_map_entry &share(const char *t) { share_tag = t; return *this; }
	template <class C> address_map_entry &r(u8 (C::*f)()) { C *o = static_cast<C *>(owner); rd8 = [o, f](offs_t) { return (o->*f)(); }; return *this; }
	template <class C> address_map_entry &r(u8 (C::*f)(offs_t)) { C *o = static_cast<C *>(owner); rd8 = [o, f](offs_t a) { return (o->*f)(a); }; return *this; }
	template <class C> address_map_entry &r(u16 (C::*f)()) { C *o = static_cast<C *>(owner); w16 = true; rd16 = [o, f](offs_t) { return (o->*f)(); }; return *this; }
	template <class C> address_map_entry &w(void (C::*f)(u8)) { C *o = static_cast<C *>(owner); wr8 = [o, f](offs_t, u8 d) { (o->*f)(d); }; return *this; }
	template <class C> address_map_entry &w(void (C::*f)(offs_t, u8)) { C *o = static_cast<C *>(owner); wr8 = [o, f](offs_t a, u8 d) { (o->*f)(a, d); }; return *this; }
	// a 16-bit handler without a mask argument is called with the (lane-shifted) data only, as MAME's delegate does
	template <class C> address_map_entry &w(void (C::*f)(u16)) { C *o = static_cast<C *>(owner); w16 = true; wr16 = [o, f](offs_t, u16 d, u16) { (o->*f)(d); }; return *this; }
	template <class C> address_map_entry &w(void (C::*f)(offs_t, u16, u16)) { C *o = static_cast<C *>(owner); w16 = true; wr16 = [o, f](offs_t a, u16 d, u16 m) { (o->*f)(a, d, m); }; return *this; }
	template <class R, class W> address_map_entry &rw(R rf, W wf) { r(rf); w(wf); return *this; }
};
struct address_map
{
	std::vector<address_map_entry> entries;
	device_t *owner = nullptr;
	address_map_entry &operator()(offs_t s, offs_t e) { entries.emplace_back(); entries.back().start = s; entries.back().end = e; entries.back().owner = owner; return entries.back(); }
};
struct address_map_constructor
{
	std::function<void(address_map &)> f;
	address_map_constructor() {}
	template <class C, class D> address_map_constructor(void (C::*m)(address_map &), D *o) : f([o, m](address_map &map) { (o->*m)(map); }) {}
};
struct address_space_config
{
	int dw = 8, aw = 8;
	address_map_constructor m_internal_map;
	address_space_config() {}
	address_space_config(const char *, endianness_t, int d, int a, int) : dw(d), aw(a) {}
	address_space_config(const char *, endianness_t, int d, int a, int, address_map_constructor m) : dw(d), aw(a), m_internal_map(m) {}
};

// ---- address spaces: everything the verbatim code reads or writes goes through one of these three, and is logged
struct address_space
{
	int dw = 8, aw = 20;
	virtual ~address_space() {}
	virtual u8 read_byte(offs_t a) = 0;
	virtual void write_byte(offs_t a, u8 d) = 0;
	virtual u16 read_word(offs_t a) = 0;
	virtual void write_word(offs_t a, u16 d) = 0;
	virtual u8 fetch_byte(offs_t a) { return read_byte(a); }
	int data_width() const { return dw; }
	int addr_width() const { return aw; }          // the ADDRESS bus width (20 for program), as in MAME
	template <class T> void cache(T &c) { c.bus = this; }
	template <class T> void specific(T &c) { c.bus = this; }
};
template <int H, int W, int S, endianness_t E> struct memory_access
{
	struct cache { address_space *bus = nullptr; u8 read_byte(offs_t a) { return bus->fetch_byte(a); } };
	struct specific
	{
		address_space *bus = nullptr;
		u8 read_byte(offs_t a) { return bus->read_byte(a); }
		u16 read_word(offs_t a) { return bus->read_word(a); }
		void write_byte(offs_t a, u8 d) { bus->write_byte(a, d); }
		void write_word(offs_t a, u16 d) { bus->write_word(a, d); }
	};
};

// ---- device callbacks (the bench hangs std::functions on them; unset reads return the constructor default)
struct devcb_read8
{
	std::function<u8(offs_t, u8)> f; u8 dflt = 0xff;
	devcb_read8(device_t &, u8 d) : dflt(d) {}
	u8 operator()(offs_t o = 0, u8 mask = 0xff) { return f ? f(o, mask) : dflt; }
};
struct devcb_write8
{
	std::function<void(offs_t, u8)> f;
	devcb_write8(device_t &) {}
	void operator()(u8 d) { if (f) f(0, d); }
	void operator()(offs_t o, u8 d) { if (f) f(o, d); }
};
struct devcb_read16
{
	std::function<u16(offs_t, u16)> f; u16 dflt = 0xffff;
	u16 operator()(offs_t o = 0, u16 mask = 0xffff) { return f ? f(o, mask) : dflt; }
	template <unsigned N> struct array
	{
		devcb_read16 e[N];
		array(device_t &, u16 d) { for (auto &x : e) x.dflt = d; }
		devcb_read16 &operator[](std::size_t i) { return e[i]; }
	};
};
struct devcb_write16
{
	std::function<void(offs_t, u16)> f;
	void operator()(offs_t o, u16 d) { if (f) f(o, d); }
	template <unsigned N> struct array
	{
		devcb_write16 e[N];
		array(device_t &) {}
		devcb_write16 &operator[](std::size_t i) { return e[i]; }
	};
};
struct devcb_write_line
{
	std::function<void(int)> f;
	void operator()(int s) { if (f) f(s); }
	template <unsigned N> struct array
	{
		devcb_write_line e[N];
		array(device_t &) {}
		devcb_write_line &operator[](std::size_t i) { return e[i]; }
	};
};

struct state_entry_stub
{
	template <typename... T> state_entry_stub &mask(T &&...) { return *this; }
	template <typename... T> state_entry_stub &formatstr(T &&...) { return *this; }
	state_entry_stub &noshow() { return *this; }
	state_entry_stub &callimport() { return *this; }
	state_entry_stub &callexport() { return *this; }
};
struct shim_machine { bool side_fx_disabled = false; bool side_effects_disabled() const { return side_fx_disabled; } };

// every access the model makes, in order.  space: 0 program (external), 1 data (internal: RAM + SFRs), 2 I/O (external).
// width = bytes moved (1 or 2); be = byte enables on a bus of the space's width (bit0 = even address byte, bit1 = odd);
// data = the value (byte or word, unshifted); cyc = CPU states consumed before the step, live = cyc + states charged so far
// in the step (MAME charges most CLKs at the END of a handler, so within one instruction `live` is mostly the start count);
// fetch = instruction-fetch byte (the model fetches opcode / operand BYTES; a real V35 fetches words).
enum { SP_PROG = 0, SP_DATA = 1, SP_IO = 2 };
struct acc_ev { u8 space; bool write; bool fetch; bool internal; u8 width; u8 be; u32 addr; u32 data; s64 cyc; s64 live; int seq; };

class cpu_device : public device_t
{
public:
	cpu_device(machine_config const &, device_type, const char *, device_t *, u32)
	{ prog.assign(0x100000, 0); io.assign(0x10000, 0); sp_prog.d = sp_io.d = sp_data.d = this; }
	virtual ~cpu_device() {}
	virtual void execute_set_input(int inputnum, int state) = 0;
	virtual void device_start() = 0;
	virtual void device_reset() = 0;

	// ---- set_input_line(): queued, applied (in order) at the start of the next step() -- what diexec.cpp's
	// ---- set_state_synced() / empty_event_queue() amount to.  RESET / HALT as the template (suspend on assert; RESET
	// ---- clear after assert = device reset + resume; HALT clear = resume).  PULSE_LINE = assert then clear.
	struct line_ev { int line, state; };
	std::vector<line_ev> m_input_queue;
	std::map<int, int> m_curstate;
	u32 m_suspend = 0;
	void set_input_line(int line, int state)
	{
		if (state == PULSE_LINE) { m_input_queue.push_back({line, ASSERT_LINE}); m_input_queue.push_back({line, CLEAR_LINE}); }
		else m_input_queue.push_back({line, state});
	}
	void flush_input_queue()
	{
		std::vector<line_ev> q; q.swap(m_input_queue);
		for (auto &e : q) {
			if (e.line == INPUT_LINE_RESET) {
				if (e.state != CLEAR_LINE) suspend(SUSPEND_REASON_RESET, true);
				else if (suspended(SUSPEND_REASON_RESET)) { reset(); resume(SUSPEND_REASON_RESET); }
			} else if (e.line == INPUT_LINE_HALT) {
				if (e.state == ASSERT_LINE) suspend(SUSPEND_REASON_HALT, true);
				else if (e.state == CLEAR_LINE) resume(SUSPEND_REASON_HALT);
			} else {
				m_curstate[e.line] = e.state;
				execute_set_input(e.line, e.state);
			}
		}
	}
	virtual void reset() { device_reset(); }
	void suspend(u32 r, bool) { m_suspend |= r; }
	void resume(u32 r) { m_suspend &= ~r; }
	bool suspended(u32 mask) const { return (m_suspend & mask) != 0; }

	// interrupt acknowledge: the bench's irq_ack hook gives the vector (default 0xff = execute_default_irq_vector()
	// of the V25 core); a HOLD_LINE input is cleared on acknowledge, as diexec's standard_irq_callback does
	std::function<int(int, offs_t)> irq_ack;
	int standard_irq_callback(int irqline, offs_t pc)
	{
		int vec = irq_ack ? irq_ack(irqline, pc) : 0xff;
		if (m_curstate.count(irqline) && m_curstate[irqline] == HOLD_LINE) { m_curstate[irqline] = CLEAR_LINE; execute_set_input(irqline, CLEAR_LINE); }
		return vec;
	}
	void debugger_instruction_hook(offs_t) {}
	void debugger_exception_hook(int) {}
	void debugger_wait_hook() {}
	void notify_clock_changed() {}
	template <typename... T> void logerror(T &&...) const {}     // arguments ARE evaluated, as in MAME
	template <typename... T> void save_item(T &&...) {}
	template <typename V = int, typename... T> state_entry_stub state_add(int, T &&...) { return state_entry_stub(); }
	void set_icountptr(int &i) { m_icountp = &i; }
	const char *tag() const { return ":cpu"; }
	shim_machine &machine() { return m_machine; }
	attotime clocks_to_attotime(u64 c) const { return attotime((s64)c); }

	// ---- bench-owned memory.  prog: 1 MB program space, io: 64 KB I/O space.  Optional byte-level hooks replace the arrays.
	std::vector<u8> prog, io;
	std::function<u8(u32)> prog_rd8, io_rd8;
	std::function<void(u32, u8)> prog_wr8, io_wr8;
	std::vector<acc_ev> acc_log; bool log_bus = true;
	// I/O retry (access_to_be_redone): the hook sees every I/O access and returns true to request a redo of THAT access
	std::function<bool(const acc_ev &)> redo_hook;
	bool m_redo = false;
	bool access_to_be_redone_noclear() const { return m_redo; }
	bool access_to_be_redone() { bool r = m_redo; m_redo = false; return r; }

	// ---- time.  m_cyc / m_clk = CPU states / CLKIN clocks consumed before the current step.
	s64 m_cyc = 0, m_clk = 0;
	int m_budget = 0, m_step_pck = 1, m_seq = 0;
	int *m_icountp = nullptr; const u8 *m_pckp = nullptr;
	bool m_in_cb = false; s64 m_cb_now = 0;
	s64 live() const { return m_icountp ? m_budget - *m_icountp : 0; }
	s64 now_clk() const { return m_in_cb ? m_cb_now : m_clk + live() * m_step_pck; }
	std::vector<std::unique_ptr<emu_timer>> m_timers;
	template <class C, class D> emu_timer *timer_alloc(void (C::*f)(s32), D *o)
	{
		m_timers.push_back(std::make_unique<emu_timer>()); emu_timer *t = m_timers.back().get();
		t->owner = this; t->cb = [o, f](s32 p) { (o->*f)(p); }; return t;
	}
	// fire every timer whose expiry is <= `until` (CLKIN clocks), earliest first; the callbacks see now = their own expiry
	void fire_timers(s64 until)
	{
		for (;;) {
			emu_timer *best = nullptr;
			for (auto &t : m_timers) if (t->due >= 0 && t->due <= until && (!best || t->due < best->due)) best = t.get();
			if (!best) break;
			s64 d = best->due; s32 p = best->param;
			best->due = best->per > 0 ? d + best->per : -1;
			m_in_cb = true; m_cb_now = d; best->cb(p); m_in_cb = false;
		}
	}

	// ---- the three spaces
	struct prog_space_t : address_space
	{
		cpu_device *d = nullptr;
		u8 raw(u32 a) { return d->prog_rd8 ? d->prog_rd8(a) : d->prog[a]; }
		void put(u32 a, u8 v) { if (d->prog_wr8) d->prog_wr8(a, v); else d->prog[a] = v; }
		u8 rd1(offs_t a, bool fetch) { a &= 0xfffff; u8 v = raw(a); d->log(SP_PROG, false, fetch, 1, a, v); return v; }
		u8 read_byte(offs_t a) override { return rd1(a, false); }
		u8 fetch_byte(offs_t a) override { return rd1(a, true); }
		void write_byte(offs_t a, u8 v) override { a &= 0xfffff; put(a, v); d->log(SP_PROG, true, false, 1, a, v); }
		u16 read_word(offs_t a) override
		{
			a &= 0xfffff;
			if (dw == 16 && !(a & 1)) { u16 v = raw(a) | (raw((a + 1) & 0xfffff) << 8); d->log(SP_PROG, false, false, 2, a, v); return v; }
			u16 lo = read_byte(a); return lo | (read_byte(a + 1) << 8);
		}
		void write_word(offs_t a, u16 v) override
		{
			a &= 0xfffff;
			if (dw == 16 && !(a & 1)) { put(a, (u8)v); put((a + 1) & 0xfffff, v >> 8); d->log(SP_PROG, true, false, 2, a, v); return; }
			write_byte(a, (u8)v); write_byte(a + 1, v >> 8);
		}
	};
	struct io_space_t : address_space
	{
		cpu_device *d = nullptr;
		u8 raw(u32 a) { return d->io_rd8 ? d->io_rd8(a) : d->io[a]; }
		void put(u32 a, u8 v) { if (d->io_wr8) d->io_wr8(a, v); else d->io[a] = v; }
		void redo(const acc_ev &ev) { if (d->redo_hook && d->redo_hook(ev)) d->m_redo = true; }
		u8 read_byte(offs_t a) override { a &= 0xffff; u8 v = raw(a); redo(d->log(SP_IO, false, false, 1, a, v)); return v; }
		void write_byte(offs_t a, u8 v) override { a &= 0xffff; put(a, v); redo(d->log(SP_IO, true, false, 1, a, v)); }
		u16 read_word(offs_t a) override
		{
			a &= 0xffff;
			if (dw == 16 && !(a & 1)) { u16 v = raw(a) | (raw((a + 1) & 0xffff) << 8); redo(d->log(SP_IO, false, false, 2, a, v)); return v; }
			u16 lo = read_byte(a); return lo | (read_byte(a + 1) << 8);
		}
		void write_word(offs_t a, u16 v) override
		{
			a &= 0xffff;
			if (dw == 16 && !(a & 1)) { put(a, (u8)v); put((a + 1) & 0xffff, v >> 8); redo(d->log(SP_IO, true, false, 2, a, v)); return; }
			write_byte(a, (u8)v); write_byte(a + 1, v >> 8);
		}
	};
	struct dent { address_map_entry m; std::shared_ptr<std::vector<u8>> blk; };
	struct data_space_t : address_space
	{
		cpu_device *d = nullptr;
		std::vector<dent> ents; std::vector<int> idx;
		u8 lane_rd(u32 a)                                  // one byte lane, no log
		{
			int i = idx[a]; if (i < 0) return 0;
			dent &e = ents[i];
			if (e.m.is_ram) return (*e.blk)[a - e.m.start];
			if (e.m.w16) { if (!e.m.rd16) return 0; u16 w = e.m.rd16((a - e.m.start) >> 1); return (a & 1) ? (w >> 8) : (w & 0xff); }
			return e.m.rd8 ? e.m.rd8(a - e.m.start) : 0;
		}
		void lane_wr(u32 a, u8 v)
		{
			int i = idx[a]; if (i < 0) return;
			dent &e = ents[i];
			if (e.m.is_ram) { (*e.blk)[a - e.m.start] = v; return; }
			if (e.m.w16) { if (e.m.wr16) { int sh = (a & 1) * 8; e.m.wr16((a - e.m.start) >> 1, (u16)(v << sh), (u16)(0xff << sh)); } return; }
			if (e.m.wr8) e.m.wr8(a - e.m.start, v);
		}
		u8 read_byte(offs_t a) override { a &= 0x1ff; u8 v = lane_rd(a); d->log(SP_DATA, false, false, 1, a, v); return v; }
		void write_byte(offs_t a, u8 v) override { a &= 0x1ff; lane_wr(a, v); d->log(SP_DATA, true, false, 1, a, v); }
		bool whole16(u32 a) { int i = idx[a]; return i >= 0 && ents[i].m.w16 && !(a & 1) && a + 1 <= ents[i].m.end; }
		u16 read_word(offs_t a) override
		{
			a &= 0x1ff; u16 v;
			if (a & 1) { u16 lo = read_byte(a); return lo | (read_byte((a + 1) & 0x1ff) << 8); }
			if (whole16(a)) { dent &e = ents[idx[a]]; v = e.m.rd16 ? e.m.rd16((a - e.m.start) >> 1) : 0; }
			else v = lane_rd(a) | (lane_rd(a + 1) << 8);
			d->log(SP_DATA, false, false, 2, a, v); return v;
		}
		void write_word(offs_t a, u16 v) override
		{
			a &= 0x1ff;
			if (a & 1) { write_byte(a, (u8)v); write_byte((a + 1) & 0x1ff, v >> 8); return; }
			if (whole16(a)) { dent &e = ents[idx[a]]; if (e.m.wr16) e.m.wr16((a - e.m.start) >> 1, v, 0xffff); }
			else { lane_wr(a, (u8)v); lane_wr(a + 1, v >> 8); }
			d->log(SP_DATA, true, false, 2, a, v);
		}
	};
	prog_space_t sp_prog; io_space_t sp_io; data_space_t sp_data;
	address_space &space(int n) { return n == AS_PROGRAM ? (address_space &)sp_prog : n == AS_DATA ? (address_space &)sp_data : (address_space &)sp_io; }
	acc_ev log(int sp, bool wr, bool fetch, int width, u32 a, u32 v)
	{
		int dwid = sp == SP_PROG ? sp_prog.dw : sp == SP_IO ? sp_io.dw : 16;
		u8 be = width == 2 ? 3 : (dwid == 16 ? (1 << (a & 1)) : 1);
		acc_ev ev{(u8)sp, wr, fetch, sp == SP_DATA, (u8)width, be, a, v, m_cyc, m_cyc + live(), m_seq++};
		if (log_bus) acc_log.push_back(ev);
		return ev;
	}
	// build the internal data space from MAME's ida_sfr_map (called by the bench's power_up)
	std::vector<std::shared_ptr<std::vector<u8>>> m_ram_blocks;
	void build_data_space(address_map &map)
	{
		sp_data.ents.clear(); sp_data.idx.assign(0x200, -1);
		for (auto &e : map.entries) {
			dent de; de.m = e;
			if (e.is_ram) {
				de.blk = std::make_shared<std::vector<u8>>(e.end - e.start + 1, 0); m_ram_blocks.push_back(de.blk);
				if (!e.share_tag.empty()) { auto it = shared.find(e.share_tag); assert(it != shared.end()); *it->second = de.blk->data(); }
			}
			sp_data.ents.push_back(de);
			for (offs_t a = e.start; a <= e.end; a++) sp_data.idx[a] = (int)sp_data.ents.size() - 1;
		}
	}
	shim_machine m_machine;
};

inline void emu_timer::adjust(attotime first, int p, attotime period)
{
	due = first.is_never() ? -1 : owner->now_clk() + first.cyc;
	per = period.is_never() ? 0 : period.cyc;
	param = p;
}

@@ENUMS@@
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wreorder"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
// ============================ VERBATIM from MAME ============================
'''

SHIM_MID = r'''
// ============================ end VERBATIM ============================
#pragma GCC diagnostic pop

// ---- shim-side bodies of the three injected declarations (they use MAME's own macros)
inline uint16_t v25_common_device::ref_psw() const { return CompressFlags(); }
inline uint8_t v25_common_device::ref_rb() const { return RB; }

// register access without the macros (usable after they are #undef'd below): current bank, word / byte / segment
inline u16 &v25_wreg(v25_common_device &d, int idx) { return d.m_internal_ram[d.m_RBW + idx]; }
inline u8 &v25_breg(v25_common_device &d, int idx) { return reinterpret_cast<u8 *>(&d.m_internal_ram[0])[d.m_RBB + idx]; }

// name tables for the cycle CSV, cut mechanically from the dispatch table / the 0F case labels (see gen_ref.py)
@@NAMES@@
'''

SHIM_TAIL = r'''
// ---- the bench wrapper
struct port_ev { int port; u8 data; s64 clk; };        // 0 = P0, 1 = P1, 2 = P2 (value as the model's callback gets it)
struct line_ev2 { int line; int state; s64 clk; };     // serial TxD (line 0 / 1) level changes, TC pulses (line 2 / 3 = TC0 / TC1)
struct dma_ev { int ch; bool write; u32 addr; u16 data; s64 clk; };

template <class DEV>
class v25_ref : public DEV
{
public:
	std::vector<port_ev> port_log;
	std::vector<line_ev2> pin_log;                     // TxD0 / TxD1 (line 0 / 1), TC0 / TC1 (line 2 / 3)
	std::vector<dma_ev> dma_log;
	u8 port_in[4] = {0xff, 0xff, 0xff, 0xff};          // value a P0 / P1 / P2 / PT read sees (P1: upper nibble only is used)
	std::function<u8()> port_in_cb[4];                 // or a callback (wins)
	std::function<u16(offs_t)> dma_rd[2];              // DMA I/O-to-memory source (default: 0xffff)
	std::function<void(offs_t, u16)> dma_wr[2];
	int last_cycles = 0;

	v25_ref() : DEV(machine_config(), ":cpu", nullptr, 16000000)
	{
		this->m_pckp = &this->m_PCK;
		this->m_icountp = &this->m_icount;
		this->m_p0_in.f = [this](offs_t, u8) { return port_in_cb[0] ? port_in_cb[0]() : port_in[0]; };
		this->m_p1_in.f = [this](offs_t, u8) { return port_in_cb[1] ? port_in_cb[1]() : port_in[1]; };
		this->m_p2_in.f = [this](offs_t, u8) { return port_in_cb[2] ? port_in_cb[2]() : port_in[2]; };
		this->m_pt_in.f = [this](offs_t, u8) { return port_in_cb[3] ? port_in_cb[3]() : port_in[3]; };
		this->m_p0_out.f = [this](offs_t, u8 d) { port_log.push_back({0, d, this->now_clk()}); };
		this->m_p1_out.f = [this](offs_t, u8 d) { port_log.push_back({1, d, this->now_clk()}); };
		this->m_p2_out.f = [this](offs_t, u8 d) { port_log.push_back({2, d, this->now_clk()}); };
		for (int i = 0; i < 2; i++) {
			this->m_txd_handler[i].f = [this, i](int s) { pin_log.push_back({i, s, this->now_clk()}); };
			this->m_tc_handler[i].f = [this, i](int s) { pin_log.push_back({2 + i, s, this->now_clk()}); };
			this->m_dma_read[i].f = [this, i](offs_t a, u16) { u16 v = dma_rd[i] ? dma_rd[i](a) : 0xffff; dma_log.push_back({i, false, a, v, this->now_clk()}); return v; };
			this->m_dma_write[i].f = [this, i](offs_t a, u16 d) { dma_log.push_back({i, true, a, d, this->now_clk()}); if (dma_wr[i]) dma_wr[i](a, d); };
		}
	}

	// power-on: build the three spaces (program: 16-bit for V35 / 8-bit for V25, 20-bit address; I/O 16-bit address;
	// data: MAME's ida_sfr_map), device_start().  Fill prog[] afterwards, then reset().
	void power_up()
	{
		this->sp_prog.dw = this->m_program_config.dw; this->sp_prog.aw = this->m_program_config.aw;
		this->sp_io.dw = this->m_io_config.dw;        this->sp_io.aw = this->m_io_config.aw;
		this->sp_data.dw = this->m_data_config.dw;    this->sp_data.aw = this->m_data_config.aw;
		address_map map; map.owner = this;
		assert(this->m_data_config.m_internal_map.f);
		this->m_data_config.m_internal_map.f(map);
		this->build_data_space(map);
		this->device_start();
	}
	// power-on style device_reset(): clears suspension, queued inputs and the access log position
	void reset() override
	{
		this->m_suspend = 0; this->m_input_queue.clear(); this->m_curstate.clear();
		this->m_seq = 0; this->m_step_pck = this->m_PCK; this->m_budget = this->m_icount;
		DEV::reset();
	}

	// ONE iteration of v25_common_device::execute_run()'s loop with a one-cycle budget (m_icount = 1): the queued input-line
	// events are applied first (diexec order); then ref_step_one() runs the halt / wake preamble and one loop iteration --
	// one instruction (or one continued REP element, one DMA transfer, or one idle cycle while halted), preceded inside the
	// same iteration by an interrupt entry if one is pending and allowed.  Returns the CPU states (clocks of the V25's own
	// divided clock, i.e. MAME's m_icount) it consumed; 0 while a HALT / RESET line suspends the CPU.  Timers whose expiry
	// is <= the new time then fire (see README: granularity = one step).
	int step()
	{
		this->flush_input_queue();
		this->m_seq = 0; last_cycles = 0;
		if (this->m_suspend) return 0;
		this->m_step_pck = this->m_PCK;
		this->m_budget = 1; this->m_icount = 1;
		this->ref_step_one();
		last_cycles = this->m_budget - this->m_icount;
		this->m_cyc += last_cycles; this->m_clk += (s64)last_cycles * this->m_step_pck;
		this->m_budget = this->m_icount;
		this->fire_timers(this->m_clk);
		return last_cycles;
	}
	s64 cycles_total() const { return this->m_cyc; }     // CPU states
	s64 clk_total() const { return this->m_clk; }        // CLKIN clocks

	// ---- bench access to memory (no log, no side effects)
	u8 *iram() { return reinterpret_cast<u8 *>(&this->m_internal_ram[0]); }
	u16 *iram16() { return &this->m_internal_ram[0]; }
	void poke(u32 a, u8 d) { this->prog[a & 0xfffff] = d; }
	u8 peek(u32 a) { return this->prog[a & 0xfffff]; }
	void load(u32 a, std::initializer_list<int> bytes) { for (int b : bytes) poke(a++, (u8)b); }
	void poke16(u32 a, u16 d) { poke(a, (u8)d); poke(a + 1, d >> 8); }
	u16 peek16(u32 a) { return peek(a) | (peek(a + 1) << 8); }
	// internal data space (internal RAM + SFRs) without side effects / log: 9-bit address
	u8 dpeek(u32 a) { bool l = this->log_bus; this->log_bus = false; this->m_machine.side_fx_disabled = true;
		u8 v = this->sp_data.read_byte(a); this->m_machine.side_fx_disabled = false; this->log_bus = l; return v; }

	// ---- state (current register bank)
	u16 ip() const { return this->m_ip; }
	u16 &wr(int idx) { return v25_wreg(*this, idx); }
	u8 &br(int idx) { return v25_breg(*this, idx); }
	u16 aw() { return wr(AW); } u16 cw() { return wr(CW); } u16 dw() { return wr(DW); } u16 bw() { return wr(BW); }
	u16 sp() { return wr(SP); } u16 bp() { return wr(BP); } u16 ix() { return wr(IX); } u16 iy() { return wr(IY); }
	u16 ps() { return wr(PS); } u16 ss() { return wr(SS); } u16 ds0() { return wr(DS0); } u16 ds1() { return wr(DS1); }
	u8 al() { return br(AL); } u8 ah() { return br(AH); } u8 cl() { return br(CL); }
	u16 psw() const { return this->ref_psw(); }
	u8 rb() const { return this->ref_rb(); }
	u32 phys_pc() { return ((u32)ps() << 4) + this->m_ip; }
	void set_cs_ip(u16 cs, u16 ip_) { wr(PS) = cs; this->m_ip = ip_; this->m_prev_ip = ip_; this->m_prefetch_reset = 1; }
	struct snap_t {
		u16 ip, aw, cw, dw, bw, sp, bp, ix, iy, ds1, ps, ss, ds0, psw; u8 rb, mf, halted, ispr, irqs; u32 pending, unmasked, idb; s64 cycles;
	};
	snap_t snap()
	{
		snap_t s; std::memset(&s, 0, sizeof s);
		s.ip = ip(); s.aw = aw(); s.cw = cw(); s.dw = dw(); s.bw = bw(); s.sp = sp(); s.bp = bp(); s.ix = ix(); s.iy = iy();
		s.ds1 = ds1(); s.ps = ps(); s.ss = ss(); s.ds0 = ds0(); s.psw = psw(); s.rb = rb(); s.mf = this->m_MF; s.halted = this->m_halted;
		s.ispr = this->m_ISPR; s.irqs = this->m_IRQS; s.pending = this->m_pending_irq; s.unmasked = this->m_unmasked_irq;
		s.idb = this->m_IDB; s.cycles = this->m_cyc;
		return s;
	}
};
typedef v25_ref<v35_device> v35_model;
typedef v25_ref<v25_device> v25_model;

@@UNDEFS@@'''

enum_txt = enums
text = SHIM_HEAD.replace('@@MD5@@', md5s).replace('@@ENUMS@@', enum_txt)
text += classes + '\n'
text += '// ---- v25.cpp: typedefs, interrupt-source / register enums + macros (v25priv.ipp), tables, helpers ----\n'
text += typedefs + logdef + '\n' + ipp_body + '\n' + serial_tab + '\n' + parity_fn + '\n' + alias + '\n'
text += '// ---- v25instr.h: dispatch table ----\n' + dispatch + '\n'
text += '// ---- necmacro.h ----\n' + necmacro + '\n'
text += '// ---- necea.h ----\n' + ea + '\n'
text += '// ---- necmodrm.h ----\n' + necmodrm + '\n'
text += parity_table + '\n'
text += '// ---- necinstr.hxx ----\n' + nec_ops + '\n'
text += '// ---- v25instr.hxx ----\n' + v25hxx + '\n'
text += '// ---- v25.cpp: functions ----\n'
for c, n, t in f_cpp:
    text += t + '\n'
text += '// ---- v25.cpp: execute_run(), cut into ref_step_one() ----\n' + step_fn + '\n'
text += '// ---- v25sfr.cpp: functions ----\n'
for c, n, t in f_sfr:
    text += t + '\n'
text += SHIM_MID.replace('@@NAMES@@', name_tables)
text += SHIM_TAIL.replace('@@UNDEFS@@', undef_txt)
open(out, 'w').write(text)
print('wrote %s: %d lines; v25.cpp functions %d, v25sfr.cpp functions %d, 0F cases %d' % (out, text.count('\n'), len(f_cpp), len(f_sfr), len(case0f)))
