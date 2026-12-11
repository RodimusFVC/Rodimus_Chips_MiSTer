// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        m_wr,
    input  logic [15:0] m_a,
    input  logic  [7:0] m_din,
    output logic [22:0] m_va,
    output logic        m_we,
    input  logic        s_wr,
    input  logic [15:0] s_a,
    input  logic  [7:0] s_din,
    output logic [22:0] s_va,
    output logic        s_we,
    input  logic        vblank,
    input  logic        firq_in,
    output logic        m_irq,
    output logic        m_firq,
    output logic        s_irq,
    output logic        s_firq,
    output logic        main_reset,
    output logic        sub_reset,
    output logic  [1:0] wdog_kick
);

namco_c117 dut (.*);

endmodule
