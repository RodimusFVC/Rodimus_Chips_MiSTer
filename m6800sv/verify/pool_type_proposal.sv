// pool_type_proposal.sv -- proposed master chip_pool_pkg types for m6800sv (owner-approved 2026-12-02: one superset
// type replaces m6800_i_t / m6803_i_t / hd63701_i_t; pin-true names).  NOT in the master yet: it goes in with the
// first core that swaps (Qix sound, MC6802).  Fields a core does not use are tied in its dispatcher.

typedef struct packed {
    logic        reset_n;
    logic        halt_n;
    logic        mr;            // memory ready (6802 / 6301X / Y), 1 = ready
    logic        re;            // RAM enable (6802 / 6802NS), 1 = on-chip RAM on
    logic        irq_n;
    logic        nmi_n;
    logic        irq2_n;        // 6301X / Y
    logic        is3_n;         // port 3 input strobe (6801 / 6301)
    logic        tin;           // timer input capture pin
    logic        cen4;          // four enables per E cycle
    logic  [7:0] d;             // external data bus
    logic  [7:0] rom_d;         // on-chip ROM data, from the dispatcher's ROM block
    logic  [7:0] p1_in, p2_in, p3_in, p4_in, p5_in, p6_in, p7_in;
} m6800_i_t;

typedef struct packed {
    logic [15:0] a;
    logic  [7:0] dout;
    logic        rw;
    logic        vma;
    logic        ba;
    logic        e;
    logic        q;
    logic        x_cs;          // external bus cycle (VMA and not an on-chip address)
    logic        os3_n;         // port 3 output strobe
    logic [13:0] rom_a;         // on-chip ROM address (up to 16 KB)
    logic  [7:0] p1_out, p2_out, p3_out, p4_out, p5_out, p6_out, p7_out;
    logic  [7:0] p1_ddr, p2_ddr, p3_ddr, p4_ddr, p5_ddr, p6_ddr, p7_ddr;
} m6800_o_t;
