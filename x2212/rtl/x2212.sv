//============================================================================
//
//  x2212.sv — Xicor X2212 256 x 4 NOVRAM
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//  Ported from MAME devices/machine/x2212.cpp (smf, Barry Rodewald, BSD-3-Clause)
//
//  Port mapping:
//    a / din / we / cs  write(): sram[a] = din (a one-clock strobe, cs & we)
//    dout               read():  sram[a], REGISTERED: dout holds sram[a] of the previous clk (M10K read). A read of
//                       the address written on the same clk (we) is undefined, as is dout while `busy`.
//    store_n            MAME store(!store_n):  a falling edge of the pin copies the SRAM into the E2 array
//    recall_n           MAME recall(!recall_n): a falling edge copies the E2 array into the SRAM
//                       (MAME's store() / recall() act on a rising argument; the X2212 pins are active low, the board
//                       drives recall(!latch output 7))
//    nv_a/nv_din/nv_we/nv_dout   second port onto the E2 array (MiSTer NVRAM loader / saver). nv_dout is registered
//                       (valid one clk after nv_a). Do not use while `busy`.
//    busy               high while a store / recall copy runs: MAME copies all 256 nibbles in zero time, here the copy
//                       walks the array through the RAM ports in 257 clks. Contract: no bus access, no nv access and no
//                       new store / recall edge while busy (a falling edge while busy is ignored; the level is still
//                       tracked). Both edges on the same clk: store wins.
//  MAME auto_save (set_auto_save(true), the Sente board): the store before the .nv file is written. Do it with a
//  store_n pulse (low for one clk, back high) and wait for busy to fall before the saver reads nv_dout.
//  rst = MAME device_start for the edge detectors and the copy engine (pins assumed high, idle). The arrays are RAM and
//  are not touched by rst; power-up contents are 0xF in both (MAME: sram fill 0xff, nvram_default 0xff).
//  SRAM = single-port RAM (bus port muxed with the copy engine, which is why the bus is blocked while busy);
//  E2 = true dual-port RAM (nv port + copy engine). Both infer M10K.
//
//============================================================================

module x2212 (
    input        clk,
    input        rst,

    input        cs,
    input        we,                  // one clock per write cycle
    input  [7:0] a,
    input  [3:0] din,
    output [3:0] dout,

    input        store_n,
    input        recall_n,
    output       busy,

    input  [7:0] nv_a,
    input  [3:0] nv_din,
    input        nv_we,
    output [3:0] nv_dout
);

reg [3:0] sram [0:255];
reg [3:0] e2   [0:255];
integer i;
initial begin
    for (i = 0; i < 256; i = i + 1) begin sram[i] = 4'hF; e2[i] = 4'hF; end
end

// ---- edge detectors / copy engine --------------------------------------------------------------------------------
reg       p_store_n, p_recall_n;
reg       op_recall;
reg       rd_v, wr_v;
reg [7:0] rd_a, wr_a;

assign busy = rd_v | wr_v;

wire do_store  = !store_n  &&  p_store_n  && !busy;
wire do_recall = !recall_n &&  p_recall_n && !busy && !do_store;

always @(posedge clk) begin
    if (rst) begin
        p_store_n <= 1'b1; p_recall_n <= 1'b1;
        op_recall <= 1'b0; rd_v <= 1'b0; wr_v <= 1'b0; rd_a <= 8'd0; wr_a <= 8'd0;
    end else begin
        p_store_n <= store_n; p_recall_n <= recall_n;
        wr_v <= rd_v;
        wr_a <= rd_a;
        if (do_store || do_recall) begin
            op_recall <= do_recall;
            rd_v <= 1'b1;
            rd_a <= 8'd0;
        end else if (rd_v) begin
            rd_a <= rd_a + 8'd1;
            if (rd_a == 8'd255) rd_v <= 1'b0;
        end
    end
end

// ---- SRAM: one port, bus or copy engine -------------------------------------------------------------------------
reg  [3:0] sr_q;
wire [3:0] e2_qb;
wire       sr_we = busy ? (op_recall && wr_v) : (cs && we);
wire [7:0] sr_a  = busy ? (op_recall ? wr_a : rd_a) : a;
wire [3:0] sr_d  = busy ? e2_qb : din;

always @(posedge clk) begin
    if (sr_we) sram[sr_a] <= sr_d;
    sr_q <= sram[sr_a];
end
assign dout = sr_q;

// ---- E2: port A = nv loader / saver, port B = copy engine ---------------------------------------------------------
reg [3:0] e2_qa, e2_qb_r;
wire       e2b_we = busy && !op_recall && wr_v;
wire [7:0] e2b_a  = op_recall ? rd_a : wr_a;

always @(posedge clk) begin
    if (nv_we) e2[nv_a] <= nv_din;
    e2_qa <= e2[nv_a];
end
always @(posedge clk) begin
    if (e2b_we) e2[e2b_a] <= sr_q;
    e2_qb_r <= e2[e2b_a];
end
assign nv_dout = e2_qa;
assign e2_qb   = e2_qb_r;

endmodule
