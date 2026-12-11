// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package (with the master's own ay8910_i_t / ay8910_o_t taken out), which rtl/ay8910sv_fleet.sv is linted against.

// AY-3-8910 / 8912 / 8913 / YM2149 PSG (rtl/rodimus/ay8910sv, ours). rst is on the bus (first field, synchronous, high
// = reset): the core reset, or the board's sound reset. ce = the chip CLOCK pin enable (the AY clock; one sample per 8
// ce). sel = pin 26: 1 = normal, 0 = clock / 2 (YM2149 /SEL). bdir / bc2 / bc1 = the bus control pins (a 2-pin bdir /
// bc1 bus: bc2 = 1). ym = chip select of a TYPE 4 instance (1 = YM2149, 0 = AY-3-8910), taken while rst is high;
// ignored by TYPE 0-3; last field, so 0 = AY / no change and existing idle constants stay valid. Outputs: dout = read
// data (valid from a read's 2nd clk); ioa_out / iob_out = the value last sent to the port (0xFF while it is an input),
// ioa_wr / iob_wr = one-clk strobe when it is sent, ioa_oe / iob_oe = register 7 bits 6 / 7; ch_idx = 3 x 5-bit volume
// index (channel A in bits 4:0), ch_env = 1 when that index is an envelope step; ch_val = 3 x 16-bit per-channel output
// value, mix = 18-bit mixed output (chip README "Outputs"); sample = one clk when they change
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        sel;
    logic        bdir;
    logic        bc2;
    logic        bc1;
    logic  [7:0] din;
    logic  [7:0] ioa_in;
    logic  [7:0] iob_in;
    logic        ym;
} ay8910_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic  [7:0] ioa_out;
    logic  [7:0] iob_out;
    logic        ioa_wr;
    logic        iob_wr;
    logic        ioa_oe;
    logic        iob_oe;
    logic [14:0] ch_idx;
    logic  [2:0] ch_env;
    logic [47:0] ch_val;
    logic [17:0] mix;
    logic        sample;
} ay8910_o_t;
