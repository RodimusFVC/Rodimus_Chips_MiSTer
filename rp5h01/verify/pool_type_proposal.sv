// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. make_scratch_pkg.py appends exactly this text to a scratch copy of the master
// package, which rtl/rp5h01_fleet.sv is linted against.

// RP5H01 security PROM (rtl/rodimus/rp5h01, ours). por = power-on (MAME device_reset: counter 0, 6-bit mode),
// ce_n = /CE (low = enabled; while high every pin is ignored and both outputs read 1), reset (0->1 clears the counter),
// clock (1->0 counts), test (1 = 7-bit counter mode); rom_we / rom_a / rom_d = the 16 PROM bytes (MRA, overdump as MAME).
// o: data = bit (7 - counter[2:0]) of byte (counter & mode) >> 3, counter = counter bit 5
typedef struct packed {
    logic        por;
    logic        ce_n;
    logic        reset;
    logic        clock;
    logic        test;
    logic        rom_we;
    logic  [3:0] rom_a;
    logic  [7:0] rom_d;
} rp5h01_i_t;

typedef struct packed {
    logic        data;
    logic        counter;
} rp5h01_o_t;
