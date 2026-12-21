#!/usr/bin/env python3
# make_scratch_pkg.py <master chip_pool_pkg.sv> <pool_type_proposal.sv> <out> -- a scratch copy of the master package
# with its ym3526 typedef block (from the "// YM3526 OPL" comment to "} ym3526_o_t;") replaced by the proposal's, so
# rtl/ym3526sv_fleet.sv can be linted against the proposed (superset) types without editing the master.
import sys
master, prop, out = sys.argv[1:4]
m = open(master).read()
p = open(prop).read()
key, endk = "\n// YM3526 OPL / YM3812 OPL2", "\n} ym3526_o_t;"     # the block: a line starting so, to the struct end
a, b = m.index(key), m.index(endk) + len(endk)
pa, pb = p.index(key), p.rindex(endk) + len(endk)
open(out, "w").write(m[:a] + p[pa:pb] + m[b:])
