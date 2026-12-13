//============================================================================
//
//  ym2608sv: Yamaha YM2608 (OPNA)
//  Copyright (C) 2026 Rodimus
//
//  Based on MAME src/devices/sound/ymopn.cpp / .h (ym2608_device), ymfm_mame.h and 3rdparty/ymfm (ymfm_opn,
//  ymfm_fm, ymfm_ssg, ymfm_adpcm) (Aaron Giles, BSD-3-Clause)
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
// The FM part (6 channels, LFO, stereo, both register banks), the SSG, the bus side, timers, status and IRQ are
// ym2203sv_core with OPNA = 1 (../ym2203sv, on the shared FM engine ../fmsv); this file adds the ADPCM-A rhythm unit
// (sequencer order) and the ADPCM-B unit (pins, real time) and their memory ports. Output as MAME's ym2608_device at
// its default OPN_FIDELITY_MED: one sample per 24 chip clocks: fm_l / fm_r = FM + ADPCM-A + ADPCM-B clamped to 16
// bits (MAME stream outputs 1 / 2), ssg = the mixed SSG (stream output 0), all with full scale 32768.

module ym2608sv #(
    parameter int QLOG2 = 4                     // event queue depth = 2 ** QLOG2
) (
    input  logic               clk,
    input  logic               rst,             // power-on reset (synchronous, high)
    input  logic               ce,              // chip clock enable (master clock, 8 MHz on wc90)
    input  logic               ic_n,            // /IC: a falling edge = MAME device_reset(); tie 1 if unused
    input  logic               cs_n,            // /CS
    input  logic               we_n,            // /WR: a write happens when /CS + /WR ends (A1 / A0 / D of its last clk)
    input  logic               rd_n,            // /RD: a read's side effects (ports 2 / 3) happen when /CS + /RD ends
    input  logic               a0,              // A1 A0: 0 address / status, 1 data (lower bank, SSG, ID FF),
    input  logic               a1,              //        2 upper address / upper status, 3 upper data (ADPCM-B)
    input  logic         [7:0] din,
    output logic         [7:0] dout,            // live for the current A1 / A0 and address
    output logic               irq_n,           // /IRQ
    input  logic         [7:0] ioa_in,          // SSG port pins
    input  logic         [7:0] iob_in,
    output logic         [7:0] ioa_out,
    output logic         [7:0] iob_out,
    output logic               ioa_oe,
    output logic               iob_oe,
    output logic               ioa_wr,
    output logic               iob_wr,
    // ADPCM-A rhythm ROM (8 KB: MAME device ROM ym2608, region "internal"), byte address
    output logic               ra_req,          // high with ra_addr stable until the clk of ra_ack, then low >= 1 clk
    output logic        [12:0] ra_addr,
    input  logic               ra_ack,
    input  logic         [7:0] ra_data,
    // ADPCM-B memory (MAME: the device's own region, e.g. wc90 "ymsnd"), byte address
    output logic               mb_req,          // as ra_req; mb_we = write of mb_wdata (record mode)
    output logic               mb_we,
    output logic        [23:0] mb_addr,
    output logic         [7:0] mb_wdata,
    input  logic               mb_ack,
    input  logic         [7:0] mb_rdata,
    // outputs (full scale 32768)
    output logic signed [15:0] fm_l,            // FM + ADPCM, left (MAME stream output 1)
    output logic signed [15:0] fm_r,            // right (stream output 2)
    output logic               fm_ce,           // one clk when fm_l / fm_r change (once per FM sample)
    output logic        [15:0] ssg,             // SSG, the three channels mixed (stream output 0, 0..32764)
    output logic               sample_ce,       // one clk per output sample (24 chip clocks)
    output logic               ovf              // sticky: bus / memory contract violated (see README)
);

logic        x_ic, x_bwr, x_bfl, x_brd, x_ftk, x_aw, x_ars, x_atk, x_fin, x_rdy, x_ok;
logic [3:0]  x_reg, x_areg;
logic [7:0]  x_dat, x_adat, x_bdo;
logic [2:0]  x_bst, x_egc;
logic signed [17:0] x_l, x_r, a_l, a_r;
logic        a_done, a_rdy, f_ne, f_pl, f_pr, b_late, c_ovf;
logic signed [15:0] f_val;
logic [13:0] u_sa, u_sb, u_sc;

ym2203sv_core #(.QLOG2(QLOG2), .OPNA(1)) u_opn (
    .clk(clk), .rst(rst), .ce(ce), .ic_n(ic_n), .cs_n(cs_n), .we_n(we_n), .rd_n(rd_n), .a0(a0), .din(din),
    .dout(dout), .irq_n(irq_n), .ioa_in(ioa_in), .iob_in(iob_in), .ioa_out(ioa_out), .iob_out(iob_out),
    .ioa_oe(ioa_oe), .iob_oe(iob_oe), .ioa_wr(ioa_wr), .iob_wr(iob_wr), .fm(fm_l), .fm_ce(fm_ce), .ssg_a(u_sa),
    .ssg_b(u_sb), .ssg_c(u_sc), .sample_ce(sample_ce), .ovf(c_ovf),
    .a1(a1), .fm_r(fm_r), .ssg_mix(ssg), .x_ic(x_ic), .x_bwr(x_bwr), .x_bfl(x_bfl), .x_brd(x_brd), .x_reg(x_reg),
    .x_dat(x_dat), .x_ftk(x_ftk), .x_bst(x_bst), .x_bdo(x_bdo), .x_aw(x_aw), .x_areg(x_areg), .x_adat(x_adat),
    .x_ars(x_ars), .x_atk(x_atk), .x_egc(x_egc), .x_fin(x_fin), .x_rdy(x_rdy), .x_ok(x_ok), .x_l(x_l), .x_r(x_r)
);

ym2608sv_adpcma u_a (
    .clk(clk), .rst(rst), .x_aw(x_aw), .x_areg(x_areg), .x_adat(x_adat), .x_ars(x_ars), .x_atk(x_atk), .x_egc(x_egc),
    .x_fin(x_fin), .rdy(a_rdy), .done(a_done), .sum_l(a_l), .sum_r(a_r), .ra_req(ra_req), .ra_addr(ra_addr),
    .ra_ack(ra_ack), .ra_data(ra_data)
);

ym2608sv_adpcmb #(.FLOG2(QLOG2)) u_b (
    .clk(clk), .rst(rst), .x_ic(x_ic), .x_bwr(x_bwr), .x_bfl(x_bfl), .x_brd(x_brd), .x_reg(x_reg), .x_dat(x_dat),
    .x_ftk(x_ftk), .bst(x_bst), .bdo(x_bdo), .f_ne(f_ne), .f_val(f_val), .f_pl(f_pl), .f_pr(f_pr), .f_pop(x_fin),
    .mb_req(mb_req), .mb_we(mb_we), .mb_addr(mb_addr), .mb_wdata(mb_wdata), .mb_ack(mb_ack), .mb_rdata(mb_rdata),
    .late(b_late)
);

// ADPCM-A sums + this FM sample's ADPCM-B value (pan L / R), added to the FM sums before the 16-bit clamp
assign x_rdy = a_rdy;
assign x_ok  = a_done & f_ne;
assign x_l   = a_l + (f_pl ? {{2{f_val[15]}}, f_val} : 18'sd0);
assign x_r   = a_r + (f_pr ? {{2{f_val[15]}}, f_val} : 18'sd0);
assign ovf   = c_ovf | b_late;

// the per-channel SSG outputs are not the OPNA's (MAME mixes them)
logic unused_s;
assign unused_s = ^{u_sa, u_sb, u_sc};

endmodule
