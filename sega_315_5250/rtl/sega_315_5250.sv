// Sega 315-5250 compare / timer: a signed range compare with a 16-bit history, a 12-bit up-counter clocked by the EXCK pin
// that raises a 68000 interrupt, and a one-byte mailbox to a sound CPU.
// Based on MAME segaic16_m.cpp (Aaron Giles, BSD-3-Clause)
//
// Register map (word offset a = CPU A4:A1):
//   write 0 : bound 1          (byte lanes per be), then compare
//   write 1 : bound 2          then compare
//   write 2 : value            then compare and shift the result into the history
//   write 4 : clear history    (data ignored)
//   write 6 : value            then compare, history untouched
//   write 8 / C : reload value (bits 11-0 used)
//   write 9 / D : acknowledge the timer interrupt (data ignored)
//   write A / E : timer control (bit 0 = count enable)
//   write B / F : sound byte   (D7-D0 whatever be says), raises zint
//   read  0 / 1 / 2 : bound 1 / bound 2 / value;  read 5 = bound 2, read 6 = value
//   read  3 : compare flag     (8000 = value below the smaller bound, 4000 = above the larger one, 0 = inside)
//   read  4 : history          (bit n = result n since the last clear was inside; results 16-31 are lost, result 32
//                               lands in bit 0 again: the position counter wraps every 32 results)
//   read  7 : clamped value    (the value limited to [min, max])
//   read  9 / D : FFFF, and acknowledges the timer interrupt (rd strobe)
//   other reads : FFFF
// Timer: every rising edge of exck (sampled on clk) is one count: a counter of FFF reloads from the reload register and
// raises irq (also when counting is disabled); otherwise it counts up while enabled.
//
// Timing contract: everything is synchronous to clk. dout is a combinational function of a and the registers (valid in
// the same clock; no side effects). rd / wr / zrd are one-clock strobes; their effects are visible after the clock edge.
// Several events in one clock act in this order: zrd, then the bus access, then the exck edge (so a sound write in the
// same clock as zrd leaves zint set, an acknowledge in the same clock as a timer expiry leaves irq set, and an exck edge
// sees a reload / enable written in the same clock). rst wins over everything else in its clock except the exck edge
// detector, which keeps its state across rst (only power-up clears it).

module sega_315_5250 (
    input  logic        clk,
    input  logic        rst,        // synchronous device reset
    input  logic        rd,         // one-clock read strobe (offsets 9 / D acknowledge the timer interrupt)
    input  logic        wr,         // one-clock write strobe
    input  logic  [3:0] a,          // word offset
    input  logic  [1:0] be,         // byte enables {D15-D8, D7-D0} (68000 {UDS, LDS})
    input  logic [15:0] din,
    output logic [15:0] dout,       // read value of offset a
    input  logic        exck,       // timer clock pin level
    output logic        irq,        // timer interrupt to the 68000 (level, held until acknowledged)
    input  logic        zrd,        // one-clock sound CPU read strobe: clears zint
    output logic  [7:0] zq,         // sound byte for the sound CPU
    output logic        zint        // sound interrupt (level, held until zrd)
);

logic [15:0] bnd1;
logic [15:0] bnd2;
logic [15:0] val;
logic [15:0] hist;
logic  [4:0] hbit;
logic [11:0] reload;
logic        cnt_en;
logic [11:0] cnt;
logic  [7:0] snd;
logic        irq_q;
logic        zint_q;
logic [15:0] cmp_val;
logic  [1:0] cmp_flag;              // {below, above}
logic        exck_q = 1'b0;         // power-up 0; not cleared by rst

// write decode
logic        w_b1, w_b2, w_val, w_hist_upd, w_hist_clr, w_reload, w_ack, w_ctl, w_snd;
assign w_b1       = wr && (a == 4'h0);
assign w_b2       = wr && (a == 4'h1);
assign w_val      = wr && (a == 4'h2 || a == 4'h6);
assign w_hist_upd = wr && (a == 4'h2);
assign w_hist_clr = wr && (a == 4'h4);
assign w_reload   = wr && (a[1:0] == 2'h0) && a[3];
assign w_ack      = (wr || rd) && (a[1:0] == 2'h1) && a[3];
assign w_ctl      = wr && (a[1:0] == 2'h2) && a[3];
assign w_snd      = wr && (a[1:0] == 2'h3) && a[3];

// byte-lane merge of din into a register
function automatic logic [15:0] merge(input logic [15:0] old, input logic [15:0] d, input logic [1:0] lanes);
    merge = {lanes[1] ? d[15:8] : old[15:8], lanes[0] ? d[7:0] : old[7:0]};
endfunction

// register values after this clock's write
logic [15:0] n_bnd1, n_bnd2, n_val;
logic [11:0] n_reload;
logic        n_en;
assign n_bnd1     = w_b1  ? merge(bnd1, din, be) : bnd1;
assign n_bnd2     = w_b2  ? merge(bnd2, din, be) : bnd2;
assign n_val      = w_val ? merge(val,  din, be) : val;
assign n_reload   = w_reload ? {be[1] ? din[11:8] : reload[11:8], be[0] ? din[7:0] : reload[7:0]} : reload;
assign n_en       = (w_ctl && be[0]) ? din[0] : cnt_en;

// compare of the new values (the result registers always hold the compare of the current bounds and value)
logic signed [15:0] s_b1, s_b2, s_v, s_min, s_max;
logic               below, above, in_rng;
logic        [15:0] n_cmp_val;
assign s_b1      = n_bnd1;
assign s_b2      = n_bnd2;
assign s_v       = n_val;
assign s_min     = (s_b1 < s_b2) ? s_b1 : s_b2;
assign s_max     = (s_b1 > s_b2) ? s_b1 : s_b2;
assign below     = (s_v < s_min);
assign above     = !below && (s_v > s_max);
assign in_rng    = !below && !above;
assign n_cmp_val = below ? s_min : above ? s_max : s_v;

// timer
logic        rise;
logic        fire;
assign rise = exck && !exck_q;
assign fire = rise && (cnt == 12'hFFF);

always_ff @(posedge clk) begin
    exck_q <= exck;
    if (rst) begin
        bnd1     <= 16'h0000;
        bnd2     <= 16'h0000;
        val      <= 16'h0000;
        hist     <= 16'h0000;
        hbit     <= 5'd0;
        reload   <= 12'h000;
        cnt_en   <= 1'b0;
        cnt      <= 12'h000;
        snd      <= 8'h00;
        irq_q    <= 1'b0;
        zint_q   <= 1'b0;
        cmp_val  <= 16'h0000;
        cmp_flag <= 2'b00;
    end else begin
        bnd1     <= n_bnd1;
        bnd2     <= n_bnd2;
        val      <= n_val;
        reload   <= n_reload;
        cnt_en   <= n_en;
        cmp_val  <= n_cmp_val;
        cmp_flag <= {below, above};
        if (w_hist_clr) begin
            hist <= 16'h0000;
            hbit <= 5'd0;
        end else if (w_hist_upd) begin
            if (!hbit[4] && in_rng) hist[hbit[3:0]] <= 1'b1;
            hbit <= hbit + 5'd1;
        end
        if (w_snd) snd <= din[7:0];
        zint_q <= (zint_q && !zrd) || w_snd;
        irq_q  <= (irq_q && !w_ack) || fire;
        if (rise) begin
            if (cnt == 12'hFFF) cnt <= n_reload;
            else if (n_en)      cnt <= cnt + 12'd1;
        end
    end
end

always_comb begin
    case (a)
        4'h0:    dout = bnd1;
        4'h1:    dout = bnd2;
        4'h2:    dout = val;
        4'h3:    dout = {cmp_flag, 14'h0000};
        4'h4:    dout = hist;
        4'h5:    dout = bnd2;
        4'h6:    dout = val;
        4'h7:    dout = cmp_val;
        default: dout = 16'hFFFF;
    endcase
end

assign irq  = irq_q;
assign zq   = snd;
assign zint = zint_q;

endmodule
