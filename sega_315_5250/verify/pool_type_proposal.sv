// Sega 315-5250 compare / timer (rtl/rodimus/sega_315_5250, ours). rst = device reset (on the bus: the board resets it
// with its CPU). rd / wr = one-clock strobes of a bus access to word offset a (CPU A4:A1; a board that decodes fewer
// address lines ties the missing ones low) with byte enables be ({UDS, LDS}) and din; dout = read value of offset a,
// combinational (rd only matters for its side effect: offsets 9 / D acknowledge irq). exck = timer clock pin level
// (each rising edge counts; X-board: V0). irq = timer interrupt level; zrd = one-clock read strobe of the sound byte zq,
// clears zint (the sound CPU interrupt level). In one clock: zrd, then the access, then the exck edge
typedef struct packed {
    logic        rst;
    logic        rd;
    logic        wr;
    logic  [3:0] a;
    logic  [1:0] be;
    logic [15:0] din;
    logic        exck;
    logic        zrd;
} sega_315_5250_i_t;
typedef struct packed {
    logic [15:0] dout;
    logic        irq;
    logic  [7:0] zq;
    logic        zint;
} sega_315_5250_o_t;
