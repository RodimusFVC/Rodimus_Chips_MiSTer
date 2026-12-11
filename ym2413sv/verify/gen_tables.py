#!/usr/bin/env python3
# gen_tables.py <verify/mame dir> <rtl/ym2413sv.sv> [--check]
# Writes the RTL's constant tables (between the GENERATED TABLES markers of rtl/ym2413sv.sv) from MAME's ymfm source:
# (the sine / power / envelope-increment tables every ymfm chip shares are in the shared engine, fmsv/rtl/fmsv_tables.sv)
#   ksl_base   <- ymfm_opl.cpp opl_key_scale_atten()   fnum_to_atten[16]
#   inst_default <- ymfm_opl.cpp ym2413::s_default_instruments[0x90] (power-on content of the instrument RAM)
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
m = re.search(r"uint8_t const ym2413::s_default_instruments\[\]\s*=\s*\{(.*?)\};", opl, re.S)
inst_t = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]+", strip(m.group(1)))]
assert len(ksl_t) == 16 and len(inst_t) == 0x90
# the increment nibbles are all 0 / 1 / 2 / 4 / 8 (the RTL's attack step relies only on 4-bit values, not on this)

def func(name, aw, dw, vals, comment):
    lines = ["// %s" % comment,
             "function automatic [%d:0] %s(input [%d:0] a);" % (dw - 1, name, aw - 1),
             "    case (a)"]
    for k, v in enumerate(vals):
        lines.append("        %d'd%d: %s = %d'h%0*x;" % (aw, k, name, dw, (dw + 3) // 4, v))
    lines.append("        default: %s = %d'h0;" % (name, dw))
    lines.append("    endcase")
    lines.append("endfunction")
    return "\n".join(lines)

body = "\n\n".join([
    func("ksl_base", 4, 6, ksl_t, "key scale level base per F-number bits 8:5 (block 7 values)"),
    func("inst_default", 8, 8, inst_t, "power-on instrument table (15 melodic + 3 rhythm x 8 bytes)"),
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
    print("gen_tables: wrote %d ksl, %d instrument entries" % (len(ksl_t), len(inst_t)))
