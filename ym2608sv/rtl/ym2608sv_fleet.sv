//============================================================================
//
//  ym2608sv_fleet: ym2608sv on the fleet pool bus types
//  Copyright (C) 2026 Rodimus
//
//  Permission is hereby granted, free of charge, to any person obtaining a
//  copy of this software and associated documentation files (the "Software"),
//  to deal in the Software without restriction, including without limitation
//  the rights to use, copy, modify, merge, publish, distribute, sublicense,
//  and/or sell copies of the Software, and to permit persons to whom the
//  Software is furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
//  FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//  DEALINGS IN THE SOFTWARE.
//
//============================================================================
//
// chip_pool_pkg::ym2608_i_t / _o_t (proposed in verify/pool_type_proposal.sv, not in the master yet). Fields are
// assigned one by one (Quartus 17: no whole-struct outputs driven from a sub-instance).

module ym2608sv_fleet #(
    parameter int QLOG2 = 4
) (
    input  logic                       clk,
    input  chip_pool_pkg::ym2608_i_t   i,
    output chip_pool_pkg::ym2608_o_t   o
);

logic [7:0]  dout, ioa_out, iob_out, mb_wdata;
logic        irq_n, ioa_oe, iob_oe, ioa_wr, iob_wr, ra_req, mb_req, mb_we, fm_ce, sample_ce, ovf;
logic [12:0] ra_addr;
logic [23:0] mb_addr;
logic signed [15:0] fm_l, fm_r;
logic [15:0] ssg;

ym2608sv #(.QLOG2(QLOG2)) chip (
    .clk(clk), .rst(i.rst), .ce(i.ce), .ic_n(i.ic_n), .cs_n(i.cs_n), .we_n(i.we_n), .rd_n(i.rd_n), .a0(i.a0),
    .a1(i.a1), .din(i.din), .dout(dout), .irq_n(irq_n), .ioa_in(i.ioa_in), .iob_in(i.iob_in), .ioa_out(ioa_out),
    .iob_out(iob_out), .ioa_oe(ioa_oe), .iob_oe(iob_oe), .ioa_wr(ioa_wr), .iob_wr(iob_wr), .ra_req(ra_req),
    .ra_addr(ra_addr), .ra_ack(i.ra_ack), .ra_data(i.ra_data), .mb_req(mb_req), .mb_we(mb_we), .mb_addr(mb_addr),
    .mb_wdata(mb_wdata), .mb_ack(i.mb_ack), .mb_rdata(i.mb_rdata), .fm_l(fm_l), .fm_r(fm_r), .fm_ce(fm_ce),
    .ssg(ssg), .sample_ce(sample_ce), .ovf(ovf)
);

assign o.dout      = dout;
assign o.irq_n     = irq_n;
assign o.ioa_out   = ioa_out;
assign o.iob_out   = iob_out;
assign o.ioa_oe    = ioa_oe;
assign o.iob_oe    = iob_oe;
assign o.ioa_wr    = ioa_wr;
assign o.iob_wr    = iob_wr;
assign o.ra_req    = ra_req;
assign o.ra_addr   = ra_addr;
assign o.mb_req    = mb_req;
assign o.mb_we     = mb_we;
assign o.mb_addr   = mb_addr;
assign o.mb_wdata  = mb_wdata;
assign o.fm_l      = fm_l;
assign o.fm_r      = fm_r;
assign o.fm_ce     = fm_ce;
assign o.ssg       = ssg;
assign o.sample_ce = sample_ce;
assign o.ovf       = ovf;

endmodule
