// Yamaha YM2608 OPNA (rtl/rodimus/ym2608sv on ym2203sv_core OPNA + fmsv, ours; SSG inside the chip). rst = power-on;
// ic_n falling edge = /IC reset. ce = master clock enable (8 MHz on wc90). cs_n / we_n: a write happens when the
// strobe ends, with a1 / a0 / din of its last clk; cs_n / rd_n: a read's side effects (upper status, ADPCM-B data)
// happen when the strobe ends, dout is live for the current a1 / a0. ra_* = the chip's internal rhythm ROM (8 KB),
// mb_* = ADPCM-B memory (byte address, mb_we = write): request held with the address until the clk of the ack, low
// >= 1 clk between requests. Outputs at clock / 24: fm_l / fm_r (FM + ADPCM, signed, 32768 = full scale) with fm_ce,
// ssg (SSG mixed, 0..32764) with sample_ce; ports as ym2203sv_o_t
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        ic_n;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic        a1;
    logic  [7:0] din;
    logic  [7:0] ioa_in;
    logic  [7:0] iob_in;
    logic        ra_ack;
    logic  [7:0] ra_data;
    logic        mb_ack;
    logic  [7:0] mb_rdata;
} ym2608_i_t;
typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic  [7:0] ioa_out;
    logic  [7:0] iob_out;
    logic        ioa_oe;
    logic        iob_oe;
    logic        ioa_wr;
    logic        iob_wr;
    logic        ra_req;
    logic [12:0] ra_addr;
    logic        mb_req;
    logic        mb_we;
    logic [23:0] mb_addr;
    logic  [7:0] mb_wdata;
    logic signed [15:0] fm_l;
    logic signed [15:0] fm_r;
    logic        fm_ce;
    logic [15:0] ssg;
    logic        sample_ce;
    logic        ovf;
} ym2608_o_t;
