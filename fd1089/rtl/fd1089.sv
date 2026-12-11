//============================================================================
//
//  fd1089.sv — Sega / Hitachi FD1089A / FD1089B encrypted 68000, decrypt on read
//  Copyright (C) 2026 Rodimus
//
//  SPDX-License-Identifier: BSD-3-Clause
//  Algorithm and tables from MAME src/mame/sega/fd1089.cpp / fd1089.h
//  (license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Andreas Naive, Charles MacDonald;
//   decryption tables by Charles MacDonald, decryption algorithm by Nicola Salmoria, LCG by Andreas Naive).
//  The table blocks between the GENERATED markers are written by verify/gen_fd1089.py from fd1089.cpp
//  (`--check` re-reads fd1089.cpp and compares); change the generator, not the blocks.
//
//  One decrypt-on-read stage between the core's ROM store and the CPU's data input.  Only ROM reads go through it.
//    chip : 0 = not encrypted (pass-through), 1 = FD1089A, 2 = FD1089B, 3 = reserved (pass-through)
//    op   : 1 = the 68000 FC pins say program space (FC[1:0] == 2'b10): MAME's "opcodes" table.  0 = data table.
//    a    : word address = CPU byte address bits [23:1], taken relative to the start of MAME's maincpu region
//           (the encrypted ROM is mapped at CPU address 0 on System 16: use the CPU address as is)
//    key_a: byte address into the 8 KB key region ("maincpu:key"), combinational from {a, op}:
//             key_a = {~op, a[22:15], a[8], a[4], a[2], a[0]}      (opcode half 0x0000, data half 0x1000)
//    key_d: the key byte for key_a, one clock after key_a (the caller's ROM read port)
//    din  : the encrypted word from the ROM store, valid in the same clock as key_d
//    dout : decrypted word, STAGES clocks after din / key_d / op / chip are presented (default STAGES = 1:
//           registered once, like sega_decrypt).  key == 0x00 means "don't decrypt" (MAME: returns the word).
//  op and chip must be valid in the same clock as din and key_d (the 68000 holds FC for the whole bus cycle).
//  Only word bits 15..10, 6 and 3 are encrypted; the other 8 bits pass through unchanged (MAME's mask 0xfc48).
//
//  STAGES = 1: the whole decode in one clock.  STAGES = 2: a register after the 256-entry base table
//  (cuts the longest path in two) and latency 2.
//
//============================================================================

module fd1089
#(
    parameter STAGES = 1                // 1 or 2 (latency in clocks)
)
(
    input             clk,
    input       [1:0] chip,             // 0 = not encrypted, 1 = FD1089A, 2 = FD1089B
    input             op,               // program-space access (FC[1:0] == 2'b10)
    input      [22:0] a,                // CPU byte address [23:1] (word address)
    input      [15:0] din,              // encrypted word from ROM
    input       [7:0] key_d,            // key byte for key_a (one clock after key_a)
    output     [12:0] key_a,            // key region byte address
    output reg [15:0] dout              // decrypted word
);

    //------------------------------------------------------------------------
    // key address (MAME decrypt_one: tbl_num + (opcode ? 0 : 1) * 0x1000)
    //   tbl_num = bit1 | bit3 << 1 | bit5 << 2 | bit9 << 3 | bits[23:16] << 4  of the byte address
    //------------------------------------------------------------------------
    assign key_a = { ~op, a[22:15], a[8], a[4], a[2], a[0] };

    wire unused_ok = &{1'b0, a[14:9], a[7:5], a[3], a[1]};

    //------------------------------------------------------------------------
    // tables
    //------------------------------------------------------------------------
    // GENERATED-BEGIN base (s_basetable_fd1089)
    function [7:0] base(input [7:0] i);
        case (i)
            8'h00: base = 8'h00;
            8'h01: base = 8'h1c;
            8'h02: base = 8'h76;
            8'h03: base = 8'h6a;
            8'h04: base = 8'h5e;
            8'h05: base = 8'h42;
            8'h06: base = 8'h24;
            8'h07: base = 8'h38;
            8'h08: base = 8'h4b;
            8'h09: base = 8'h67;
            8'h0a: base = 8'had;
            8'h0b: base = 8'h81;
            8'h0c: base = 8'he9;
            8'h0d: base = 8'hc5;
            8'h0e: base = 8'h03;
            8'h0f: base = 8'h2f;
            8'h10: base = 8'h45;
            8'h11: base = 8'h69;
            8'h12: base = 8'haf;
            8'h13: base = 8'h83;
            8'h14: base = 8'he7;
            8'h15: base = 8'hcb;
            8'h16: base = 8'h01;
            8'h17: base = 8'h2d;
            8'h18: base = 8'h02;
            8'h19: base = 8'h1e;
            8'h1a: base = 8'h78;
            8'h1b: base = 8'h64;
            8'h1c: base = 8'h5c;
            8'h1d: base = 8'h40;
            8'h1e: base = 8'h2a;
            8'h1f: base = 8'h36;
            8'h20: base = 8'h32;
            8'h21: base = 8'h2e;
            8'h22: base = 8'h44;
            8'h23: base = 8'h58;
            8'h24: base = 8'he4;
            8'h25: base = 8'hf8;
            8'h26: base = 8'h9e;
            8'h27: base = 8'h82;
            8'h28: base = 8'h29;
            8'h29: base = 8'h05;
            8'h2a: base = 8'hcf;
            8'h2b: base = 8'he3;
            8'h2c: base = 8'h93;
            8'h2d: base = 8'hbf;
            8'h2e: base = 8'h79;
            8'h2f: base = 8'h55;
            8'h30: base = 8'h3f;
            8'h31: base = 8'h13;
            8'h32: base = 8'hd5;
            8'h33: base = 8'hf9;
            8'h34: base = 8'h85;
            8'h35: base = 8'ha9;
            8'h36: base = 8'h63;
            8'h37: base = 8'h4f;
            8'h38: base = 8'hb8;
            8'h39: base = 8'ha4;
            8'h3a: base = 8'hc2;
            8'h3b: base = 8'hde;
            8'h3c: base = 8'h6e;
            8'h3d: base = 8'h72;
            8'h3e: base = 8'h18;
            8'h3f: base = 8'h04;
            8'h40: base = 8'h0c;
            8'h41: base = 8'h10;
            8'h42: base = 8'h7a;
            8'h43: base = 8'h66;
            8'h44: base = 8'hfc;
            8'h45: base = 8'he0;
            8'h46: base = 8'h86;
            8'h47: base = 8'h9a;
            8'h48: base = 8'h47;
            8'h49: base = 8'h6b;
            8'h4a: base = 8'ha1;
            8'h4b: base = 8'h8d;
            8'h4c: base = 8'hbb;
            8'h4d: base = 8'h97;
            8'h4e: base = 8'h51;
            8'h4f: base = 8'h7d;
            8'h50: base = 8'h17;
            8'h51: base = 8'h3b;
            8'h52: base = 8'hfd;
            8'h53: base = 8'hd1;
            8'h54: base = 8'heb;
            8'h55: base = 8'hc7;
            8'h56: base = 8'h0d;
            8'h57: base = 8'h21;
            8'h58: base = 8'ha0;
            8'h59: base = 8'hbc;
            8'h5a: base = 8'hda;
            8'h5b: base = 8'hc6;
            8'h5c: base = 8'h50;
            8'h5d: base = 8'h4c;
            8'h5e: base = 8'h26;
            8'h5f: base = 8'h3a;
            8'h60: base = 8'h3e;
            8'h61: base = 8'h22;
            8'h62: base = 8'h48;
            8'h63: base = 8'h54;
            8'h64: base = 8'h46;
            8'h65: base = 8'h5a;
            8'h66: base = 8'h3c;
            8'h67: base = 8'h20;
            8'h68: base = 8'h25;
            8'h69: base = 8'h09;
            8'h6a: base = 8'hc3;
            8'h6b: base = 8'hef;
            8'h6c: base = 8'hc1;
            8'h6d: base = 8'hed;
            8'h6e: base = 8'h2b;
            8'h6f: base = 8'h07;
            8'h70: base = 8'h6d;
            8'h71: base = 8'h41;
            8'h72: base = 8'h87;
            8'h73: base = 8'hab;
            8'h74: base = 8'h89;
            8'h75: base = 8'ha5;
            8'h76: base = 8'h6f;
            8'h77: base = 8'h43;
            8'h78: base = 8'h1a;
            8'h79: base = 8'h06;
            8'h7a: base = 8'h60;
            8'h7b: base = 8'h7c;
            8'h7c: base = 8'h62;
            8'h7d: base = 8'h7e;
            8'h7e: base = 8'h14;
            8'h7f: base = 8'h08;
            8'h80: base = 8'h0a;
            8'h81: base = 8'h16;
            8'h82: base = 8'h70;
            8'h83: base = 8'h6c;
            8'h84: base = 8'hdc;
            8'h85: base = 8'hc0;
            8'h86: base = 8'haa;
            8'h87: base = 8'hb6;
            8'h88: base = 8'h4d;
            8'h89: base = 8'h61;
            8'h8a: base = 8'ha7;
            8'h8b: base = 8'h8b;
            8'h8c: base = 8'hf7;
            8'h8d: base = 8'hdb;
            8'h8e: base = 8'h11;
            8'h8f: base = 8'h3d;
            8'h90: base = 8'h5b;
            8'h91: base = 8'h77;
            8'h92: base = 8'hbd;
            8'h93: base = 8'h91;
            8'h94: base = 8'he1;
            8'h95: base = 8'hcd;
            8'h96: base = 8'h0b;
            8'h97: base = 8'h27;
            8'h98: base = 8'h80;
            8'h99: base = 8'h9c;
            8'h9a: base = 8'hf6;
            8'h9b: base = 8'hea;
            8'h9c: base = 8'h56;
            8'h9d: base = 8'h4a;
            8'h9e: base = 8'h2c;
            8'h9f: base = 8'h30;
            8'ha0: base = 8'hb0;
            8'ha1: base = 8'hac;
            8'ha2: base = 8'hca;
            8'ha3: base = 8'hd6;
            8'ha4: base = 8'hee;
            8'ha5: base = 8'hf2;
            8'ha6: base = 8'h98;
            8'ha7: base = 8'h84;
            8'ha8: base = 8'h37;
            8'ha9: base = 8'h1b;
            8'haa: base = 8'hdd;
            8'hab: base = 8'hf1;
            8'hac: base = 8'h95;
            8'had: base = 8'hb9;
            8'hae: base = 8'h73;
            8'haf: base = 8'h5f;
            8'hb0: base = 8'h39;
            8'hb1: base = 8'h15;
            8'hb2: base = 8'hdf;
            8'hb3: base = 8'hf3;
            8'hb4: base = 8'h9b;
            8'hb5: base = 8'hb7;
            8'hb6: base = 8'h71;
            8'hb7: base = 8'h5d;
            8'hb8: base = 8'hb2;
            8'hb9: base = 8'hae;
            8'hba: base = 8'hc4;
            8'hbb: base = 8'hd8;
            8'hbc: base = 8'hec;
            8'hbd: base = 8'hf0;
            8'hbe: base = 8'h96;
            8'hbf: base = 8'h8a;
            8'hc0: base = 8'ha8;
            8'hc1: base = 8'hb4;
            8'hc2: base = 8'hd2;
            8'hc3: base = 8'hce;
            8'hc4: base = 8'hd0;
            8'hc5: base = 8'hcc;
            8'hc6: base = 8'ha6;
            8'hc7: base = 8'hba;
            8'hc8: base = 8'h1f;
            8'hc9: base = 8'h33;
            8'hca: base = 8'hf5;
            8'hcb: base = 8'hd9;
            8'hcc: base = 8'hfb;
            8'hcd: base = 8'hd7;
            8'hce: base = 8'h1d;
            8'hcf: base = 8'h31;
            8'hd0: base = 8'h57;
            8'hd1: base = 8'h7b;
            8'hd2: base = 8'hb1;
            8'hd3: base = 8'h9d;
            8'hd4: base = 8'hb3;
            8'hd5: base = 8'h9f;
            8'hd6: base = 8'h59;
            8'hd7: base = 8'h75;
            8'hd8: base = 8'h8c;
            8'hd9: base = 8'h90;
            8'hda: base = 8'hfa;
            8'hdb: base = 8'he6;
            8'hdc: base = 8'hf4;
            8'hdd: base = 8'he8;
            8'hde: base = 8'h8e;
            8'hdf: base = 8'h92;
            8'he0: base = 8'h12;
            8'he1: base = 8'h0e;
            8'he2: base = 8'h68;
            8'he3: base = 8'h74;
            8'he4: base = 8'he2;
            8'he5: base = 8'hfe;
            8'he6: base = 8'h94;
            8'he7: base = 8'h88;
            8'he8: base = 8'h65;
            8'he9: base = 8'h49;
            8'hea: base = 8'h8f;
            8'heb: base = 8'ha3;
            8'hec: base = 8'h99;
            8'hed: base = 8'hb5;
            8'hee: base = 8'h7f;
            8'hef: base = 8'h53;
            8'hf0: base = 8'h35;
            8'hf1: base = 8'h19;
            8'hf2: base = 8'hd3;
            8'hf3: base = 8'hff;
            8'hf4: base = 8'hc9;
            8'hf5: base = 8'he5;
            8'hf6: base = 8'h23;
            8'hf7: base = 8'h0f;
            8'hf8: base = 8'hbe;
            8'hf9: base = 8'ha2;
            8'hfa: base = 8'hc8;
            8'hfb: base = 8'hd4;
            8'hfc: base = 8'h4e;
            8'hfd: base = 8'h52;
            8'hfe: base = 8'h34;
            8'hff: base = 8'h28;
        endcase
    endfunction
    // GENERATED-END base

    // addr_param / data_param: {xorval, s7, s6, s5, s4, s3, s2, s1, s0}; out bit i = in bit s_i
    // GENERATED-BEGIN addr_param (s_addr_params)
    function [31:0] addr_param(input [3:0] i);
        case (i)
            4'd0 : addr_param = { 8'h23, 3'd6, 3'd4, 3'd5, 3'd7, 3'd3, 3'd0, 3'd1, 3'd2 };
            4'd1 : addr_param = { 8'h92, 3'd2, 3'd5, 3'd3, 3'd6, 3'd7, 3'd1, 3'd0, 3'd4 };
            4'd2 : addr_param = { 8'hb8, 3'd6, 3'd7, 3'd4, 3'd2, 3'd0, 3'd5, 3'd1, 3'd3 };
            4'd3 : addr_param = { 8'h74, 3'd5, 3'd3, 3'd7, 3'd1, 3'd4, 3'd6, 3'd0, 3'd2 };
            4'd4 : addr_param = { 8'hcf, 3'd7, 3'd4, 3'd1, 3'd0, 3'd6, 3'd2, 3'd3, 3'd5 };
            4'd5 : addr_param = { 8'hc4, 3'd3, 3'd1, 3'd6, 3'd4, 3'd5, 3'd0, 3'd2, 3'd7 };
            4'd6 : addr_param = { 8'h51, 3'd5, 3'd7, 3'd2, 3'd4, 3'd3, 3'd1, 3'd6, 3'd0 };
            4'd7 : addr_param = { 8'h14, 3'd7, 3'd2, 3'd0, 3'd6, 3'd1, 3'd3, 3'd4, 3'd5 };
            4'd8 : addr_param = { 8'h7f, 3'd3, 3'd5, 3'd6, 3'd0, 3'd2, 3'd1, 3'd7, 3'd4 };
            4'd9 : addr_param = { 8'h03, 3'd2, 3'd3, 3'd4, 3'd0, 3'd6, 3'd7, 3'd5, 3'd1 };
            4'd10: addr_param = { 8'h96, 3'd3, 3'd1, 3'd7, 3'd5, 3'd2, 3'd4, 3'd6, 3'd0 };
            4'd11: addr_param = { 8'h30, 3'd7, 3'd6, 3'd2, 3'd3, 3'd0, 3'd4, 3'd5, 3'd1 };
            4'd12: addr_param = { 8'he2, 3'd1, 3'd0, 3'd3, 3'd7, 3'd4, 3'd5, 3'd2, 3'd6 };
            4'd13: addr_param = { 8'h72, 3'd1, 3'd6, 3'd0, 3'd5, 3'd7, 3'd2, 3'd4, 3'd3 };
            4'd14: addr_param = { 8'hf5, 3'd0, 3'd4, 3'd1, 3'd2, 3'd6, 3'd5, 3'd7, 3'd3 };
            4'd15: addr_param = { 8'h5b, 3'd0, 3'd7, 3'd5, 3'd3, 3'd1, 3'd4, 3'd2, 3'd6 };
        endcase
    endfunction
    // GENERATED-END addr_param

    // GENERATED-BEGIN data_param (s_data_params_a)
    function [31:0] data_param(input [3:0] i);
        case (i)
            4'd0 : data_param = { 8'h55, 3'd6, 3'd5, 3'd1, 3'd0, 3'd7, 3'd4, 3'd2, 3'd3 };
            4'd1 : data_param = { 8'h94, 3'd7, 3'd6, 3'd4, 3'd2, 3'd0, 3'd5, 3'd1, 3'd3 };
            4'd2 : data_param = { 8'h8d, 3'd1, 3'd4, 3'd2, 3'd3, 3'd0, 3'd6, 3'd7, 3'd5 };
            4'd3 : data_param = { 8'h9a, 3'd4, 3'd3, 3'd5, 3'd6, 3'd0, 3'd2, 3'd1, 3'd7 };
            4'd4 : data_param = { 8'h72, 3'd4, 3'd3, 3'd7, 3'd0, 3'd5, 3'd6, 3'd1, 3'd2 };
            4'd5 : data_param = { 8'hff, 3'd1, 3'd7, 3'd2, 3'd3, 3'd6, 3'd4, 3'd5, 3'd0 };
            4'd6 : data_param = { 8'h06, 3'd6, 3'd5, 3'd3, 3'd2, 3'd4, 3'd1, 3'd0, 3'd7 };
            4'd7 : data_param = { 8'hc5, 3'd3, 3'd5, 3'd1, 3'd4, 3'd2, 3'd7, 3'd0, 3'd6 };
            4'd8 : data_param = { 8'hec, 3'd4, 3'd7, 3'd5, 3'd1, 3'd6, 3'd0, 3'd2, 3'd3 };
            4'd9 : data_param = { 8'h89, 3'd3, 3'd5, 3'd0, 3'd6, 3'd1, 3'd2, 3'd7, 3'd4 };
            4'd10: data_param = { 8'h5c, 3'd1, 3'd3, 3'd0, 3'd7, 3'd5, 3'd2, 3'd4, 3'd6 };
            4'd11: data_param = { 8'h3f, 3'd7, 3'd3, 3'd0, 3'd2, 3'd4, 3'd6, 3'd1, 3'd5 };
            4'd12: data_param = { 8'h57, 3'd6, 3'd4, 3'd7, 3'd2, 3'd1, 3'd5, 3'd3, 3'd0 };
            4'd13: data_param = { 8'hf7, 3'd6, 3'd3, 3'd7, 3'd0, 3'd5, 3'd4, 3'd2, 3'd1 };
            4'd14: data_param = { 8'h3a, 3'd6, 3'd1, 3'd3, 3'd2, 3'd7, 3'd4, 3'd5, 3'd0 };
            4'd15: data_param = { 8'hac, 3'd1, 3'd6, 3'd3, 3'd5, 3'd0, 3'd7, 3'd4, 3'd2 };
        endcase
    endfunction
    // GENERATED-END data_param

    // bitswap<8>(v, s7..s0) with s = {s7, ..., s0} (3 bits each)
    function [7:0] permute(input [7:0] v, input [23:0] s);
        reg [2:0] i7, i6, i5, i4, i3, i2, i1, i0;
        begin
            i7 = s[23:21]; i6 = s[20:18]; i5 = s[17:15]; i4 = s[14:12];
            i3 = s[11:9];  i2 = s[8:6];   i1 = s[5:3];   i0 = s[2:0];
            permute = { v[i7], v[i6], v[i5], v[i4], v[i3], v[i2], v[i1], v[i0] };
        end
    endfunction

    //------------------------------------------------------------------------
    // rearrange_key (fd1089_base_device::rearrange_key)
    //------------------------------------------------------------------------
    function [7:0] rearrange_key(input [7:0] key, input opcode);
        reg [7:0] t;
        begin
            t = key;
            if (!opcode) begin
                t = t ^ 8'h10;
                t = t ^ 8'h20;
                if (!t[3]) t = t ^ 8'h02;
                t = { t[1], t[0], t[6], t[4], t[3], t[5], t[2], t[7] };         // bitswap<8>(t,1,0,6,4,3,5,2,7)
                if (t[6]) t = { t[7], t[6], t[2], t[4], t[5], t[3], t[1], t[0] }; // bitswap<8>(t,7,6,2,4,5,3,1,0)
            end else begin
                t = t ^ 8'h04;
                t = t ^ 8'h08;
                t = t ^ 8'h10;
                if (!t[3]) t = t ^ 8'h20;
                if (t[7])  t = t ^ 8'h40;
                t = { t[5], t[7], t[6], t[4], t[2], t[3], t[1], t[0] };         // bitswap<8>(t,5,7,6,4,2,3,1,0)
                if (t[6]) t = { t[7], t[6], t[5], t[3], t[2], t[4], t[1], t[0] }; // bitswap<8>(t,7,6,5,3,2,4,1,0)
            end
            if (t[6]) begin
                if (t[5]) t = t ^ 8'h10;
            end else begin
                if (!t[4]) t = t ^ 8'h20;
            end
            rearrange_key = t;
        end
    endfunction

    //------------------------------------------------------------------------
    // common first half of decode(): address permute, xors, base table
    //------------------------------------------------------------------------
    //   th = table[7:3], t0 = table[0] (the other table bits are not used here)
    function [7:0] decode_pre(input [7:0] val, input [4:0] th, input t0, input opcode);
        reg [31:0] p;
        reg [7:0]  v;
        begin
            p = addr_param(th[4:1]);
            v = permute(val, p[23:0]) ^ p[31:24];
            if (th[0]) v = v ^ 8'h01;                  // table[3]
            if (t0)    v = v ^ 8'hb1;                  // table[0]
            if (opcode) v = v ^ 8'h34;
            if (!opcode && th[3]) v = v ^ 8'h01;       // table[6]
            decode_pre = base(v);
        end
    endfunction

    //------------------------------------------------------------------------
    // second half, FD1089A (fd1089a_device::decode after the base table)
    //------------------------------------------------------------------------
    //   k = {table[6:4], table[2:0]} (table[7] and [3] are not used here)
    function [7:0] tail_a(input [7:0] v0, input [5:0] k, input opcode);
        reg [7:0]  v;
        reg [3:0]  family;
        reg [31:0] q;
        reg        t6, t5, t4, t2, t1, t0;
        begin
            { t6, t5, t4, t2, t1, t0 } = k;
            v = v0;
            family = { 1'b0, t2, t1, t0 };
            if (!opcode) begin
                if (!t6 && t2) family[3] = ~family[3];
                if (t4)          family[3] = ~family[3];
            end else begin
                if (t6 && t2)  family[3] = ~family[3];
                if (t5)          family[3] = ~family[3];
            end

            if (t0) begin
                if (v[0]) v = v ^ 8'hc0;
                if ((!v[6]) ^ v[4]) v = { v[7], v[6], v[5], v[4], v[1], v[0], v[2], v[3] };  // bitswap<8>(v,7,6,5,4,1,0,2,3)
            end else begin
                if ((!v[6]) ^ v[4]) v = { v[7], v[6], v[5], v[4], v[0], v[1], v[3], v[2] };  // bitswap<8>(v,7,6,5,4,0,1,3,2)
            end
            if (!v[6]) v = { v[7], v[6], v[5], v[4], v[2], v[3], v[0], v[1] };               // bitswap<8>(v,7,6,5,4,2,3,0,1)

            q = data_param(family);
            v = v ^ q[31:24];
            tail_a = permute(v, q[23:0]);
        end
    endfunction

    //------------------------------------------------------------------------
    // second half, FD1089B (fd1089b_device::decode after the base table)
    //------------------------------------------------------------------------
    function [7:0] tail_b(input [7:0] v0, input [5:0] k, input opcode);
        reg [7:0] v;
        reg       x;
        reg       t6, t5, t4, t2, t1, t0;
        begin
            { t6, t5, t4, t2, t1, t0 } = k;
            v = v0;
            x = 1'b0;
            if (!opcode) begin
                if (!t6 && t2) x = ~x;
                if (t4)          x = ~x;
            end else begin
                if (t6 && t2)  x = ~x;
                if (t5)          x = ~x;
            end
            v = v ^ { 7'd0, x };

            if (t2) begin
                v = { v[7], v[6], v[5], v[4], v[1], v[0], v[3], v[2] };                      // bitswap<8>(v,7,6,5,4,1,0,3,2)
                if (t0 ^ t1) v = { v[7], v[6], v[5], v[4], v[0], v[1], v[3], v[2] };     // bitswap<8>(v,7,6,5,4,0,1,3,2)
            end else begin
                v = { v[7], v[6], v[5], v[4], v[3], v[2], v[0], v[1] };                      // bitswap<8>(v,7,6,5,4,3,2,0,1)
                if (t0 ^ t1) v = { v[7], v[6], v[5], v[4], v[1], v[0], v[2], v[3] };     // bitswap<8>(v,7,6,5,4,1,0,2,3)
            end
            tail_b = v;
        end
    endfunction

    //------------------------------------------------------------------------
    // stage 1: key rearrange + first half
    //   src = the 8 encrypted bits {din[15:10], din[6], din[3]}
    //------------------------------------------------------------------------
    wire [7:0] src   = { din[15:10], din[6], din[3] };
    wire [7:0] tbl_c = rearrange_key(key_d, op);
    wire [7:0] pre_c = decode_pre(src, tbl_c[7:3], tbl_c[0], op);
    wire       byp_c = (chip[1:0] == 2'd0) || (chip[1:0] == 2'd3) || (key_d == 8'h00);   // word returned unchanged

    // optional pipeline register after the base table
    wire [5:0]  s2_tbl;                 // {table[6:4], table[2:0]}: all the second half needs
    wire [7:0]  s2_pre;
    wire [15:0] s2_din;
    wire        s2_op, s2_byp, s2_b;

    generate
        if (STAGES == 2) begin : g_p2
            reg [5:0]  r_tbl;
            reg [7:0]  r_pre;
            reg [15:0] r_din;
            reg        r_op, r_byp, r_b;
            always @(posedge clk) begin
                r_tbl <= { tbl_c[6:4], tbl_c[2:0] };
                r_pre <= pre_c;
                r_din <= din;
                r_op  <= op;
                r_byp <= byp_c;
                r_b   <= chip[1];
            end
            assign s2_tbl = r_tbl;
            assign s2_pre = r_pre;
            assign s2_din = r_din;
            assign s2_op  = r_op;
            assign s2_byp = r_byp;
            assign s2_b   = r_b;
        end else begin : g_p1
            assign s2_tbl = { tbl_c[6:4], tbl_c[2:0] };
            assign s2_pre = pre_c;
            assign s2_din = din;
            assign s2_op  = op;
            assign s2_byp = byp_c;
            assign s2_b   = chip[1];
        end
    endgenerate

    //------------------------------------------------------------------------
    // stage 2: second half + merge, registered
    //------------------------------------------------------------------------
    wire [7:0]  dec_a = tail_a(s2_pre, s2_tbl, s2_op);
    wire [7:0]  dec_b = tail_b(s2_pre, s2_tbl, s2_op);
    wire [7:0]  dec   = s2_b ? dec_b : dec_a;
    // only bits 15..10, 6, 3 change: dec[7:2] -> [15:10], dec[1] -> [6], dec[0] -> [3]
    wire [15:0] word  = { dec[7:2], s2_din[9:7], dec[1], s2_din[5:4], dec[0], s2_din[2:0] };

    always @(posedge clk)
        dout <= s2_byp ? s2_din : word;

endmodule
