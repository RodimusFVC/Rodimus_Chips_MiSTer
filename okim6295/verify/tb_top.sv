// tb_top.sv — bench wrapper only (not part of the chip): N okim6295 instances, each with its own pins and ROM port
// (tb_oki.cpp answers the ROM reads with its own latency per instance). Exports the internal state for the compare
// while a chip is idle.
module tb_top #(
    parameter integer N = 2
) (
    input  wire              clk,
    input  wire [N-1:0]      reset,
    input  wire [N-1:0]      cen,
    input  wire [N-1:0]      pin7,
    input  wire [N-1:0]      vrst,
    input  wire [N-1:0]      wr,
    input  wire [N*8-1:0]    din,
    input  wire [N*8-1:0]    rom_data,
    input  wire [N-1:0]      rom_ok,
    output wire [N*8-1:0]    dout,
    output wire [N-1:0]      idle,
    output wire [N*18-1:0]   rom_addr,
    output wire [N-1:0]      rom_rd,
    output wire [N*20-1:0]   sample,
    output wire [N-1:0]      sample_ce,
    // internal state
    output wire [N-1:0]      pend,
    output wire [N*7-1:0]    cmd,
    output wire [N*4-1:0]    qn,
    output wire [N*72-1:0]   base,      // 4 voices x 18
    output wire [N*80-1:0]   idx,       // 4 x 20
    output wire [N*80-1:0]   cnt,       // 4 x 20
    output wire [N*48-1:0]   sig,       // 4 x 12
    output wire [N*24-1:0]   stp,       // 4 x 6
    output wire [N*24-1:0]   vol        // 4 x 6
);
    genvar i, j;
    generate
        for (i = 0; i < N; i = i + 1) begin : g
            okim6295 u
            (
                .clk(clk), .reset(reset[i]), .cen(cen[i]), .pin7(pin7[i]), .vrst(vrst[i]), .wr(wr[i]), .din(din[i*8 +: 8]),
                .dout(dout[i*8 +: 8]), .idle(idle[i]), .rom_addr(rom_addr[i*18 +: 18]), .rom_rd(rom_rd[i]),
                .rom_data(rom_data[i*8 +: 8]), .rom_ok(rom_ok[i]), .sample(sample[i*20 +: 20]),
                .sample_ce(sample_ce[i])
            );
            assign pend[i]          = u.cmd_pend;
            assign cmd[i*7 +: 7]    = u.cmd;
            assign qn[i*4 +: 4]     = u.q_n;
            for (j = 0; j < 4; j = j + 1) begin : v
                assign base[i*72 + j*18 +: 18] = u.v_base[j];
                assign idx[i*80 + j*20 +: 20]  = u.v_idx[j];
                assign cnt[i*80 + j*20 +: 20]  = u.v_cnt[j];
                assign sig[i*48 + j*12 +: 12]  = u.v_sig[j];
                assign stp[i*24 + j*6 +: 6]    = u.v_stp[j];
                assign vol[i*24 + j*6 +: 6]    = u.v_vol[j];
            end
        end
    endgenerate
endmodule
