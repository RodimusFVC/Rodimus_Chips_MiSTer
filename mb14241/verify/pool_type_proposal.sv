// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/mb14241_fleet.sv is linted against.

// Fujitsu MB14241 data shifter (rtl/rodimus/mb14241, ours). rst = device reset (window and count 0). cnt_wr / data_wr =
// one-clock write strobes of din (count: din[2:0], stored inverted; data: din enters the 15-bit window from the top).
// dout = (window >> count) & FF, combinational; there are no read side effects, so no read strobe
typedef struct packed {
    logic        rst;
    logic        cnt_wr;
    logic        data_wr;
    logic  [7:0] din;
} mb14241_i_t;
typedef struct packed {
    logic  [7:0] dout;
} mb14241_o_t;
