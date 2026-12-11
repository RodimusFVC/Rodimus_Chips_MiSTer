// tb_top: the mapper with the System 16B routing helper as its board (claim fed back combinationally), so the C++ bench
// drives the chip as a 16B board would and reaches its state as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic  [2:0] romboard,
    input  logic  [7:0] rom_64k,
    input  logic        wram_256k,
    input  logic        cpu_req,
    input  logic [23:1] cpu_a,
    input  logic        cpu_rw,
    input  logic  [1:0] cpu_be,
    input  logic [15:0] cpu_din,
    output logic        cpu_ack,
    output logic [15:0] cpu_dout,
    input  logic        mcu_req,
    input  logic  [4:0] mcu_a,
    input  logic        mcu_rw,
    input  logic  [7:0] mcu_din,
    output logic        mcu_ack,
    output logic  [7:0] mcu_dout,
    output logic        acc_req,
    output logic        acc_dma,
    output logic  [2:0] acc_rgn,
    output logic [23:1] acc_a,
    output logic        acc_rw,
    output logic  [1:0] acc_be,
    output logic [15:0] acc_dout,
    input  logic        acc_ack,
    input  logic [15:0] acc_din,
    input  logic  [7:0] obus,
    output logic  [3:0] tgt,
    output logic [19:1] tgt_a,
    input  logic        snd_rd,
    input  logic        snd_wr,
    input  logic  [7:0] snd_din,
    output logic  [7:0] snd_dout,
    output logic        pbf,
    output logic        mcu_int,
    output logic  [2:0] ipl,
    output logic        irq_set,
    input  logic        iack,
    input  logic  [2:0] iack_lvl,
    output logic        cpu_rst,
    output logic [15:0] rsize,
    output logic [23:1] dec_a,
    output logic        dec_rw,
    output logic  [7:0] claim,
    output logic [20:1] acc_off,
    output logic  [1:0] acc_size
);

sega_315_5195 dut (
    .clk(clk), .rst(rst),
    .cpu_req(cpu_req), .cpu_a(cpu_a), .cpu_rw(cpu_rw), .cpu_be(cpu_be), .cpu_din(cpu_din), .cpu_ack(cpu_ack), .cpu_dout(cpu_dout),
    .mcu_req(mcu_req), .mcu_a(mcu_a), .mcu_rw(mcu_rw), .mcu_din(mcu_din), .mcu_ack(mcu_ack), .mcu_dout(mcu_dout),
    .dec_a(dec_a), .dec_rw(dec_rw), .rsize(rsize), .claim(claim),
    .acc_req(acc_req), .acc_dma(acc_dma), .acc_rgn(acc_rgn), .acc_a(acc_a), .acc_off(acc_off), .acc_size(acc_size),
    .acc_rw(acc_rw), .acc_be(acc_be), .acc_dout(acc_dout), .acc_ack(acc_ack), .acc_din(acc_din), .obus(obus),
    .snd_rd(snd_rd), .snd_wr(snd_wr), .snd_din(snd_din), .snd_dout(snd_dout), .pbf(pbf), .mcu_int(mcu_int),
    .ipl(ipl), .irq_set(irq_set), .iack(iack), .iack_lvl(iack_lvl), .cpu_rst(cpu_rst)
);

sega_315_5195_s16b board (
    .romboard(romboard), .rom_64k(rom_64k), .wram_256k(wram_256k),
    .dec_a(dec_a[18:1]), .dec_rw(dec_rw), .rsize(rsize[5:0]), .claim(claim),
    .acc_rgn(acc_rgn), .acc_off(acc_off[18:1]), .acc_size(acc_size), .acc_rw(acc_rw), .tgt(tgt), .tgt_a(tgt_a)
);

endmodule
