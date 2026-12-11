// tb_top.sv — bench wrapper only (not part of the chip): one slapstic per board configuration of tb_slapstic.cpp,
// each with its own pins. Exports the internal state / loaded bank for the per-clock compare.
module tb_top #(
    parameter integer N = 24
) (
    input  wire          clk,
    input  wire [N-1:0]  rst,
    input  wire [N-1:0]  access,
    input  wire [N-1:0]  cs,
    input  wire [N*14-1:0] a,
    output wire [N*2-1:0]  bank,
    output wire [N*4-1:0]  st,
    output wire [N*2-1:0]  ld,
    output wire [N*8-1:0]  chipno
);
    // must match CFGS[] in tb_slapstic.cpp (checked at start-up through chipno)
    function integer chip_of;
        input integer i;
        begin
            case (i)
                0: chip_of = 101;                                                    // tetris
                1: chip_of = 103; 2: chip_of = 105; 3: chip_of = 107;                // atarisy1
                4: chip_of = 108; 5: chip_of = 109; 6: chip_of = 110;
                7: chip_of = 104; 8: chip_of = 106; 9: chip_of = 107; 10: chip_of = 118; // gauntlet
                11: chip_of = 111; 12: chip_of = 112; 13: chip_of = 113; 14: chip_of = 114; // atarig1
                15: chip_of = 116;                                                   // hydra (atarig1)
                16: chip_of = 116;                                                   // cyberbal
                17: chip_of = 115; 18: chip_of = 117;                                // no MAME user
                19: chip_of = 105; 20: chip_of = 107; 21: chip_of = 108;             // System 2, header range
                22: chip_of = 109; 23: chip_of = 110;
                default: chip_of = 0;
            endcase
        end
    endfunction

    genvar i;
    generate
        for (i = 0; i < N; i = i + 1) begin : g
            localparam integer C = chip_of(i);
            localparam integer CI = C - 100;
            localparam [7:0]   CN = CI[7:0];
            slapstic #(.CHIP(C)) u (
                .clk(clk), .rst(rst[i]), .access(access[i]), .cs(cs[i]), .a(a[i*14 +: 14]), .bank(bank[i*2 +: 2])
            );
            assign st[i*4 +: 4]     = u.st;
            assign ld[i*2 +: 2]     = u.loaded;
            assign chipno[i*8 +: 8] = CN;
        end
    endgenerate
endmodule
