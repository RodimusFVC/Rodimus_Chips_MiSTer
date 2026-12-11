// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw). The per-board
// parameters come from the Verilator command line (-G..., printed by gen_tables.py vflags) or the RTL defaults.
module tb_top #(
    parameter int SR    = 125000,
    parameter int US    = 4096,
    parameter int NSTEP = 8192,
    parameter int NB    = 9,
    parameter int KW    = 40,
    parameter int FSH   = 29,
    parameter logic [24*KW-1:0] KTAB = {
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 7: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 6: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 5: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 4: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 3: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 2: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C,    // voice 1: R53, R52, R51
        40'h12B08817A, 40'h6C7C47FB7, 40'h879B59FA4C   // voice 0: R53, R52, R51
    }
) (
    input  logic        clk,
    input  logic        rst,
    input  logic        ce,
    input  logic        sreset,
    input  logic        cs_n,
    input  logic        wr_n,
    input  logic  [3:0] a,
    input  logic  [7:0] din,
    output logic signed [13:0] g1_2,
    output logic signed [13:0] g1_4,
    output logic signed [13:0] g1_8,
    output logic signed [13:0] g1_16,
    output logic signed [13:0] g2_2,
    output logic signed [13:0] g2_4,
    output logic signed [13:0] g2_8,
    output logic signed [13:0] g2_16,
    output logic signed [13:0] solo8,
    output logic signed [13:0] solo16,
    output logic        noise,
    output logic        sample_ce,
    output logic        gate,
    output logic        ovf
);

msm5232 #(.SR(SR), .US(US), .NSTEP(NSTEP), .NB(NB), .KW(KW), .FSH(FSH), .KTAB(KTAB)) dut (.*);

endmodule
