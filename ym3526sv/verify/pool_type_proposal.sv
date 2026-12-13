// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/ym3526sv_fleet.sv is linted against. One pair for every TYPE (YM3526 / YM3812 / run-time select).
// In the master since 2026-12-02; opl2 field (TYPE 2 select) added 2026-12-11. Kept equal to the master's text.

// YM3526 OPL / YM3812 OPL2 FM (rtl/rodimus/ym3526sv, ours). rst is on the bus (first field, synchronous, high =
// power-on reset). ce = chip clock (phiM) enable: one sample per 72 ce (maniach: 3 MHz). cs_n / we_n / rd_n / a0 /
// din = the chip's bus: a write happens when the /CS + /WR strobe ends, with A0 / D of its last clk (A0 0 = address,
// 1 = data); rd_n has no effect on these types (dout is live: status for A0 = 0, 0xFF for A0 = 1). ic_n = /IC: a
// falling edge resets registers, voices and timers (tie 1 if the board never pulses it). opl2 = chip select of a
// TYPE 2 instance (1 = YM3812, 0 = YM3526), taken while rst is high; ignored by TYPE 0 / 1; last field, so 0 = YM3526 /
// no change (tie 0 where unused). Outputs: dout = read data, irq_n = /IRQ (timer A / B flags), snd = sound (signed;
// 32768 = full scale), sample_ce = one clk when snd changes, ovf = sticky: a bus event was dropped (write rate outside
// the chip README's contract)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
    logic        opl2;
} ym3526_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] snd;
    logic        sample_ce;
    logic        ovf;
} ym3526_o_t;
