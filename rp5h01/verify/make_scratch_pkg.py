#!/usr/bin/env python3
# make_scratch_pkg.py <master chip_pool_pkg.sv> <pool_type_proposal.sv> <out> -- a scratch copy of the master package
# with the proposed typedefs pasted in before `endpackage` (the master itself is never edited from here). If the master
# already has rp5h01_i_t, it is copied unchanged.
import sys
master, prop, out = sys.argv[1:4]
m = open(master).read()
if 'rp5h01_i_t' not in m:
    i = m.rindex('endpackage')
    m = m[:i] + open(prop).read() + '\n' + m[i:]
open(out, 'w').write(m)
