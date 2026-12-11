// tb_top: three chips side by side for the lockstep bench (Verilator --public-flat-rw reaches tb_top.uN.*):
//   u0 = uPD7759, START_DELAY 0;  u1 = uPD7759, START_DELAY 250;  u2 = uPD7756, START_DELAY 0.
// Channel i uses bit i of the 1-bit buses, din / rom_d [8i +: 8], rom_a [17i +: 17], sample [16i +: 16].
module tb_top (
    input  logic        clk,
    input  logic [2:0]  rst,
    input  logic [2:0]  ce,
    input  logic [2:0]  md,
    input  logic [2:0]  reset_n,
    input  logic [2:0]  start,
    input  logic [2:0]  wr,
    input  logic [23:0] din,
    output logic [2:0]  busy_n,
    output logic [2:0]  drq,
    output logic [2:0]  rom_req,
    output logic [50:0] rom_a,
    input  logic [2:0]  rom_ack,
    input  logic [23:0] rom_d,
    output logic [47:0] sample,
    output logic [2:0]  sample_ce
);

upd7759sv #(.UPD7756(0), .START_DELAY(0)) u0 (
    .clk(clk), .rst(rst[0]), .ce(ce[0]), .md(md[0]), .reset_n(reset_n[0]), .start(start[0]), .wr(wr[0]), .din(din[7:0]),
    .busy_n(busy_n[0]), .drq(drq[0]), .rom_req(rom_req[0]), .rom_a(rom_a[16:0]), .rom_ack(rom_ack[0]), .rom_d(rom_d[7:0]),
    .sample(sample[15:0]), .sample_ce(sample_ce[0]));

upd7759sv #(.UPD7756(0), .START_DELAY(250)) u1 (
    .clk(clk), .rst(rst[1]), .ce(ce[1]), .md(md[1]), .reset_n(reset_n[1]), .start(start[1]), .wr(wr[1]), .din(din[15:8]),
    .busy_n(busy_n[1]), .drq(drq[1]), .rom_req(rom_req[1]), .rom_a(rom_a[33:17]), .rom_ack(rom_ack[1]), .rom_d(rom_d[15:8]),
    .sample(sample[31:16]), .sample_ce(sample_ce[1]));

upd7759sv #(.UPD7756(1), .START_DELAY(0)) u2 (
    .clk(clk), .rst(rst[2]), .ce(ce[2]), .md(md[2]), .reset_n(reset_n[2]), .start(start[2]), .wr(wr[2]), .din(din[23:16]),
    .busy_n(busy_n[2]), .drq(drq[2]), .rom_req(rom_req[2]), .rom_a(rom_a[50:34]), .rom_ack(rom_ack[2]), .rom_d(rom_d[23:16]),
    .sample(sample[47:32]), .sample_ce(sample_ce[2]));

endmodule
