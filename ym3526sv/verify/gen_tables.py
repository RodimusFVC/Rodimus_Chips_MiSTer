#!/usr/bin/env python3
# gen_tables.py <verify/mame dir> <rtl/ym3526sv.sv> [--check]
# Writes the RTL's constant tables (between the GENERATED TABLES markers of rtl/ym3526sv.sv) from MAME's ymfm source
# (adapted from ym2413sv/verify/gen_tables.py, ours):
#   ksl_base   <- ymfm_opl.cpp opl_key_scale_atten()   fnum_to_atten[16]
#   mult_x     <- ymfm_opl.cpp cache_operator_data():  ((m & 0xe) | bitfield(0xc2aa, m)) * 2, 0 -> 1
#   pm_step    <- ymfm_opl.cpp opl_clock_noise_and_lfo(): pm_scale[8]
# The sine / power / envelope-increment tables every ymfm chip shares are in the shared engine (fmsv/rtl/fmsv_tables.sv,
# fmsv/verify/gen_tables.py).
# With --check it only verifies that the RTL holds exactly these tables (exit 1 otherwise).
import re, sys

mame, rtl = sys.argv[1], sys.argv[2]
check = "--check" in sys.argv[3:]
opl = open(mame + "/3rdparty/ymfm/src/ymfm_opl.cpp").read()

def strip(s):
    return re.sub(r"//[^\n]*", "", s)

def table(src, name):
    m = re.search(name + r"\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", src, re.S)
    assert m, name
    return strip(m.group(1))

ksl_t = [int(x) for x in re.findall(r"\d+", table(opl, "fnum_to_atten"))]
pm_t = [int(x) for x in re.findall(r"-?\d+", table(opl, "pm_scale"))]
# multiple: the expression in opl_registers_base::cache_operator_data, checked to be the one evaluated here
m = re.search(r"cache\.multiple = \(\(multiple & 0xe\) \| bitfield\((0x[0-9a-fA-F]+), multiple\)\) \* 2;", opl)
assert m, "multiple expression"
mk = int(m.group(1), 16)
mult_t = [(((v & 0xe) | ((mk >> v) & 1)) * 2) or 1 for v in range(16)]
assert "if (cache.multiple == 0)\n\t\tcache.multiple = 1;" in opl
assert len(ksl_t) == 16 and len(pm_t) == 8
assert max(mult_t) < 32

def func(name, aw, dw, vals, comment, signed=False):
    sg = "signed " if signed else ""
    lines = ["// %s" % comment,
             "function automatic %s[%d:0] %s(input [%d:0] a);" % (sg, dw - 1, name, aw - 1),
             "    case (a)"]
    for k, v in enumerate(vals):
        if signed:
            lines.append("        %d'd%d: %s = %s%d'sd%d;" % (aw, k, name, "-" if v < 0 else "", dw, abs(v)))
        else:
            lines.append("        %d'd%d: %s = %d'h%0*x;" % (aw, k, name, dw, (dw + 3) // 4, v))
    lines.append("        default: %s = %d'%sh0;" % (name, dw, "s" if signed else ""))
    lines.append("    endcase")
    lines.append("endfunction")
    return "\n".join(lines)

body = "\n\n".join([
    func("ksl_base", 4, 6, ksl_t, "key scale level base per F-number bits 9:6 (block 7 values)"),
    func("mult_x", 4, 5, mult_t, "frequency multiple as an x.1 value (0.5, 1, 2, ... 10, 10, 12, 12, 15, 15)"),
    func("pm_step", 3, 5, pm_t, "vibrato step per eighth of the PM cycle (depth 1; depth 0 = this >>> 1)", signed=True),
])
BEGIN = "// BEGIN GENERATED TABLES (verify/gen_tables.py; do not edit by hand)\n"
END = "// END GENERATED TABLES\n"
src = open(rtl).read()
a = src.index(BEGIN) + len(BEGIN)
b = src.index(END)
new = src[:a] + body + "\n" + src[b:]
if check:
    if new != src:
        print("gen_tables: RTL tables differ from MAME's source")
        sys.exit(1)
    print("gen_tables: RTL tables match MAME's source")
else:
    open(rtl, "w").write(new)
    print("gen_tables: wrote %d ksl, %d mult, %d pm entries" % (len(ksl_t), len(mult_t), len(pm_t)))
