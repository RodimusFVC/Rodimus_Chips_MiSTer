// tb_top: flat ports around namco_cus4xtmap for the C++ bench (Verilator, --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        cs,
    input  logic  [2:0] addr,
    input  logic  [7:0] din,
    input  logic        flip,
    input  logic        crt_flip,
    input  logic  [8:0] sx_n,
    input  logic  [8:0] sx_f,
    input  logic  [7:0] sy_n,
    input  logic  [7:0] sy_f,
    input  logic  [8:0] xoffs,
    input  logic  [8:0] yoffs,
    input  logic  [8:0] hc,
    input  logic  [8:0] vc,
    input  logic        ce_pix,
    input  logic  [7:0] vram_q,
    input  logic        rom_gnt,
    input  logic        rom_rdy,
    input  logic [23:0] rom_q,
    output logic [12:0] vram_a,
    output logic        rom_req,
    output logic        rom_layer,
    output logic  [9:0] rom_code,
    output logic  [2:0] rom_row,
    output logic        pix0_v,
    output logic  [2:0] pix0_pri,
    output logic  [7:0] pix0_col,
    output logic  [2:0] pix0_pen,
    output logic        pix1_v,
    output logic  [2:0] pix1_pri,
    output logic  [7:0] pix1_col,
    output logic  [2:0] pix1_pen
);

chip_pool_pkg::namco_cus4xtmap_i_t ci;
chip_pool_pkg::namco_cus4xtmap_o_t co;

assign ci = '{rst: rst, cs: cs, addr: addr, din: din, flip: flip, crt_flip: crt_flip, sx_n: sx_n, sx_f: sx_f,
              sy_n: sy_n, sy_f: sy_f, xoffs: xoffs, yoffs: yoffs, hc: hc, vc: vc, ce_pix: ce_pix, vram_q: vram_q,
              rom_gnt: rom_gnt, rom_rdy: rom_rdy, rom_q: rom_q};
assign vram_a    = co.vram_a;
assign rom_req   = co.rom_req;
assign rom_layer = co.rom_layer;
assign rom_code  = co.rom_code;
assign rom_row   = co.rom_row;
assign pix0_v    = co.pix0_v;
assign pix0_pri  = co.pix0_pri;
assign pix0_col  = co.pix0_col;
assign pix0_pen  = co.pix0_pen;
assign pix1_v    = co.pix1_v;
assign pix1_pri  = co.pix1_pri;
assign pix1_col  = co.pix1_col;
assign pix1_pen  = co.pix1_pen;

namco_cus4xtmap dut (.clk(clk), .i(ci), .o(co));

endmodule
