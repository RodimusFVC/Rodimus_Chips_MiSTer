// tb_top.sv — bench wrapper only (not part of the chip): one adc0808 per DIV value of tb_adc.cpp, each with its own
// pins. Exports the internal state for the per-clock compare.
module tb_top #(
    parameter integer N = 4
) (
    input  wire            clk,
    input  wire [N-1:0]    reset,
    input  wire [N-1:0]    start,
    input  wire [N-1:0]    ale,
    input  wire [N-1:0]    aos,
    input  wire [N-1:0]    rd,
    input  wire [N*3-1:0]  addr,
    input  wire [N*64-1:0] vin,
    output wire [N*8-1:0]  dout,
    output wire [N-1:0]    eoc,
    output wire [N-1:0]    eoc_ff,
    output wire [N*2-1:0]  st,
    output wire [N*16-1:0] tmr,
    output wire [N-1:0]    mstart,
    output wire [N*3-1:0]  adr,
    output wire [N*16-1:0] divno
);
    // must match DIVS[] in tb_adc.cpp (checked at start-up through divno)
    function integer div_of;
        input integer i;
        begin
            case (i)
                0: div_of = 1;
                1: div_of = 2;
                2: div_of = 3;
                3: div_of = 48;          // Food Fight 36.288 MHz / 756 kHz, Escape 42.954545 MHz / 894.886 kHz
                default: div_of = 0;
            endcase
        end
    endfunction

    genvar i;
    generate
        for (i = 0; i < N; i = i + 1) begin : g
            localparam integer D = div_of(i);
            localparam [15:0]  DN = D[15:0];
            adc0808 #(.DIV(D)) u (
                .clk(clk), .reset(reset[i]), .start(start[i]), .ale(ale[i]), .aos(aos[i]), .rd(rd[i]),
                .addr(addr[i*3 +: 3]), .vin(vin[i*64 +: 64]),
                .dout(dout[i*8 +: 8]), .eoc(eoc[i]), .eoc_ff(eoc_ff[i])
            );
            assign st[i*2 +: 2]     = u.st;
            assign tmr[i*16 +: 16]  = u.t;
            assign mstart[i]        = u.m_start;
            assign adr[i*3 +: 3]    = u.adr;
            assign divno[i*16 +: 16] = DN;
        end
    endgenerate
endmodule
