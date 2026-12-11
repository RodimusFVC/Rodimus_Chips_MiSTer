// mb8421sv lockstep bench top: u11 = AW 11 (MB8421 / MB8431 pair), u10 = AW 10 (IDT7130 / CY7C131)
module tb_top (
    input  logic        clk, rst,
    input  logic        l_acc, l_we, r_acc, r_we,
    input  logic [10:0] l_addr, r_addr,
    output logic        intl11, intr11, intl10, intr10
);
mb8421sv #(.AW(11)) u11 (.clk(clk), .rst(rst), .l_acc(l_acc), .l_we(l_we), .l_addr(l_addr), .r_acc(r_acc), .r_we(r_we),
    .r_addr(r_addr), .intl(intl11), .intr(intr11));
mb8421sv #(.AW(10)) u10 (.clk(clk), .rst(rst), .l_acc(l_acc), .l_we(l_we), .l_addr(l_addr[9:0]), .r_acc(r_acc), .r_we(r_we),
    .r_addr(r_addr[9:0]), .intl(intl10), .intr(intr10));
endmodule
