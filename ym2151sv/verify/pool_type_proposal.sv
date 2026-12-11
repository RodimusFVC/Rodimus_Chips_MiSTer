// pool_type_proposal.sv -- the typedefs added to RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (2026-12-02; jt51_i_t /
// _o_t retired then). Kept as the record of the exact text; rtl/ym2151sv_fleet.sv is linted against the master itself.

// YM2151 OPM / YM2164 OPP FM (rtl/rodimus/ym2151sv, ours). rst is on the bus (first field, synchronous, high =
// power-on reset). ce = chip clock (phiM) enable: one sample per 64 ce (3.58 / 4 MHz boards). cs_n / we_n / rd_n / a0 /
// din = the chip's bus: a write happens when the /CS + /WR strobe ends, with A0 / D of its last clk (A0 0 = address,
// 1 = data); rd_n has no effect (dout is live: status for A0 = 1 with busy in bit 7, 0xFF for A0 = 0). ic_n = /IC:
// writes are ignored while it is low, the rising edge resets registers, voices and timers (tie 1 if the board never
// pulses it; the YM2164 has no /IC). Outputs: dout = read data, irq_n = /IRQ (timer A / B flags), left / right =
// sound (signed; 32768 = full scale), sample_ce = one clk when left / right change, ct1 / ct2 = the CT1 / CT2 output
// pins (register 1B bits 6 / 7), ovf = sticky: a bus event was dropped (write rate outside the chip README's contract)
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
} ym2151_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] left;
    logic signed [15:0] right;
    logic        sample_ce;
    logic        ct1;
    logic        ct2;
    logic        ovf;
} ym2151_o_t;
