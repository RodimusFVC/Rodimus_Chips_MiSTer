//============================================================================
//  hmcs40_suite_tb.sv — Verilator top for the HMCS40 differential suite.
//  Wraps rtl/rodimus/hmcs40/hmcs40.sv with a word-wide program store and a
//  request/ack ROM model shaped like alpha8201.sv's byte-pair reader
//  (request -> data+ack a couple of cycles later -> one idle cycle).
//============================================================================
module hmcs40_suite_tb (
    input  wire        clk,
    input  wire        reset,
    input  wire        hlt_in,
    input  wire [3:0]  r0_in, r1_in, r2_in, r3_in, r4_in, r5_in, r6_in, r7_in,
    input  wire [15:0] d_in,
    input  wire        int0_in,
    input  wire        int1_in,

    output wire [10:0] dbg_pc,
    output wire [9:0]  dbg_op,
    output wire        dbg_illegal,
    output wire [3:0]  dbg_a, dbg_b, dbg_x, dbg_y,
    output wire [15:0] d_out,
    output wire [3:0]  r0_out, r1_out, r2_out, r3_out, r4_out, r5_out, r6_out, r7_out,
    output wire        d_we, r_we,
    output wire [2:0]  r_we_idx,
    output wire        cen_o
);
    // PRODUCTION fetch path under test: alpha8201.sv's rb_state byte-pair reader
    // feeding off a registered (1-clk) byte ROM, exactly like champbas_rom's dpram_dc.
    // The earlier simplified word ROM bypassed this and could not expose a
    // "pipelined read in a cycle-gated FSM" latch-timing bug.
    reg [7:0] rom [0:8191];

    wire [12:0] mcu_addr;
    reg  [7:0]  mcu_data;
    always @(posedge clk) mcu_data <= rom[mcu_addr];   // registered read, 1 clk

    wire [15:0] d_out_w;
    wire [3:0]  r_out_w [0:7];

    alpha8201 #(.CEN_DIV(16'd15)) u_wrap (
        .clk(clk), .reset(reset),
        .mcu_start(int0_in), .bus_dir(1'b1),
        .ext_addr(10'd0), .ext_din(8'd0), .ext_dout(), .ext_we(1'b0),
        .mcu_addr(mcu_addr), .mcu_data(mcu_data),
        .dbg_pc(dbg_pc), .dbg_op(dbg_op), .dbg_illegal(dbg_illegal),
        .dbg_mcu_ram_addr(), .dbg_mcu_rd_en(), .dbg_mcu_wr_en()
    );

    assign cen_o  = u_wrap.cen;
    assign d_out  = u_wrap.u_mcu.d_out;
    assign r0_out = u_wrap.u_mcu.r0_out; assign r1_out = u_wrap.u_mcu.r1_out;
    assign r2_out = u_wrap.u_mcu.r2_out; assign r3_out = u_wrap.u_mcu.r3_out;
    assign r4_out = u_wrap.u_mcu.r4_out; assign r5_out = u_wrap.u_mcu.r5_out;
    assign r6_out = u_wrap.u_mcu.r6_out; assign r7_out = u_wrap.u_mcu.r7_out;
    assign d_we   = u_wrap.u_mcu.d_we;
    assign r_we   = u_wrap.u_mcu.r_we;
    assign r_we_idx = u_wrap.u_mcu.r_we_idx;
    assign dbg_a = u_wrap.u_mcu.dbg_a; assign dbg_b = u_wrap.u_mcu.dbg_b;
    assign dbg_x = u_wrap.u_mcu.dbg_x; assign dbg_y = u_wrap.u_mcu.dbg_y;
endmodule
