// sega_315_5195 on the fleet pool bus types (chip_pool_pkg::sega_315_5195_i_t / _o_t). Fields are assigned one by one (Quartus 17: no whole-struct outputs driven from a
// sub-instance). The board computes i.claim from o.dec_a / o.dec_rw / o.rsize in the same clock (16B:
// sega_315_5195_s16b).

module sega_315_5195_fleet (
    input  logic                              clk,
    input  chip_pool_pkg::sega_315_5195_i_t   i,
    output chip_pool_pkg::sega_315_5195_o_t   o
);

logic        cpu_ack, mcu_ack, dec_rw, acc_req, acc_dma, acc_rw, pbf, mcu_int, irq_set, cpu_rst;
logic [15:0] cpu_dout, rsize, acc_dout;
logic  [7:0] mcu_dout, snd_dout;
logic [23:1] dec_a, acc_a;
logic [20:1] acc_off;
logic  [2:0] acc_rgn, ipl;
logic  [1:0] acc_size, acc_be;

sega_315_5195 mapper (
    .clk(clk), .rst(i.rst),
    .cpu_req(i.cpu_req), .cpu_a(i.cpu_a), .cpu_rw(i.cpu_rw), .cpu_be(i.cpu_be), .cpu_din(i.cpu_din),
    .cpu_ack(cpu_ack), .cpu_dout(cpu_dout),
    .mcu_req(i.mcu_req), .mcu_a(i.mcu_a), .mcu_rw(i.mcu_rw), .mcu_din(i.mcu_din), .mcu_ack(mcu_ack), .mcu_dout(mcu_dout),
    .dec_a(dec_a), .dec_rw(dec_rw), .rsize(rsize), .claim(i.claim),
    .acc_req(acc_req), .acc_dma(acc_dma), .acc_rgn(acc_rgn), .acc_a(acc_a), .acc_off(acc_off), .acc_size(acc_size),
    .acc_rw(acc_rw), .acc_be(acc_be), .acc_dout(acc_dout), .acc_ack(i.acc_ack), .acc_din(i.acc_din), .obus(i.obus),
    .snd_rd(i.snd_rd), .snd_wr(i.snd_wr), .snd_din(i.snd_din), .snd_dout(snd_dout), .pbf(pbf), .mcu_int(mcu_int),
    .ipl(ipl), .irq_set(irq_set), .iack(i.iack), .iack_lvl(i.iack_lvl), .cpu_rst(cpu_rst)
);

assign o.cpu_ack  = cpu_ack;
assign o.cpu_dout = cpu_dout;
assign o.mcu_ack  = mcu_ack;
assign o.mcu_dout = mcu_dout;
assign o.dec_a    = dec_a;
assign o.dec_rw   = dec_rw;
assign o.rsize    = rsize;
assign o.acc_req  = acc_req;
assign o.acc_dma  = acc_dma;
assign o.acc_rgn  = acc_rgn;
assign o.acc_a    = acc_a;
assign o.acc_off  = acc_off;
assign o.acc_size = acc_size;
assign o.acc_rw   = acc_rw;
assign o.acc_be   = acc_be;
assign o.acc_dout = acc_dout;
assign o.snd_dout = snd_dout;
assign o.pbf      = pbf;
assign o.mcu_int  = mcu_int;
assign o.ipl      = ipl;
assign o.irq_set  = irq_set;
assign o.cpu_rst  = cpu_rst;

endmodule
