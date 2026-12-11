// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;` (next to the existing jt03-shaped ym2203_i_t / _o_t, which stay as they are).
// verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the master package, which
// rtl/ym2203sv_fleet.sv is linted against.

// Yamaha YM2203 (rtl/rodimus/ym2203sv, ours; SSG inside, as ymfm models it). rst = power-on; ic_n falling edge = MAME
// device_reset. ce = master clock enable. cs_n / we_n: a write happens when the strobe ends, with a0 / din of its last
// clk; rd_n has no effect (dout is live: a0 = 0 status, 1 SSG register / port pins). Outputs as MAME's stream at
// OPN_FIDELITY_MED (clock / 12): ssg_a / b / c (0..16382) with sample_ce, fm (signed, x 32768) with fm_ce; ports:
// ioa_out / iob_out = registers 14 / 15, *_oe = register 7 bits 6 / 7, *_wr = MAME's port write callback (one clk)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        ic_n;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic  [7:0] din;
    logic  [7:0] ioa_in;
    logic  [7:0] iob_in;
} ym2203sv_i_t;
typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic  [7:0] ioa_out;
    logic  [7:0] iob_out;
    logic        ioa_oe;
    logic        iob_oe;
    logic        ioa_wr;
    logic        iob_wr;
    logic signed [15:0] fm;
    logic        fm_ce;
    logic [13:0] ssg_a;
    logic [13:0] ssg_b;
    logic [13:0] ssg_c;
    logic        sample_ce;
    logic        ovf;
} ym2203sv_o_t;
