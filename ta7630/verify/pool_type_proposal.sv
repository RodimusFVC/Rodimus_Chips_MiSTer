// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/ta7630_fleet.sv is linted against.

// Toshiba TA7630 volume (rtl/rodimus/ta7630, ours; the fleet wrapper is CH = 4, W = 18). rst = restart (outputs 0).
// Channel c: vol[4c+3:4c] = the 4-bit volume value (MAME set_channel_volume / set_device_volume argument & 15; 15 =
// gain 1.0), snd_in[18c+17:18c] = sample (two's complement), snd_out[18c+17:18c] = sample x MAME's gain, rounded half
// up. Channels are refreshed round robin, one per clk (latency <= 7 clk). Unused channels: tie vol and snd_in to 0
typedef struct packed {
    logic        rst;
    logic [15:0] vol;
    logic [71:0] snd_in;
} ta7630_i_t;
typedef struct packed {
    logic [71:0] snd_out;
} ta7630_o_t;
