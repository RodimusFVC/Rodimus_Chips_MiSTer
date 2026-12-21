// tb_top: one ym3526sv for the lockstep bench (Verilator --public-flat-rw reaches tb_top.u.*). TYPE is set per build.
module tb_top #(
    parameter int TYPE  = 0,
    parameter int QLOG2 = 4
) (
    input  logic               clk,
    input  logic               rst,
    input  logic               opl2,
    input  logic               ce,
    input  logic               cs_n,
    input  logic               we_n,
    input  logic               rd_n,
    input  logic               a0,
    input  logic         [7:0] din,
    output logic         [7:0] dout,
    output logic               irq_n,
    input  logic               ic_n,
    output logic signed [15:0] snd,
    output logic               sample_ce,
    output logic               ovf,
    output logic               mem_req,
    output logic               mem_we,
    output logic        [20:0] mem_a,
    output logic         [7:0] mem_wd,
    input  logic               mem_ack,
    input  logic         [7:0] mem_rd,
    input  logic         [7:0] kb_in,
    output logic         [7:0] kb_out,
    output logic               kb_we,
    input  logic         [3:0] io_in,
    output logic         [3:0] io_out,
    output logic         [3:0] io_dir,
    output logic               io_we
);

ym3526sv #(.TYPE(TYPE), .QLOG2(QLOG2)) u (
    .clk(clk), .rst(rst), .opl2(opl2), .ce(ce), .cs_n(cs_n), .we_n(we_n), .rd_n(rd_n), .a0(a0), .din(din), .dout(dout),
    .irq_n(irq_n), .ic_n(ic_n), .snd(snd), .sample_ce(sample_ce), .ovf(ovf),
    .mem_req(mem_req), .mem_we(mem_we), .mem_a(mem_a), .mem_wd(mem_wd), .mem_ack(mem_ack), .mem_rd(mem_rd),
    .kb_in(kb_in), .kb_out(kb_out), .kb_we(kb_we), .io_in(io_in), .io_out(io_out), .io_dir(io_dir), .io_we(io_we)
);

endmodule
