// tb_cmp: information-only side-by-side run of ay8910sv and jotego's jt49_bus (a scratch copy in the build folder,
// never part of this chip). Same bus traffic into both; internals brought out for verify/jt49cmp/cmp.cpp.
module tb_cmp (
    input  logic        clk,
    input  logic        rst,
    input  logic        cen,
    input  logic        bdir,
    input  logic        bc1,
    input  logic  [7:0] din,
    input  logic  [7:0] ioa_in,
    input  logic  [7:0] iob_in,
    // ay8910sv, port A pins mode (MAME read callback set), port B latch mode
    output logic  [7:0] m_dout,
    output logic  [7:0] m_ioa_out,
    output logic        m_ioa_wr,
    output logic [14:0] m_ch_idx,
    output logic  [2:0] m_ch_env,
    output logic [47:0] m_ch_val,
    output logic [17:0] m_mix,
    output logic        m_sample,
    output logic  [2:0] m_tout,
    output logic [16:0] m_rng,
    output logic  [4:0] m_evol,
    // ay8910sv, both ports latch mode
    output logic  [7:0] l_dout,
    // jt49_bus, COMP 0
    output logic  [7:0] j_dout,
    output logic  [7:0] j_ioa_out,
    output logic  [7:0] j_a,
    output logic  [7:0] j_b,
    output logic  [7:0] j_c,
    output logic  [9:0] j_sound,
    output logic        j_sample,
    output logic  [2:0] j_bit,
    output logic        j_noise,
    output logic  [4:0] j_env,
    output logic [14:0] j_log
);

ay8910sv #(.TYPE(0), .PORTA_PINS(1'b1), .PORTB_PINS(1'b0)) mine (
    .clk(clk), .rst(rst), .cen(cen), .sel(1'b1), .bdir(bdir), .bc2(1'b1), .bc1(bc1), .din(din), .dout(m_dout),
    .ioa_in(ioa_in), .iob_in(iob_in), .ioa_out(m_ioa_out), .iob_out(), .ioa_wr(m_ioa_wr), .iob_wr(), .ioa_oe(), .iob_oe(),
    .ch_idx(m_ch_idx), .ch_env(m_ch_env), .ch_val(m_ch_val), .mix(m_mix), .sample(m_sample)
);
assign m_tout = mine.tout;
assign m_rng  = mine.rng;
assign m_evol = mine.estep ^ (mine.eatt ? 5'h0F : 5'h00);

ay8910sv #(.TYPE(0)) latchmode (
    .clk(clk), .rst(rst), .cen(cen), .sel(1'b1), .bdir(bdir), .bc2(1'b1), .bc1(bc1), .din(din), .dout(l_dout),
    .ioa_in(ioa_in), .iob_in(iob_in), .ioa_out(), .iob_out(), .ioa_wr(), .iob_wr(), .ioa_oe(), .iob_oe(),
    .ch_idx(), .ch_env(), .ch_val(), .mix(), .sample()
);

jt49_bus #(.COMP(3'b000)) jt (
    .rst_n(~rst), .clk(clk), .clk_en(cen), .bdir(bdir), .bc1(bc1), .din(din), .sel(1'b1),
    .dout(j_dout), .sound(j_sound), .A(j_a), .B(j_b), .C(j_c), .sample(j_sample),
    .IOA_in(ioa_in), .IOA_out(j_ioa_out), .IOB_in(iob_in), .IOB_out()
);
assign j_bit   = {jt.u_jt49.bitC, jt.u_jt49.bitB, jt.u_jt49.bitA};
assign j_noise = jt.u_jt49.noise;
assign j_env   = jt.u_jt49.envelope;
assign j_log   = {jt.u_jt49.logC, jt.u_jt49.logB, jt.u_jt49.logA};

endmodule
