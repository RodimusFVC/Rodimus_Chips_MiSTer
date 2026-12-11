// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;`. verify/make_scratch_pkg.py appends exactly this text to a scratch copy of the
// master package, which rtl/mc8123_fleet.sv is linted against.

// NEC MC-8123 encrypted Z80, decrypt on read (rtl/rodimus/mc8123, ours; STAGES = latency, instance parameter).
// en = this read is in the encrypted range (board decode: 16B sound 0000-7FFF, System 1 Block Gal 0000-7FFF,
// System 2 0000-BFFF with the banked CPU address), 0 = pass-through; m1 = opcode fetch (Z80 M1); a = Z80 address.
// key_a (combinational from a / m1) = byte address into the game's 8 KB key region (soundcpu:key / maincpu:key);
// din / key_d = the ROM byte and the key byte, both valid in the clock vin = 1 (block RAM ports: tie vin = 1).
// dout = decrypted byte STAGES clocks after the vin clock, held until the next one; vout = vin delayed by STAGES
typedef struct packed {
    logic        en;
    logic        m1;
    logic [15:0] a;
    logic  [7:0] din;
    logic  [7:0] key_d;
    logic        vin;
} mc8123_i_t;
typedef struct packed {
    logic [12:0] key_a;
    logic  [7:0] dout;
    logic        vout;
} mc8123_o_t;
