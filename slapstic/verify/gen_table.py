#!/usr/bin/env python3
"""Extract the 17 slapstic_data initializers from MAME slapstic.cpp and print the SV `slap_row` function body
(one 38-field row per chip, field order = MAME struct order). usage: python3 -B -I gen_table.py <slapstic.cpp>"""
import re, sys
src = open(sys.argv[1]).read()
src = src.replace("NO_BITWISE", ",".join(["{ UNKNOWN,UNKNOWN }"] * 7))
src = src.replace("NO_ADDITIVE", ",".join(["{ UNKNOWN,UNKNOWN }"] * 5))
src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
src = re.sub(r"//[^\n]*", "", src)
rows = {}
for m in re.finditer(r"slapstic_data atari_slapstic_device::slapstic(\d+)\s*=\s*\{(.*?)\};", src, re.S):
    body = m.group(2).replace("UNKNOWN", "0xffff")
    nums = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", body)]
    assert len(nums) == 38, (m.group(1), len(nums))
    rows[int(m.group(1))] = nums
assert sorted(rows) == [101] + list(range(103, 119)), sorted(rows)
for c in sorted(rows):
    print("            %d: slap_row = {%s};" % (c, ", ".join("16'h%04x" % v for v in rows[c])))
