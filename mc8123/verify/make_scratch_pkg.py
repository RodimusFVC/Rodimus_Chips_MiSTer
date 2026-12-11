#!/usr/bin/env python3
# make_scratch_pkg.py <master chip_pool_pkg.sv> <pool_type_proposal.sv> <out> -- scratch copy of the master package with
# the proposed mc8123_i_t / mc8123_o_t inserted before `endpackage`. The master is only read.
import sys
master = open(sys.argv[1]).read()
prop = open(sys.argv[2]).read()
assert "mc8123_i_t" not in master, "the master already has mc8123_i_t: lint against it directly"
i = master.rindex("endpackage")
open(sys.argv[3], "w").write("// SCRATCH: master chip_pool_pkg.sv + mc8123/verify/pool_type_proposal.sv (lint only, not for any core)\n"
                             + master[:i] + "\n" + prop + "\n" + master[i:])
