// Sega 315-5248 hardware multiplier: two 16-bit operand registers and their signed 32-bit product.
// Based on MAME segaic16_m.cpp (Aaron Giles, BSD-3-Clause)
//
// Register map (word offset a = CPU A2:A1; the chip sees no other address bits):
//   write 0 / 2 : operand X  (byte lanes per be)
//   write 1 / 3 : operand Y
//   read  0     : X
//   read  1     : Y
//   read  2     : (X * Y) >> 16   (signed product, high word)
//   read  3     : (X * Y) & FFFF  (low word)
// There are no read side effects, so the read value is a combinational function of a and the operands: dout
// for offset a is valid in the same clock, also in the clock right after a write (it follows the new operand).
// The product is one signed 16 x 16 multiplier (one Cyclone V DSP block in 18 x 18 mode, no pipeline).

module sega_315_5248 (
    input  logic        clk,
    input  logic        rst,        // synchronous device reset: both operands 0
    input  logic        wr,         // one-clock write strobe
    input  logic  [1:0] a,          // word offset
    input  logic  [1:0] be,         // byte enables {D15-D8, D7-D0} (68000 {UDS, LDS})
    input  logic [15:0] din,
    output logic [15:0] dout        // read value of offset a
);

logic [15:0]        op_x;
logic [15:0]        op_y;
logic signed [31:0] prod;

assign prod = $signed(op_x) * $signed(op_y);

always_comb begin
    case (a)
        2'd0:    dout = op_x;
        2'd1:    dout = op_y;
        2'd2:    dout = prod[31:16];
        default: dout = prod[15:0];
    endcase
end

always_ff @(posedge clk) begin
    if (rst) begin
        op_x <= 16'h0000;
        op_y <= 16'h0000;
    end else if (wr) begin
        if (!a[0]) begin
            if (be[1]) op_x[15:8] <= din[15:8];
            if (be[0]) op_x[7:0]  <= din[7:0];
        end else begin
            if (be[1]) op_y[15:8] <= din[15:8];
            if (be[0]) op_y[7:0]  <= din[7:0];
        end
    end
end

endmodule
