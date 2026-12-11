// tb_top: flat ports around namcos1_sprite for the C++ bench (Verilator, --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        crt_flip,
    input  logic  [8:0] xoffs,
    input  logic  [8:0] yoffs,
    input  logic  [8:0] hc,
    input  logic  [8:0] vc,
    input  logic        ce_pix,
    input  logic        vblank,
    input  logic        cpu_we,
    input  logic [10:0] cpu_a,
    input  logic  [7:0] cpu_d,
    input  logic  [7:0] ram_q,
    input  logic        rom_gnt,
    input  logic        rom_rdy,
    input  logic [63:0] rom_q,
    input  logic        shadow_en,
    input  logic        t_opq,
    input  logic  [2:0] t_pri,
    output logic [10:0] ram_a,
    output logic        ram_we,
    output logic  [7:0] ram_d,
    output logic        rom_req,
    output logic [10:0] rom_code,
    output logic  [4:0] rom_row,
    output logic        rom_half,
    output logic        flip,
    output logic  [1:0] pix_sel,
    output logic [10:0] pix_pen
);

chip_pool_pkg::namcos1_sprite_i_t si;
chip_pool_pkg::namcos1_sprite_o_t so;

assign si = '{rst: rst, crt_flip: crt_flip, xoffs: xoffs, yoffs: yoffs, hc: hc, vc: vc, ce_pix: ce_pix, vblank: vblank, cpu_we: cpu_we,
              cpu_a: cpu_a, cpu_d: cpu_d, ram_q: ram_q, rom_gnt: rom_gnt, rom_rdy: rom_rdy, rom_q: rom_q,
              shadow_en: shadow_en, t_opq: t_opq, t_pri: t_pri};
assign ram_a    = so.ram_a;
assign ram_we   = so.ram_we;
assign ram_d    = so.ram_d;
assign rom_req  = so.rom_req;
assign rom_code = so.rom_code;
assign rom_row  = so.rom_row;
assign rom_half = so.rom_half;
assign flip     = so.flip;
assign pix_sel  = so.pix_sel;
assign pix_pen  = so.pix_pen;

namcos1_sprite dut (.clk(clk), .i(si), .o(so));

endmodule
