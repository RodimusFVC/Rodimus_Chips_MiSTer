// tb_top: flat ports around namco_c123 for the C++ bench (Verilator, --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        cs,
    input  logic        rnw,
    input  logic  [4:0] addr,
    input  logic  [7:0] din,
    input  logic        half3,
    input  logic        flip,
    input  logic        crt_flip,
    input  logic  [8:0] xoffs,
    input  logic  [8:0] yoffs,
    input  logic  [8:0] hc,
    input  logic  [8:0] vc,
    input  logic        ce_pix,
    input  logic  [7:0] vram_q,
    input  logic        rom_gnt,
    input  logic        rom_rdy,
    input  logic [63:0] rom_q,
    output logic  [7:0] dout,
    output logic [15:0] vram_a,
    output logic        rom_req,
    output logic        rom_mask,
    output logic [15:0] rom_code,
    output logic  [2:0] rom_row,
    output logic        pix_opq,
    output logic  [2:0] pix_pri,
    output logic [10:0] pix_pen
);

chip_pool_pkg::namco_c123_i_t ci;
chip_pool_pkg::namco_c123_o_t co;

assign ci = '{rst: rst, cs: cs, rnw: rnw, addr: addr, din: din, half3: half3, flip: flip, crt_flip: crt_flip, xoffs: xoffs, yoffs: yoffs,
              hc: hc, vc: vc, ce_pix: ce_pix, vram_q: vram_q, rom_gnt: rom_gnt, rom_rdy: rom_rdy, rom_q: rom_q};
assign dout     = co.dout;
assign vram_a   = co.vram_a;
assign rom_req  = co.rom_req;
assign rom_mask = co.rom_mask;
assign rom_code = co.rom_code;
assign rom_row  = co.rom_row;
assign pix_opq  = co.pix_opq;
assign pix_pri  = co.pix_pri;
assign pix_pen  = co.pix_pen;

namco_c123 dut (.clk(clk), .i(ci), .o(co));

endmodule
