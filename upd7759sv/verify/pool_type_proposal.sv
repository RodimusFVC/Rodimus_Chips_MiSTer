// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/upd7759sv_fleet.sv is linted against.

// NEC uPD7759 / uPD7756 ADPCM speech (rtl/rodimus/upd7759sv, ours). rst = power-on state (first field, synchronous);
// ce = one pulse per chip clock (640 kHz). md = /MD level (1 = stand-alone, 0 = slave; a falling edge while idle starts
// a slave sample; 16B: NOT bit 7 of the control port), reset_n = /RESET level (16B: bit 6), start = ST level (a falling
// edge while idle starts the sample whose number is in the data latch, stand-alone only; tie 1 when unused), wr = one-clk
// data port write of din. ROM (stand-alone only): rom_req level with rom_a until the clk with rom_ack = 1 (rom_d taken
// then); the byte is fetched ahead, so any latency up to ~7 chip clocks costs nothing (DDR3 / ddr_rom byte port or a
// 1-clk BRAM). sample = output sample (signed, 256 = full scale), sample_ce = one clk per new sample (chip clock / 4).
// busy_n = /BUSY (16B: status bit 7), drq = DRQ (16B: a rising edge pulses the sound Z80's NMI)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        md;
    logic        reset_n;
    logic        start;
    logic        wr;
    logic  [7:0] din;
    logic        rom_ack;
    logic  [7:0] rom_d;
} upd7759_i_t;
typedef struct packed {
    logic        busy_n;
    logic        drq;
    logic        rom_req;
    logic [16:0] rom_a;
    logic signed [15:0] sample;
    logic        sample_ce;
} upd7759_o_t;
