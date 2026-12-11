// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/ym2413sv_fleet.sv is linted against.

// YM2413 OPLL FM (rtl/rodimus/ym2413sv, ours). rst is on the bus (first field, synchronous, high = power-on reset).
// ce = chip clock (XIN) enable: one sample per 72 ce (atomicp / snapper: 5 MHz). cs_n / we_n / a0 / din = the chip's
// write bus: a write happens when the /CS + /WE strobe ends, with A0 / D of its last clk (A0 0 = address, 1 = data).
// ic_n = /IC: a falling edge resets registers and voices (tie 1 if the board never pulses it). inst_wr / inst_a /
// inst_d = instrument table load, byte inst_a (0..143) of the YM2413 instrument ROM (MAME: ym2413_instruments.bin);
// the chip powers up with ymfm's built-in table. Outputs: mo / ro = melody / rhythm stream values (signed;
// 32768 = 1.0 of the MAME stream, MAME routes both to the speaker at 1.0), sample_ce = one clk when they change,
// ovf = sticky: a bus event was dropped (write rate outside the chip README's contract)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
    logic        inst_wr;
    logic  [7:0] inst_a;
    logic  [7:0] inst_d;
} ym2413_i_t;

typedef struct packed {
    logic signed [15:0] mo;
    logic signed [15:0] ro;
    logic        sample_ce;
    logic        ovf;
} ym2413_o_t;
