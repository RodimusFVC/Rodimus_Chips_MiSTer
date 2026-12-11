#!/usr/bin/env python3
# make_scratch_pkg.py <master chip_pool_pkg.sv> <pool_type_proposal.sv> <out> -- scratch copy of the master package with
# the master's own ay8910_i_t / ay8910_o_t typedefs taken out (if present) and the proposed ones inserted before
# `endpackage`. The master is only read.
import re, sys
master = open(sys.argv[1]).read()
prop = open(sys.argv[2]).read()
master, n = re.subn(r'typedef\s+struct\s+packed\s*\{[^{}]*\}\s*ay8910_[io]_t\s*;', '', master)
i = master.rindex("endpackage")
open(sys.argv[3], "w").write("// SCRATCH: master chip_pool_pkg.sv + verify/pool_type_proposal.sv (lint only, not for any core; %d master AY "
                             "typedefs replaced)\n" % n + master[:i] + "\n" + prop + "\n" + master[i:])
