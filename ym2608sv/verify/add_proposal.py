#!/usr/bin/env python3
# Copyright (C) 2026 Rodimus
# add_proposal.py <master chip_pool_pkg.sv> <pool_type_proposal.sv> <out> -- the master package with the proposed
# typedefs inserted before its endpackage (scratch copy for linting the fleet wrapper; the master is not touched).
import sys
pkg, prop, out = sys.argv[1:4]
t = open(pkg).read()
i = t.rfind('endpackage')
assert i > 0, 'no endpackage in ' + pkg
p = open(prop).read()
open(out, 'w').write(t[:i] + p + '\n' + t[i:])
