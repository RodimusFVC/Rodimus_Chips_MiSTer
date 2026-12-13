//============================================================================
//
//  ym2608sv_adpcma: YM2608 (OPNA) ADPCM-A rhythm unit (6 channels, internal 8 KB ROM)
//  Copyright (C) 2026 Rodimus
//
//  Based on MAME 3rdparty/ymfm/src/ymfm_adpcm.cpp / .h (adpcm_a_engine / _channel) and ymfm_opn.cpp (ym2608:
//  reset, clock_fm_and_adpcm) (Aaron Giles, BSD-3-Clause)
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
// Runs in ym2203sv_core's sequencer order: register writes (10-1F) and /IC are popped from its event queue (x_aw,
// x_ars; rdy gates the pops), an FM sample (x_atk) clocks the channels when the envelope counter's low 2 bits are 0
// (channels 5 / 6 only when bit 2 is 0, as ymfm does) and sums the 6 outputs into sum_l / sum_r; done holds them
// until the sequencer takes them (x_fin). The fixed start / end addresses of the YM2608's six drums are constants;
// the ROM itself comes through the read port (ra_*), one byte per two nibbles. Channel state in one M10K (6 x 37).

module ym2608sv_adpcma (
    input  logic               clk,
    input  logic               rst,             // power-on (synchronous, high)
    input  logic               x_aw,            // register write (ADPCM-A register x_areg = OPNA 10-1F)
    input  logic         [3:0] x_areg,
    input  logic         [7:0] x_adat,
    input  logic               x_ars,           // /IC
    input  logic               x_atk,           // FM sample: x_egc = envelope counter bits 2:0 after its step
    input  logic         [2:0] x_egc,
    input  logic               x_fin,           // the sequencer took sum_l / sum_r
    output logic               rdy,             // idle: takes the next popped event
    output logic               done,            // sum_l / sum_r hold this FM sample's outputs
    output logic signed [17:0] sum_l,
    output logic signed [17:0] sum_r,
    output logic               ra_req,          // rhythm ROM read: high with ra_addr stable until the clk of ra_ack
    output logic        [12:0] ra_addr,
    input  logic               ra_ack,          // ra_data valid (this clk); ignored while ra_req is low
    input  logic         [7:0] ra_data
);

localparam logic [2:0] A_IDLE = 3'd0;
localparam logic [2:0] A_SWP  = 3'd1;           // channel RAM writes: /IC clear, key-on start state
localparam logic [2:0] A_EX   = 3'd2;           // FM sample: channel c (RAM data in), clock + output
localparam logic [2:0] A_WT   = 3'd3;           // waiting for the ROM byte of channel c
localparam logic [2:0] A_DN   = 3'd4;           // sums ready

// fixed sample ranges of the internal ROM (ymfm ym2608::reset set_start_end): start, end + 1
function automatic [13:0] a_start(input [2:0] ch);
    case (ch)
        3'd0:    a_start = 14'h0000;
        3'd1:    a_start = 14'h01c0;
        3'd2:    a_start = 14'h0440;
        3'd3:    a_start = 14'h1b80;
        3'd4:    a_start = 14'h1d00;
        default: a_start = 14'h1f80;
    endcase
endfunction

function automatic [13:0] a_end1(input [2:0] ch);
    case (ch)
        3'd0:    a_end1 = 14'h01c0;
        3'd1:    a_end1 = 14'h0440;
        3'd2:    a_end1 = 14'h1b80;
        3'd3:    a_end1 = 14'h1d00;
        3'd4:    a_end1 = 14'h1f80;
        default: a_end1 = 14'h2000;
    endcase
endfunction

// step table (ymfm adpcm_a_channel::clock s_steps)
function automatic [10:0] a_step(input [5:0] ix);
    case (ix)
        6'd0:  a_step = 11'd16;   6'd1:  a_step = 11'd17;   6'd2:  a_step = 11'd19;   6'd3:  a_step = 11'd21;
        6'd4:  a_step = 11'd23;   6'd5:  a_step = 11'd25;   6'd6:  a_step = 11'd28;   6'd7:  a_step = 11'd31;
        6'd8:  a_step = 11'd34;   6'd9:  a_step = 11'd37;   6'd10: a_step = 11'd41;   6'd11: a_step = 11'd45;
        6'd12: a_step = 11'd50;   6'd13: a_step = 11'd55;   6'd14: a_step = 11'd60;   6'd15: a_step = 11'd66;
        6'd16: a_step = 11'd73;   6'd17: a_step = 11'd80;   6'd18: a_step = 11'd88;   6'd19: a_step = 11'd97;
        6'd20: a_step = 11'd107;  6'd21: a_step = 11'd118;  6'd22: a_step = 11'd130;  6'd23: a_step = 11'd143;
        6'd24: a_step = 11'd157;  6'd25: a_step = 11'd173;  6'd26: a_step = 11'd190;  6'd27: a_step = 11'd209;
        6'd28: a_step = 11'd230;  6'd29: a_step = 11'd253;  6'd30: a_step = 11'd279;  6'd31: a_step = 11'd307;
        6'd32: a_step = 11'd337;  6'd33: a_step = 11'd371;  6'd34: a_step = 11'd408;  6'd35: a_step = 11'd449;
        6'd36: a_step = 11'd494;  6'd37: a_step = 11'd544;  6'd38: a_step = 11'd598;  6'd39: a_step = 11'd658;
        6'd40: a_step = 11'd724;  6'd41: a_step = 11'd796;  6'd42: a_step = 11'd876;  6'd43: a_step = 11'd963;
        6'd44: a_step = 11'd1060; 6'd45: a_step = 11'd1166; 6'd46: a_step = 11'd1282; 6'd47: a_step = 11'd1411;
        default: a_step = 11'd1552;
    endcase
endfunction

logic [2:0]  st;
logic [2:0]  c;                                  // channel being worked on
logic [5:0]  play;                               // m_playing
logic [5:0]  kmask;                              // A_SWP: channels to put in the key-on start state
logic        clrall;                             // A_SWP: clear every channel (/IC, power-on)
logic        tk_pend;                            // an FM sample started while the channel RAM was being swept
logic [2:0]  tk_egc;
logic        cken;                               // this FM sample clocks the channels in cmask
logic [5:0]  cmask;
logic [6:0]  pl [0:5];                           // registers 08-0D: L (6), R (5), instrument level (4:0)
logic [5:0]  tl;                                 // register 01: total level

// channel RAM: nibble (36) | low nibble of the byte (35:32) | address (31:18) | accumulator (17:6) | step index (5:0)
(* ramstyle = "M10K, no_rw_check" *) logic [36:0] cst [0:7];
logic [2:0]  ram_ra, ram_wa;
logic [36:0] q, ram_wd;
logic        ram_we;

always_ff @(posedge clk) begin
    if (ram_we)
        cst[ram_wa] <= ram_wd;
    q <= cst[ram_ra];
end

// ---------------------------------------------------------------------------------------------------------------
// channel clock + output (ymfm adpcm_a_channel::clock / output) of channel c, with the ROM byte in byt
// ---------------------------------------------------------------------------------------------------------------
logic        q_nib;
logic [3:0]  q_lo;
logic [13:0] q_cur;
logic [11:0] q_acc;
logic [5:0]  q_idx;
logic        need;                               // this clock reads a new byte
logic        ck;
logic [7:0]  byt;
logic        n_play, n_nib, dec;
logic [3:0]  n_lo, dat;
logic [13:0] n_cur;
logic [11:0] n_acc;
logic [5:0]  n_idx;
logic [10:0] stp;
logic [14:0] m15;
logic [6:0]  idx7;
logic [6:0]  vol;
logic [2:0]  vm;
logic signed [15:0] a16;
logic signed [19:0] p20;
logic signed [19:0] p20s;
logic signed [15:0] v16;
logic [6:0]  plc;

always_comb begin
    q_nib = q[36];
    q_lo  = q[35:32];
    q_cur = q[31:18];
    q_acc = q[17:6];
    q_idx = q[5:0];
    ck    = cken && cmask[c];
    need  = ck && play[c] && !q_nib && (q_cur != a_end1(c));
    byt   = ra_data;
    n_play = play[c];
    n_nib  = q_nib;
    n_lo   = q_lo;
    n_cur  = q_cur;
    n_acc  = q_acc;
    n_idx  = q_idx;
    dec    = 1'b0;
    dat    = q_lo;
    if (ck) begin
        if (!play[c])
            n_acc = 12'd0;
        else if (!q_nib) begin
            if (q_cur == a_end1(c)) begin            // end address (inclusive) passed: stop
                n_play = 1'b0;
                n_acc  = 12'd0;
            end else begin                           // nibble 0: the byte's high nibble, address + 1
                dat   = byt[7:4];
                n_lo  = byt[3:0];
                n_cur = q_cur + 14'd1;
                n_nib = 1'b1;
                dec   = 1'b1;
            end
        end else begin                               // nibble 1: the low nibble
            n_nib = 1'b0;
            dec   = 1'b1;
        end
    end
    // delta = (2 x magnitude + 1) x step / 8; the 12-bit accumulator wraps; index +-, clamped to 0..48
    stp  = a_step(q_idx);
    m15  = (dat[2] ? {1'b0, stp, 3'b000} : 15'd0) + (dat[1] ? {2'b00, stp, 2'b00} : 15'd0)
         + (dat[0] ? {3'b000, stp, 1'b0} : 15'd0) + {4'd0, stp};
    if (dec) begin
        n_acc = dat[3] ? q_acc - m15[14:3] : q_acc + m15[14:3];
        case (dat[2:0])
            3'd4:    idx7 = {1'b0, q_idx} + 7'd2;
            3'd5:    idx7 = {1'b0, q_idx} + 7'd5;
            3'd6:    idx7 = {1'b0, q_idx} + 7'd7;
            3'd7:    idx7 = {1'b0, q_idx} + 7'd9;
            default: idx7 = {1'b0, q_idx} - 7'd1;
        endcase
        if (idx7[6])                                 // below 0
            n_idx = 6'd0;
        else if (idx7 > 7'd48)
            n_idx = 6'd48;
        else
            n_idx = idx7[5:0];
    end else
        idx7 = 7'd0;
    // output: volume = (level ^ 1F) + (total level ^ 3F); >= 63 silent; x (15 - vol & 7) >> (5 + vol >> 3), & ~3
    plc  = pl[c];
    vol  = {2'b00, ~plc[4:0]} + {1'b0, ~tl};
    vm   = ~vol[2:0];
    a16  = {n_acc, 4'b0000};
    p20  = {a16[15], a16, 3'b000} + (vm[2] ? {{2{a16[15]}}, a16, 2'b00} : 20'sd0)
         + (vm[1] ? {{3{a16[15]}}, a16, 1'b0} : 20'sd0) + (vm[0] ? {{4{a16[15]}}, a16} : 20'sd0);
    p20s = p20 >>> ({1'b0, vol[5:3]} + 4'd5);
    v16  = (vol >= 7'd63) ? 16'sd0 : {p20s[15:2], 2'b00};
end

always_comb begin
    ram_we = 1'b0;
    ram_wa = c;
    ram_wd = {n_nib, n_lo, n_cur, n_acc, n_idx};
    ram_ra = c;
    case (st)
        A_IDLE:
            ram_ra = 3'd0;                           // channel 0 ready for an FM sample
        A_SWP: begin
            ram_we = clrall || kmask[c];
            ram_wd = {1'b0, 4'd0, kmask[c] ? a_start(c) : 14'd0, 12'd0, 6'd0};
        end
        A_EX:
            if (!need) begin
                ram_we = 1'b1;
                ram_ra = c + 3'd1;
            end
        A_WT:
            if (ra_req && ra_ack) begin
                ram_we = 1'b1;
                ram_ra = c + 3'd1;
            end
        default: ;
    endcase
end

assign rdy = (st == A_IDLE);

logic [5:0] kon_m;
logic [5:0] play_b;                              // play after this clk's /IC
logic       adv;                                 // channel c done this clk

assign kon_m  = x_adat[5:0];
assign play_b = x_ars ? 6'd0 : play;
assign adv    = ((st == A_EX) && !need) || ((st == A_WT) && ra_req && ra_ack);

always_ff @(posedge clk) begin
    if (rst) begin
        st     <= A_SWP;
        c      <= 3'd0;
        play   <= 6'd0;
        kmask  <= 6'd0;
        clrall <= 1'b1;
        tk_pend <= 1'b0;
        tk_egc <= 3'd0;
        cken   <= 1'b0;
        cmask  <= 6'd0;
        for (int i = 0; i < 6; i = i + 1)
            pl[i] <= 7'h7f;
        tl     <= 6'd0;
        done   <= 1'b0;
        sum_l  <= 18'sd0;
        sum_r  <= 18'sd0;
        ra_req <= 1'b0;
        ra_addr <= 13'd0;
    end else begin
        if (x_atk) begin                             // (an entry with a write and a tick: the write's sweep first)
            tk_pend <= 1'b1;
            tk_egc  <= x_egc;
        end
        case (st)
            A_IDLE: begin
                if (x_ars) begin                     // reset: registers (pans on, level 1F), channels cleared
                    play   <= 6'd0;
                    tl     <= 6'd0;
                    for (int i = 0; i < 6; i = i + 1)
                        pl[i] <= 7'h7f;
                    clrall <= 1'b1;
                    kmask  <= 6'd0;
                    c      <= 3'd0;
                    st     <= A_SWP;
                end
                if (x_aw) begin
                    case (x_areg)
                        4'h0:
                            if (x_adat[7])           // dump: key off
                                play <= play_b & ~kon_m;
                            else begin               // key on: start address, nibble / accumulator / index 0
                                play  <= play_b | kon_m;
                                kmask <= kon_m;
                                c     <= 3'd0;
                                st    <= A_SWP;
                            end
                        4'h1:
                            tl <= x_adat[5:0];
                        4'h8, 4'h9, 4'ha, 4'hb, 4'hc, 4'hd:
                            pl[x_areg[2:0]] <= {x_adat[7:6], x_adat[4:0]};
                        default: ;
                    endcase
                end
                if (x_atk || tk_pend) begin
                    tk_pend <= 1'b0;
                    cken  <= x_atk ? (x_egc[1:0] == 2'd0) : (tk_egc[1:0] == 2'd0);
                    cmask <= (x_atk ? x_egc[2] : tk_egc[2]) ? 6'h0f : 6'h3f;
                    c     <= 3'd0;
                    sum_l <= 18'sd0;
                    sum_r <= 18'sd0;
                    st    <= A_EX;
                end
            end
            A_SWP: begin
                c <= c + 3'd1;
                if (c == 3'd5) begin
                    clrall <= 1'b0;
                    kmask  <= 6'd0;
                    c      <= 3'd0;
                    st     <= A_IDLE;
                end
            end
            A_EX:
                if (need) begin
                    ra_req  <= 1'b1;
                    ra_addr <= q_cur[12:0];
                    st      <= A_WT;
                end
            A_WT:
                if (ra_ack)
                    ra_req <= 1'b0;
            A_DN:
                if (x_fin) begin
                    done <= 1'b0;
                    st   <= A_IDLE;
                end
            default:
                st <= A_IDLE;
        endcase
        if (adv) begin                               // channel c clocked: state written, output summed
            play[c] <= n_play;
            if (plc[6])
                sum_l <= sum_l + {{2{v16[15]}}, v16};
            if (plc[5])
                sum_r <= sum_r + {{2{v16[15]}}, v16};
            if (c == 3'd5) begin
                done <= 1'b1;
                st   <= A_DN;
            end else begin
                c  <= c + 3'd1;
                st <= A_EX;
            end
        end
    end
end

logic unused_a;
assign unused_a = ^{idx7, p20s[19:16], p20s[1:0], m15[2:0]};

endmodule
