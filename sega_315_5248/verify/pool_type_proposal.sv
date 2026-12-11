// Sega 315-5248 multiplier (rtl/rodimus/sega_315_5248, ours). rst = device reset (operands 0, on the bus: the board
// resets it with its CPU). wr = one-clock write strobe of din to word offset a (CPU A2:A1) with byte enables be
// ({UDS, LDS}). dout = read value of offset a, combinational (0 / 1 = the operands, 2 / 3 = high / low word of their
// signed product); there are no read side effects, so no read strobe
typedef struct packed {
    logic        rst;
    logic        wr;
    logic  [1:0] a;
    logic  [1:0] be;
    logic [15:0] din;
} sega_315_5248_i_t;
typedef struct packed {
    logic [15:0] dout;
} sega_315_5248_o_t;
