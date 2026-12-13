// Copyright (C) 2026 Rodimus
// Test top for the V35 functional runners: x86sv35 with packed test-load / debug ports (moo register order).

module tb_v35 (
    input  logic         clk,
    input  logic         reset,
    input  logic         tl_en,
    input  logic         tl_fast,
    input  logic [223:0] tl_regs,       // moo order: ax bx cx dx cs ss ds es sp bp si di ip flags
    input  logic   [2:0] tl_qlen,
    input  logic  [47:0] tl_queue,
    output logic  [19:0] addr,
    output logic         ube_n,
    output logic         r_w,
    output logic         mreq_n,
    output logic         mstb_n,
    output logic         iostb_n,
    output logic         refrq_n,
    output logic  [15:0] dout,
    output logic         d_oe,
    input  logic  [15:0] din,
    input  logic   [7:0] p1_i,
    input  logic   [7:0] p2_i,
    output logic   [7:0] p2_o,
    output logic   [7:0] p2_oe,
    output logic   [7:0] p1_o,
    output logic   [7:0] p1_oe,
    input  logic   [1:0] rxd,
    input  logic   [1:0] cts_i,
    output logic   [1:0] txd,
    output logic         cts0_o,
    output logic         cts0_oe,
    input  logic         sec,
    output logic   [7:0] dec_a,
    output logic         dec_sec,
    input  logic   [7:0] dec_q,
    output logic         cpu_ce,
    output logic         dbg_pop,
    output logic   [7:0] dbg_qb,
    output logic   [2:0] tstate,
    output logic [223:0] dbg_regs,
    output logic         dbg_drun,      // DMA running (test monitor)
    output logic         dbg_dwant
);
assign dbg_drun  = cpu.drun | (cpu.dwant & cpu.dsafe);   // the clocks the EU is stopped for the DMA
assign dbg_dwant = cpu.dwant;

logic [7:0][15:0] tr, dr;
logic [3:0][15:0] ts, ds;
logic [15:0] dip, dfl;

function automatic logic [15:0] tlr(input int i);
    tlr = tl_regs[i*16 +: 16];
endfunction

assign tr[0] = tlr(0); assign tr[1] = tlr(2); assign tr[2] = tlr(3); assign tr[3] = tlr(1);
assign tr[4] = tlr(8); assign tr[5] = tlr(9); assign tr[6] = tlr(10); assign tr[7] = tlr(11);
assign ts[0] = tlr(7); assign ts[1] = tlr(4); assign ts[2] = tlr(5); assign ts[3] = tlr(6);
assign dbg_regs = {dfl, dip, dr[7], dr[6], dr[5], dr[4], ds[0], ds[3], ds[2], ds[1], dr[2], dr[1], dr[3], dr[0]};

x86sv35 cpu (
    .clk(clk), .ce(1'b1), .reset(reset),
    .addr(addr), .ube_n(ube_n), .r_w(r_w), .mreq_n(mreq_n), .mstb_n(mstb_n), .iostb_n(iostb_n), .refrq_n(refrq_n),
    .dout(dout), .d_oe(d_oe), .din(din),
    .p0_i(8'hFF), .p1_i(p1_i), .p2_i(p2_i), .pt_i(8'h00), .p0_o(), .p0_oe(), .p1_o(p1_o), .p1_oe(p1_oe), .p2_o(p2_o), .p2_oe(p2_oe),
    .rxd(rxd), .cts_i(cts_i), .txd(txd), .cts0_o(cts0_o), .cts0_oe(cts0_oe),
    .sec(sec), .dec_a(dec_a), .dec_q(dec_q), .dec_sec(dec_sec),
    .cpu_ce(cpu_ce), .dbg_pop(dbg_pop), .dbg_qb(dbg_qb), .tstate(tstate),
    .dbg_ip(dip), .dbg_flags(dfl), .dbg_r(dr), .dbg_s(ds),
    .tl_en(tl_en), .tl_r(tr), .tl_s(ts), .tl_ip(tlr(12)), .tl_flags(tlr(13)), .tl_qlen(tl_qlen), .tl_queue(tl_queue),
    .tl_fast(tl_fast)
);

endmodule
