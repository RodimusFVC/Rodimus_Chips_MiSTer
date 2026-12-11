// System 16B board routing for the 315-5195 mapper: which regions the board maps at an address (claim, for the mapper's
// decode) and where a region access the mapper hands over goes (target and word address inside it).
// Based on MAME segas16b.cpp (Aaron Giles, BSD-3-Clause)
//
// Regions as the 16B board wires them (offsets are inside the region, mirrored over the region's size):
//   7  I/O, 16 KB                    tgt 1 (IO)
//   6  palette RAM, 4 KB             tgt 2 (PAL)
//   5  tile RAM 64 KB + text RAM 4 KB: text above 0x10000 (a 64 KB region is text RAM throughout), tile below
//                                    tgt 4 (TEXT) / 3 (TILE)
//   4  sprite RAM, 2 KB              tgt 5 (SPR)
//   3  work RAM, 16 KB (256 KB on the System 16C map)
//                                    tgt 6 (WRAM)
//   2, 1, 0 by ROM board:
//                 region 2                       region 1                         region 0
//     5358 small  ROM +0x20000, 128 KB           ROM +0x10000, 128 KB             ROM +0, 128 KB
//     5358        ROM +0x40000, 128 KB           ROM +0x20000, 128 KB             ROM +0, 128 KB
//     5521, 5704  tile bank, write only (tgt 8)  ROM +0x40000, 256 KB             ROM +0, 256 KB
//     5797        second compare chip (tgt 9)    math chips + tile bank, 16 KB (tgt 10)   ROM +0, 512 KB
//     Korean      nothing                        YM2413 port, write only (tgt 11) ROM +0, 256 KB
// A ROM region maps reads only where ROM exists (its offset into the program ROM must be below the ROM size; the part of
// the window past the end of the ROM is not mapped, so reads there fall to the next region / the mapper registers) and
// takes every write in its window without effect (tgt 0). Write-only regions do not map reads.
// Everything here is combinational. Connect the mapper's dec_a[18:1], rsize[5:0] and acc_off[18:1]: nothing above them
// matters on this board (regions 3-7 always map their whole window; no ROM region repeats with a period above 512 KB).

module sega_315_5195_s16b (
    input  logic  [2:0] romboard,       // 0 = 171-5358 small ROMs, 1 = 171-5358, 2 = 171-5521, 3 = 171-5704, 4 = 171-5797, 5 = Korean
    input  logic  [7:0] rom_64k,        // size of the 68000 program ROM in 64 KB units
    input  logic        wram_256k,      // 256 KB work RAM (System 16C) instead of 16 KB

    // to / from the mapper's decode
    input  logic [18:1] dec_a,
    input  logic        dec_rw,
    input  logic  [5:0] rsize,          // regions 0-2
    output logic  [7:0] claim,

    // routing of the mapper's region access
    input  logic  [2:0] acc_rgn,
    input  logic [18:1] acc_off,
    input  logic  [1:0] acc_size,
    input  logic        acc_rw,
    output logic  [3:0] tgt,            // 0 none (write absorbed), 1 IO, 2 PAL, 3 TILE, 4 TEXT, 5 SPR, 6 WRAM, 7 ROM,
                                        // 8 tile bank, 9 compare chip 2, 10 math, 11 YM2413
    output logic [19:1] tgt_a           // word address inside the target (ROM: program-ROM byte address / 2)
);

localparam logic [3:0] T_NONE = 4'd0, T_IO = 4'd1, T_PAL = 4'd2, T_TILE = 4'd3, T_TEXT = 4'd4, T_SPR = 4'd5,
                       T_WRAM = 4'd6, T_ROM = 4'd7, T_BANK = 4'd8, T_CMP2 = 4'd9, T_MATH = 4'd10, T_YM = 4'd11;
localparam logic [1:0] K_NONE = 2'd0, K_ROM = 2'd1, K_RW = 2'd2, K_WO = 2'd3;      // what region 0-2 holds

// what region n (0-2) holds on this ROM board
function automatic logic [1:0] kind(input logic [2:0] rb, input logic [1:0] n);
    kind = K_ROM;
    if (n == 2'd2 && (rb == 3'd2 || rb == 3'd3)) kind = K_WO;
    if (n == 2'd2 && rb == 3'd4)                 kind = K_RW;
    if (n == 2'd2 && rb == 3'd5)                 kind = K_NONE;
    if (n == 2'd1 && rb == 3'd4)                 kind = K_RW;
    if (n == 2'd1 && rb == 3'd5)                 kind = K_WO;
endfunction

// ROM region n: offset into the program ROM, in words
function automatic logic [18:1] rom_base(input logic [2:0] rb, input logic [1:0] n);
    rom_base = 18'h00000;
    if (n == 2'd1) rom_base = (rb == 3'd0) ? 18'h08000 : (rb == 3'd1) ? 18'h10000 : 18'h20000;
    if (n == 2'd2) rom_base = (rb == 3'd0) ? 18'h10000 : 18'h20000;
endfunction

// ROM region length - 1 in words (the ROM repeats with this period inside the region)
function automatic logic [18:1] rom_lenm(input logic [2:0] rb);
    rom_lenm = (rb <= 3'd1) ? 18'h0FFFF : (rb == 3'd4) ? 18'h3FFFF : 18'h1FFFF;
endfunction

// region offset of a word address for a size code
function automatic logic [18:1] offset_of(input logic [18:1] a, input logic [1:0] s);
    case (s)
        2'd0:    offset_of = {3'd0, a[15:1]};
        2'd1:    offset_of = {2'd0, a[16:1]};
        default: offset_of = a;
    endcase
endfunction

// does a region of kind k map an access at region offset o (rd = read)
function automatic logic claims(input logic [1:0] k, input logic rd, input logic [18:1] o, input logic [18:1] base,
                                input logic [18:1] lenm, input logic [7:0] sz64k);
    logic [23:1] romw;
    logic [23:1] basew;
    logic [23:1] locw;
    romw  = {sz64k, 15'h0000};
    basew = {5'd0, base};
    locw  = {5'd0, o & lenm};
    case (k)
        K_ROM:   claims = rd ? ((basew < romw) && (locw < (romw - basew))) : 1'b1;
        K_RW:    claims = 1'b1;
        K_WO:    claims = !rd;
        default: claims = 1'b0;
    endcase
endfunction

// ---------------------------------------------------------------- claim
logic [1:0] k0, k1, k2;
assign k0 = kind(romboard, 2'd0);
assign k1 = kind(romboard, 2'd1);
assign k2 = kind(romboard, 2'd2);

assign claim[7:3] = 5'b11111;
assign claim[0] = claims(k0, dec_rw, offset_of(dec_a, rsize[1:0]), rom_base(romboard, 2'd0), rom_lenm(romboard), rom_64k);
assign claim[1] = claims(k1, dec_rw, offset_of(dec_a, rsize[3:2]), rom_base(romboard, 2'd1), rom_lenm(romboard), rom_64k);
assign claim[2] = claims(k2, dec_rw, offset_of(dec_a, rsize[5:4]), rom_base(romboard, 2'd2), rom_lenm(romboard), rom_64k);

// ---------------------------------------------------------------- routing
logic  [1:0] kr;
logic [19:1] rloc;
assign kr   = (acc_rgn == 3'd0) ? k0 : (acc_rgn == 3'd1) ? k1 : k2;
assign rloc = {1'b0, rom_base(romboard, acc_rgn[1:0])} + {1'b0, acc_off & rom_lenm(romboard)};

always_comb begin
    tgt   = T_NONE;
    tgt_a = 19'd0;
    case (acc_rgn)
        3'd7: begin tgt = T_IO;  tgt_a = {6'd0, acc_off[13:1]}; end
        3'd6: begin tgt = T_PAL; tgt_a = {8'd0, acc_off[11:1]}; end
        3'd5: begin
            if (acc_size == 2'd0 || acc_off[16]) begin tgt = T_TEXT; tgt_a = {8'd0, acc_off[11:1]}; end
            else                                 begin tgt = T_TILE; tgt_a = {4'd0, acc_off[15:1]}; end
        end
        3'd4: begin tgt = T_SPR; tgt_a = {9'd0, acc_off[10:1]}; end
        3'd3: begin tgt = T_WRAM; tgt_a = wram_256k ? {2'd0, acc_off[17:1]} : {6'd0, acc_off[13:1]}; end
        default: begin
            case (kr)
                K_ROM: if (acc_rw) begin tgt = T_ROM; tgt_a = rloc; end
                K_RW: begin
                    if (acc_rgn == 3'd1) begin tgt = T_MATH; tgt_a = {6'd0, acc_off[13:1]}; end
                    else                 begin tgt = T_CMP2; tgt_a = {4'd0, acc_off[15:1]}; end
                end
                K_WO: begin
                    if (acc_rgn == 3'd1) begin tgt = T_YM;   tgt_a = {4'd0, acc_off[15:1]}; end
                    else                 begin tgt = T_BANK; tgt_a = {4'd0, acc_off[15:1]}; end
                end
                default: ;
            endcase
        end
    endcase
end

endmodule
