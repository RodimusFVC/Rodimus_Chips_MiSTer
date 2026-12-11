// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/msm5232_fleet.sv is linted against.

// OKI MSM5232 (rtl/rodimus/msm5232, ours; per-board parameters on the instance: clock + capacitors, see its README).
// rst = power-on (MAME device_start + device_reset); sreset rising edge = MAME device_reset (machine reset). ce = chip
// clock enable. cs_n / wr_n: the write happens when the strobe (both low) ends, with a / din of its last clk.
// Outputs as MAME's 11 stream outputs: g1_* / g2_* group 2' 4' 8' 16' (signed, MAME float x 32768), solo8 / solo16
// (voice 7), noise (1 / 0); sample_ce = one clk per output sample (clock / 16); gate = GATE pin; ovf = sticky queue
// overflow (contract violated)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        sreset;
    logic        cs_n;
    logic        wr_n;
    logic  [3:0] a;
    logic  [7:0] din;
} msm5232_i_t;
typedef struct packed {
    logic signed [13:0] g1_2;
    logic signed [13:0] g1_4;
    logic signed [13:0] g1_8;
    logic signed [13:0] g1_16;
    logic signed [13:0] g2_2;
    logic signed [13:0] g2_4;
    logic signed [13:0] g2_8;
    logic signed [13:0] g2_16;
    logic signed [13:0] solo8;
    logic signed [13:0] solo16;
    logic        noise;
    logic        sample_ce;
    logic        gate;
    logic        ovf;
} msm5232_o_t;
