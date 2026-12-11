//============================================================================
//  wrap_tb.sv — Verilator top for the ALPHA-8201 WRAPPER differential.
//  Instantiates the production rtl/rodimus/hmcs40/alpha8201.sv (rb_state byte-pair
//  ROM reader + shared RAM + rd/wr gates) against a registered byte ROM.
//============================================================================
module wrap_tb #(parameter [15:0] CEN_DIV = 16'd63) (
    input  wire        clk,
    input  wire        reset,
    input  wire        mcu_start,
    input  wire        bus_dir,
    input  wire [9:0]  ext_addr,
    input  wire [7:0]  ext_din,
    input  wire        ext_we,
    output wire [7:0]  ext_dout,
    output wire [10:0] dbg_pc
);
    reg [7:0] rom [0:8191];
    wire [12:0] mcu_addr;
    reg  [7:0]  mcu_data;
    always @(posedge clk) mcu_data <= rom[mcu_addr];   // registered, 1 clk (dpram_dc shape)

    alpha8201 #(.CEN_DIV(CEN_DIV)) u_wrap (
        .clk(clk), .reset(reset),
        .mcu_start(mcu_start), .bus_dir(bus_dir),
        .ext_addr(ext_addr), .ext_din(ext_din), .ext_dout(ext_dout), .ext_we(ext_we),
        .mcu_addr(mcu_addr), .mcu_data(mcu_data),
        .dbg_pc(dbg_pc), .dbg_op(), .dbg_illegal(),
        .dbg_mcu_ram_addr(), .dbg_mcu_rd_en(), .dbg_mcu_wr_en()
    );
endmodule
