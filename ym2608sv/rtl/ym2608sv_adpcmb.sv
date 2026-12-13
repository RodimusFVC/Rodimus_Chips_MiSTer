//============================================================================
//
//  ym2608sv_adpcmb: YM2608 (OPNA) ADPCM-B (delta-T) unit with its external memory port
//  Copyright (C) 2026 Rodimus
//
//  Based on MAME 3rdparty/ymfm/src/ymfm_adpcm.cpp / .h (adpcm_b_engine / _channel / _registers) and
//  ymfm_opn.cpp (ym2608: read_data_hi, write_data_hi, clock_fm_and_adpcm) (Aaron Giles, BSD-3-Clause)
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
// Works at the pins, in real time, like the chip's status: the bus events from ym2203sv_core (register writes
// 100-10F, the 110 flag reset, port 3 reads with their side effects, /IC) and the FM sample ticks are applied one per
// clk: an event at an empty queue in its own clk (seen from the next clk, as the timers), the others of the same clk
// through a small in-order queue (the record-mode write that hits the end in repeat mode takes a second clk). Status (bst) and the data read value (bdo) come from the state. Memory: one byte per access through
// mb_* (request held until the ack, as the fleet ROM ports); a fetched byte lands in the nibble buffer at the slot it
// was requested for, so the bus and the ticks never wait for the memory. Contract: an access completes before the
// next event that consumes the buffer or starts another read (sticky late otherwise). Each FM tick's output (linear
// interpolation x level >> 9, pan L / R) goes into a FIFO the FM sample takes at its end (f_*).

module ym2608sv_adpcmb #(
    parameter int FLOG2 = 4                     // output FIFO depth = 2 ** FLOG2 (>= the FM ticks a queue holds)
) (
    input  logic               clk,
    input  logic               rst,             // power-on (synchronous, high)
    input  logic               x_ic,            // /IC falling edge
    input  logic               x_bwr,           // register write x_reg <- x_dat (OPNA 100-10F)
    input  logic               x_bfl,           // 110 bit 7: EOS / PLAYING cleared
    input  logic               x_brd,           // read of register x_reg ended (port 3)
    input  logic         [3:0] x_reg,
    input  logic         [7:0] x_dat,
    input  logic               x_ftk,           // FM sample tick
    output logic         [2:0] bst,             // status {PLAYING, BRDY, EOS}
    output logic         [7:0] bdo,             // read value of register x_reg
    output logic               f_ne,            // output FIFO not empty
    output logic signed [15:0] f_val,           // head: ADPCM-B output of the oldest FM tick not yet taken
    output logic               f_pl,
    output logic               f_pr,
    input  logic               f_pop,
    output logic               mb_req,          // memory access: held with mb_* stable until the clk of mb_ack
    output logic               mb_we,
    output logic        [23:0] mb_addr,
    output logic         [7:0] mb_wdata,
    input  logic               mb_ack,          // read data in mb_rdata (this clk); ignored while mb_req is low
    input  logic         [7:0] mb_rdata,
    output logic               late             // sticky: contract violated (memory too slow / event queue full)
);

localparam logic [2:0] E_IC = 3'd1;
localparam logic [2:0] E_WR = 3'd2;
localparam logic [2:0] E_RD = 3'd3;
localparam logic [2:0] E_FL = 3'd4;
localparam logic [2:0] E_TK = 3'd5;
localparam logic [2:0] E_CO = 3'd6;             // second step of a record-mode write (suppressed-write read)

localparam logic [1:0] P_NONE  = 2'd0;
localparam logic [1:0] P_DRAIN = 2'd1;          // read_ram: the end was fetched -> drain
localparam logic [1:0] P_TK    = 2'd2;          // clock: the end was fetched -> drop 3 nibbles, repeat
localparam logic [1:0] P_WR    = 2'd3;          // write_ram: the end was written -> EOS, latch, suppress in repeat

// ---------------------------------------------------------------------------------------------------------------
// state
// ---------------------------------------------------------------------------------------------------------------
logic [7:0]  r0, r1, rlvl, cpd;                  // registers 00, 01, 0B, 08
logic [15:0] rstart, rend, rdn, rlim;            // 02-03, 04-05, 09-0A, 0C-0D
logic        s_eos, s_brdy, s_play;              // external status
logic        s_drain, s_iplay, s_sup;            // internal status
logic [31:0] buff;                               // nibble buffer, left-justified
logic [3:0]  nib;                                // nibbles in it
logic [15:0] pos;                                // fractional position
logic [23:0] cur;                                // current address
logic        latch;                              // current address = "latch at the next access"
logic signed [15:0] acc, outv, prev;
logic [14:0] stp;                                // ADPCM step (127..24576)
logic        rp;                                 // a memory read is out
logic signed [3:0] rpn;                          // its byte goes after this many nibbles (< 0: partly consumed)
logic        rcan;                               // the buffer it was fetched for is gone
logic        rcpd;                               // it still writes register 08
logic        co;                                 // E_CO is due next clk
logic [7:0]  co_dat;

// ---------------------------------------------------------------------------------------------------------------
// event queue (in order: /IC, the bus event, then the tick of one clk)
// ---------------------------------------------------------------------------------------------------------------
logic [59:0] eqv, eq_n;                          // 4 x {data (8), register (4), type (3)}, head in bits 14:0
logic [2:0]  eqn, eqn_n;
logic        ev_pop, eq_ovf;
logic [14:0] in0, in1, in2;
logic [2:0]  ins;
logic [2:0]  kind;
logic [3:0]  ereg;
logic [7:0]  edat;

always_comb begin
    in0 = {8'd0, 4'd0, E_IC};
    in1 = {x_dat, x_reg, x_bwr ? E_WR : x_bfl ? E_FL : E_RD};
    in2 = {8'd0, 4'd0, E_TK};
    ins = {x_ftk, x_bwr | x_bfl | x_brd, x_ic};
    ev_pop = 1'b0;
    // the step: the continuation, else the queue's head, else (queue empty) this clk's first event directly
    if (co) begin
        kind = E_CO;
        ereg = 4'd8;
        edat = co_dat;
    end else if (eqn != 3'd0) begin
        kind   = eqv[2:0];
        ereg   = eqv[6:3];
        edat   = eqv[14:7];
        ev_pop = 1'b1;
    end else if (ins[0]) begin
        kind = E_IC;
        ereg = 4'd0;
        edat = 8'd0;
        ins[0] = 1'b0;
    end else if (ins[1]) begin
        kind = in1[2:0];
        ereg = x_reg;
        edat = x_dat;
        ins[1] = 1'b0;
    end else if (ins[2]) begin
        kind = E_TK;
        ereg = 4'd0;
        edat = 8'd0;
        ins[2] = 1'b0;
    end else begin
        kind = 3'd0;
        ereg = 4'd0;
        edat = 8'd0;
    end
    // the rest of this clk's events queue up behind, in order
    eq_n   = ev_pop ? {15'd0, eqv[59:15]} : eqv;
    eqn_n  = ev_pop ? eqn - 3'd1 : eqn;
    eq_ovf = 1'b0;
    if (ins[0]) begin
        if (eqn_n == 3'd4) eq_ovf = 1'b1;
        else begin eq_n = eq_n | ({45'd0, in0} << ({3'd0, eqn_n} * 6'd15)); eqn_n = eqn_n + 3'd1; end
    end
    if (ins[1]) begin
        if (eqn_n == 3'd4) eq_ovf = 1'b1;
        else begin eq_n = eq_n | ({45'd0, in1} << ({3'd0, eqn_n} * 6'd15)); eqn_n = eqn_n + 3'd1; end
    end
    if (ins[2]) begin
        if (eqn_n == 3'd4) eq_ovf = 1'b1;
        else begin eq_n = eq_n | ({45'd0, in2} << ({3'd0, eqn_n} * 6'd15)); eqn_n = eqn_n + 3'd1; end
    end
end

// ---------------------------------------------------------------------------------------------------------------
// memory port: up to 2 accesses queued ({write, address, data})
// ---------------------------------------------------------------------------------------------------------------
logic [32:0] opq0, opq1;
logic [1:0]  opn;
logic        op_v, op_we;                        // this clk's step issues an access
logic [23:0] op_a;
logic [7:0]  op_d;
logic        land;                               // a read lands this clk
logic [32:0] q0_n, q1_n;
logic [1:0]  opn_n;
logic        st_mb, op_late;                     // the port starts the queue's head / no room for this clk's access

assign land = mb_req && mb_ack && !mb_we;

// ---------------------------------------------------------------------------------------------------------------
// one step (ymfm adpcm_b_channel::clock / read / write / read_ram / write_ram / request_data / advance_address)
// ---------------------------------------------------------------------------------------------------------------
logic [7:0]  v_r0, v_r1, v_lvl, v_cpd;
logic [15:0] v_start, v_end, v_dn, v_lim;
logic        v_eos, v_brdy, v_play, v_drain, v_iplay, v_sup;
logic [31:0] v_buf;
logic [3:0]  v_nib;
logic [15:0] v_pos;
logic [23:0] v_cur;
logic        v_latch;
logic signed [15:0] v_acc, v_out, v_prev;
logic [14:0] v_stp;
logic        v_rp, v_rcan, v_rcpd;
logic signed [3:0] v_rpn;
logic        v_co;
logic        do_rram, do_req, do_wram, do_adv, ret, cons_bad, snap;
logic [1:0]  post;
logic        sh5;                                // address unit = 32 bytes (ROM or 8-bit DRAM), else 4
logic [23:0] lat_a;                              // the latched start address
logic [16:0] p17;
logic [3:0]  d4;
logic [18:0] m19;
logic signed [17:0] a18;
logic [22:0] s23;
logic [7:0]  scl;
logic [16:0] s17;
logic [39:0] l40;
logic [31:0] land_b;

always_comb begin
    v_r0 = r0; v_r1 = r1; v_lvl = rlvl; v_cpd = cpd;
    v_start = rstart; v_end = rend; v_dn = rdn; v_lim = rlim;
    v_eos = s_eos; v_brdy = s_brdy; v_play = s_play; v_drain = s_drain; v_iplay = s_iplay; v_sup = s_sup;
    v_buf = buff; v_nib = nib; v_pos = pos; v_cur = cur; v_latch = latch;
    v_acc = acc; v_out = outv; v_prev = prev; v_stp = stp;
    v_rp = rp; v_rpn = rpn; v_rcan = rcan; v_rcpd = rcpd;
    v_co = 1'b0;
    do_rram = 1'b0; do_req = 1'b0; do_wram = 1'b0; do_adv = 1'b0; ret = 1'b0; cons_bad = 1'b0; snap = 1'b0;
    post = P_NONE;
    op_v = 1'b0; op_we = 1'b0; op_a = v_cur; op_d = edat;
    p17 = 17'd0; d4 = 4'd0; m19 = 19'd0; a18 = 18'sd0; s23 = 23'd0; scl = 8'd0; s17 = 17'd0;
    // a fetched byte lands first (it was fetched before this clk's event): at its slot, and in register 08
    l40 = {mb_rdata, 32'd0};
    if (rpn[3])
        land_b = (rpn == 4'sb1111) ? {mb_rdata[3:0], 28'd0} : 32'd0;
    else
        land_b = l40[39:8] >> {rpn[2:0], 2'b00};
    if (land) begin
        if (!rcan)
            v_buf = v_buf | land_b;
        if (rcpd)
            v_cpd = mb_rdata;
        v_rp = 1'b0;
    end
    case (kind)
        E_IC: begin                              // reset: registers 0 (limit FFFF), status BRDY, channel cleared
            v_r0 = 8'd0; v_r1 = 8'd0; v_lvl = 8'd0; v_cpd = 8'd0;
            v_start = 16'd0; v_end = 16'd0; v_dn = 16'd0; v_lim = 16'hffff;
            v_eos = 1'b0; v_brdy = 1'b1; v_play = 1'b0; v_drain = 1'b0; v_iplay = 1'b0; v_sup = 1'b0;
            v_buf = 32'd0; v_nib = 4'd0; v_pos = 16'd0; v_cur = 24'd0; v_latch = 1'b0;
            v_acc = 16'sd0; v_out = 16'sd0; v_prev = 16'sd0; v_stp = 15'd127;
            v_rcan = 1'b1; v_rcpd = 1'b0;
        end
        E_WR: begin
            case (ereg)
                4'h0: v_r0 = edat;
                4'h1: v_r1 = edat;
                4'h2: v_start[7:0] = edat;
                4'h3: v_start[15:8] = edat;
                4'h4: v_end[7:0] = edat;
                4'h5: v_end[15:8] = edat;
                4'h8: begin v_cpd = edat; v_rcpd = 1'b0; end
                4'h9: v_dn[7:0] = edat;
                4'ha: v_dn[15:8] = edat;
                4'hb: v_lvl = edat;
                4'hc: v_lim[7:0] = edat;
                4'hd: v_lim[15:8] = edat;
                default: ;
            endcase
            if (ereg == 4'h0) begin
                if (edat[0]) begin               // reset flag: stop, BRDY, EOS if it was playing
                    v_brdy = 1'b1;
                    if (v_iplay)
                        v_eos = 1'b1;
                    v_iplay = 1'b0;
                end else begin                   // set up: latch at the next access; execute: start playing
                    v_brdy  = 1'b1;
                    v_play  = 1'b0;
                    v_drain = 1'b0;
                    v_iplay = 1'b0;
                    v_sup   = 1'b0;
                    v_latch = 1'b1;
                    if (edat[7]) begin
                        v_buf  = 32'd0;
                        v_nib  = 4'd0;
                        v_pos  = 16'd0;
                        v_acc  = 16'sd0;
                        v_stp  = 15'd127;
                        v_out  = 16'sd0;
                        v_play = 1'b1;
                        v_iplay = 1'b1;
                        v_eos  = 1'b0;
                        v_rcan = 1'b1;
                    end
                end
            end
            if (ereg == 4'h8) begin
                if (v_r0[7]) begin               // during execute: a CPU-fed sample takes the byte
                    if (!v_r0[6] && !v_r0[5])
                        v_brdy = 1'b0;
                end else if (v_r0[5] && v_r0[6]) begin   // record: write to memory
                    if (!v_sup)
                        do_wram = 1'b1;
                    else begin
                        v_buf   = {8'd0, edat, 16'd0};
                        v_nib   = 4'd4;
                        do_rram = 1'b1;
                    end
                end else
                    do_rram = 1'b1;              // otherwise as a read (data dropped)
            end
        end
        E_RD:
            if (ereg == 4'h8 && !v_r0[7] && !v_r0[6] && v_r0[5])
                do_rram = 1'b1;
        E_FL: begin
            v_eos  = 1'b0;
            v_play = 1'b0;
        end
        E_TK: begin                              // clock()
            snap = 1'b1;
            if (!v_r0[7] || v_r0[6] || !v_iplay) begin
                v_prev  = v_out;
                v_pos   = 16'd0;
                v_iplay = 1'b0;
            end else begin
                p17   = {1'b0, v_pos} + {1'b0, v_dn};
                v_pos = p17[15:0];
                if (p17[16]) begin
                    if (v_nib != 4'd0) begin
                        cons_bad = v_rp;
                        d4    = v_buf[31:28];
                        v_buf = {v_buf[27:0], 4'd0};
                        v_nib = v_nib - 4'd1;
                        if (v_rp)
                            v_rpn = v_rpn - 4'sd1;
                        // delta = (2 x magnitude + 1) x step / 8; clamp to 16 bits; step x scale / 64, clamped
                        m19 = (d4[2] ? {1'b0, v_stp, 3'b000} : 19'd0) + (d4[1] ? {2'b00, v_stp, 2'b00} : 19'd0)
                            + (d4[0] ? {3'b000, v_stp, 1'b0} : 19'd0) + {4'd0, v_stp};
                        a18 = d4[3] ? ({{2{v_acc[15]}}, v_acc} - {2'b00, m19[18:3]})
                                    : ({{2{v_acc[15]}}, v_acc} + {2'b00, m19[18:3]});
                        case (d4[2:0])
                            3'd4:    scl = 8'd77;
                            3'd5:    scl = 8'd102;
                            3'd6:    scl = 8'd128;
                            3'd7:    scl = 8'd153;
                            default: scl = 8'd57;
                        endcase
                        s23 = v_stp * scl;
                        s17 = s23[22:6];
                        if (a18 > 18'sd32767)
                            v_acc = 16'sh7fff;
                        else if (a18 < 18'sh38000)
                            v_acc = 16'sh8000;
                        else
                            v_acc = a18[15:0];
                        if (s17 < 17'd127)
                            v_stp = 15'd127;
                        else if (s17 > 17'd24576)
                            v_stp = 15'd24576;
                        else
                            v_stp = s17[14:0];
                        v_prev = v_out;
                        v_out  = v_acc;
                        if (v_nib == 4'd0) begin   // drained: end of sample or repeat point
                            v_acc = 16'sd0;
                            v_stp = 15'd127;
                            v_eos = 1'b1;
                            if (!v_r0[4])
                                v_iplay = 1'b0;
                        end
                    end
                    if (v_iplay && v_nib < 4'd3) begin
                        do_req = 1'b1;
                        post   = P_TK;
                    end
                end
            end
        end
        E_CO: begin                              // write_ram's suppressed write, second step
            v_buf   = {8'd0, edat, 16'd0};
            v_nib   = 4'd4;
            do_rram = 1'b1;
        end
        default: ;
    endcase
    sh5   = v_r1[0] | v_r1[1];
    lat_a = !v_r0[5] ? 24'd0 : sh5 ? {3'd0, v_start, 5'd0} : {6'd0, v_start, 2'b00};
    // read_ram(): pad when latching, take two nibbles, then drain / repeat or fetch the next byte
    if (do_rram) begin
        cons_bad = cons_bad | v_rp;
        if (v_latch) begin
            v_drain = 1'b0;
            if (v_nib < 4'd4) begin
                v_buf = v_buf | ({v_cpd, 24'd0} >> {v_nib, 2'b00});
                v_nib = v_nib + 4'd2;
            end
            if (v_nib < 4'd4) begin
                v_buf = v_buf | ({v_cpd, 24'd0} >> {v_nib, 2'b00});
                v_nib = v_nib + 4'd2;
            end
        end
        v_buf  = {v_buf[23:0], 8'd0};
        v_nib  = (v_nib > 4'd2) ? v_nib - 4'd2 : 4'd0;
        v_brdy = 1'b1;
        if (v_drain) begin
            if (v_nib == 4'd0) begin
                v_eos   = 1'b1;
                v_drain = 1'b0;
                if (v_r0[4]) begin               // repeat: one padding byte, fetch the first byte again
                    v_buf   = v_buf | ({v_cpd, 24'd0} >> {v_nib, 2'b00});
                    v_nib   = v_nib + 4'd2;
                    v_cur   = sh5 ? {3'd0, v_start, 5'd0} : {6'd0, v_start, 2'b00};
                    v_latch = 1'b0;
                    do_req  = 1'b1;
                end else
                    v_latch = 1'b1;
            end
        end else begin
            do_req = 1'b1;
            post   = P_DRAIN;
        end
    end
    // request_data(): latch, then the CPU byte (external off) or a memory read + advance
    if (do_req) begin
        if (v_latch) begin
            v_cur   = lat_a;
            v_latch = 1'b0;
        end
        if (!v_r0[5]) begin
            if (!v_brdy) begin
                v_buf = v_buf | ({v_cpd, 24'd0} >> {v_nib, 2'b00});
                v_nib = v_nib + 4'd2;
            end
            v_brdy = 1'b1;
        end else begin
            cons_bad = cons_bad | v_rp;
            op_v   = 1'b1;
            op_a   = v_cur;
            v_rp   = 1'b1;
            v_rpn  = {1'b0, v_nib[2:0]};
            v_rcan = 1'b0;
            v_rcpd = 1'b1;
            v_nib  = v_nib + 4'd2;
            do_adv = 1'b1;
        end
    end
    // write_ram(), first step: latch, write, BRDY, advance
    if (do_wram) begin
        if (v_latch) begin
            v_cur   = lat_a;
            v_latch = 1'b0;
        end
        op_v   = 1'b1;
        op_we  = 1'b1;
        op_a   = v_cur;
        op_d   = edat;
        v_brdy = 1'b1;
        do_adv = 1'b1;
        post   = P_WR;
    end
    // advance_address(): at the last byte of a unit, the end address returns true, the limit wraps to 0
    if (do_adv) begin
        if (sh5 ? (v_cur[4:0] == 5'h1f) : (v_cur[1:0] == 2'h3)) begin
            if (sh5 ? (v_cur[23:5] == {3'd0, v_end}) : (v_cur[23:2] == {6'd0, v_end}))
                ret = 1'b1;
            else if (sh5 ? (v_cur[23:5] == {3'd0, v_lim}) : (v_cur[23:2] == {6'd0, v_lim}))
                v_cur = 24'd0;
            else
                v_cur = v_cur + 24'd1;
        end else
            v_cur = v_cur + 24'd1;
    end
    case (post)
        P_DRAIN:
            if (ret)
                v_drain = 1'b1;
        P_TK:
            if (ret) begin                       // the last 3 nibbles are not played; repeat: start again
                v_buf = {v_buf[19:0], 12'd0};
                v_nib = (v_nib > 4'd3) ? v_nib - 4'd3 : 4'd0;
                if (v_rp)
                    v_rpn = v_rpn - 4'sd3;
                if (v_r0[4])
                    v_cur = lat_a;
            end
        P_WR:
            if (ret) begin                       // end: EOS, latch again; repeat suppresses further writes
                v_eos   = 1'b1;
                v_latch = 1'b1;
                if (v_r0[4]) begin
                    v_sup = 1'b1;
                    v_co  = 1'b1;
                end
            end
        default: ;
    endcase
end

// memory access queue: the port takes the head when idle; this clk's access goes in behind
always_comb begin
    q0_n    = opq0;
    q1_n    = opq1;
    opn_n   = opn;
    st_mb   = 1'b0;
    op_late = 1'b0;
    if (!mb_req && opn != 2'd0) begin
        st_mb = 1'b1;
        q0_n  = opq1;
        opn_n = opn - 2'd1;
    end
    if (op_v) begin
        if (opn_n == 2'd2)
            op_late = 1'b1;
        else if (opn_n == 2'd1)
            q1_n = {op_we, op_a, op_d};
        else
            q0_n = {op_we, op_a, op_d};
        if (opn_n != 2'd2)
            opn_n = opn_n + 2'd1;
    end
end

// ---------------------------------------------------------------------------------------------------------------
// registers
// ---------------------------------------------------------------------------------------------------------------
logic [1:0]  o_st;                               // output pipeline: 1 interpolation, 2 level
logic signed [15:0] sn_prev, sn_out, o_r;
logic [15:0] sn_pos;
logic [7:0]  sn_lvl;
logic        sn_pl, sn_pr;
logic signed [17:0] mul_a, mul_b;
logic signed [35:0] mul_p;
logic signed [16:0] o_d;
(* ramstyle = "MLAB, no_rw_check" *) logic [17:0] fmem [0:(1<<FLOG2)-1];
logic [FLOG2-1:0] fw, fr;
logic [FLOG2:0]   fcnt;
logic        f_push;
logic [17:0] f_in, f_q;

always_comb begin
    o_d = {sn_out[15], sn_out} - {sn_prev[15], sn_prev};
    if (o_st == 2'd1) begin
        mul_a = {o_d[16], o_d};
        mul_b = {2'b00, sn_pos};
    end else begin
        mul_a = {{2{o_r[15]}}, o_r};
        mul_b = {10'd0, sn_lvl};
    end
    mul_p  = mul_a * mul_b;
    f_push = (o_st == 2'd2);
    f_in   = {mul_p[24:9], sn_pl, sn_pr};
end

always_ff @(posedge clk) begin
    if (rst) begin
        r0 <= 8'd0; r1 <= 8'd0; rlvl <= 8'd0; cpd <= 8'd0;
        rstart <= 16'd0; rend <= 16'd0; rdn <= 16'd0; rlim <= 16'hffff;
        s_eos <= 1'b0; s_brdy <= 1'b1; s_play <= 1'b0; s_drain <= 1'b0; s_iplay <= 1'b0; s_sup <= 1'b0;
        buff <= 32'd0; nib <= 4'd0; pos <= 16'd0; cur <= 24'd0; latch <= 1'b0;
        acc <= 16'sd0; outv <= 16'sd0; prev <= 16'sd0; stp <= 15'd127;
        rp <= 1'b0; rpn <= 4'sd0; rcan <= 1'b0; rcpd <= 1'b0;
        co <= 1'b0; co_dat <= 8'd0;
        eqv <= 60'd0; eqn <= 3'd0;
        opq0 <= 33'd0; opq1 <= 33'd0; opn <= 2'd0;
        mb_req <= 1'b0; mb_we <= 1'b0; mb_addr <= 24'd0; mb_wdata <= 8'd0;
        late <= 1'b0;
        o_st <= 2'd0;
        sn_prev <= 16'sd0; sn_out <= 16'sd0; sn_pos <= 16'd0; sn_lvl <= 8'd0; sn_pl <= 1'b0; sn_pr <= 1'b0;
        o_r <= 16'sd0;
        fw <= '0; fr <= '0; fcnt <= '0;
    end else begin
        r0 <= v_r0; r1 <= v_r1; rlvl <= v_lvl; cpd <= v_cpd;
        rstart <= v_start; rend <= v_end; rdn <= v_dn; rlim <= v_lim;
        s_eos <= v_eos; s_brdy <= v_brdy; s_play <= v_play; s_drain <= v_drain; s_iplay <= v_iplay; s_sup <= v_sup;
        buff <= v_buf; nib <= v_nib; pos <= v_pos; cur <= v_cur; latch <= v_latch;
        acc <= v_acc; outv <= v_out; prev <= v_prev; stp <= v_stp;
        rp <= v_rp; rpn <= v_rpn; rcan <= v_rcan; rcpd <= v_rcpd;
        co <= v_co;
        if (v_co)
            co_dat <= edat;
        eqv <= eq_n;
        eqn <= eqn_n;
        // memory accesses: queue, then the port (low for at least one clk between two requests)
        if (mb_req && mb_ack)
            mb_req <= 1'b0;
        if (st_mb) begin
            mb_req   <= 1'b1;
            mb_we    <= opq0[32];
            mb_addr  <= opq0[31:8];
            mb_wdata <= opq0[7:0];
        end
        opq0 <= q0_n;
        opq1 <= q1_n;
        opn  <= opn_n;
        if (eq_ovf || cons_bad || op_late)
            late <= 1'b1;
        // output: (prev x (0x10000 - pos) + out x pos) >> 16 = prev + ((out - prev) x pos) >> 16; x level >> 9
        if (snap) begin
            sn_prev <= v_prev;
            sn_out  <= v_out;
            sn_pos  <= v_pos;
            sn_lvl  <= v_lvl;
            sn_pl   <= v_r1[7];
            sn_pr   <= v_r1[6];
            o_st    <= 2'd1;
        end else if (o_st == 2'd1) begin
            o_r  <= sn_prev + mul_p[31:16];
            o_st <= 2'd2;
        end else if (o_st == 2'd2)
            o_st <= 2'd0;
        if (f_push) begin
            fmem[fw] <= f_in;
            fw <= fw + 1'b1;
        end
        if (f_pop && fcnt != 0)
            fr <= fr + 1'b1;
        if (f_push && !(f_pop && fcnt != 0))
            fcnt <= fcnt + 1'b1;
        else if (!f_push && f_pop && fcnt != 0)
            fcnt <= fcnt - 1'b1;
    end
end

assign f_q   = fmem[fr];
assign f_ne  = (fcnt != 0);
assign f_val = f_q[17:2];
assign f_pl  = f_q[1];
assign f_pr  = f_q[0];
assign bst   = {s_play, s_brdy, s_eos};

// data read (register 08 while not executing / recording, external): the two nibbles read_ram would return
logic [7:0] rdv;

always_comb begin
    if (latch && nib == 4'd0)
        rdv = cpd;
    else if (latch && nib == 4'd1)
        rdv = {buff[31:28], cpd[7:4]};
    else
        rdv = buff[31:24];
    bdo = (x_reg == 4'h8 && !r0[7] && !r0[6] && r0[5]) ? rdv : 8'd0;
end

logic unused_b;
assign unused_b = ^{m19[2:0], mul_p[35:32], mul_p[15:0], mul_p[8:0], s23[5:0], s17[16:15], l40[7:0], f_q, a18[17:16], o_d};

endmodule
