//============================================================================
//  tb_top.sv — standalone Verilator top level for the HMCS40/ALPHA-8201
//  boot smoke test. Self-contained: does not touch ../tb_top.sv (the
//  video-debugging harness's testbench, in active use elsewhere).
//
//  Instantiates:
//    - alpha8201 (rtl/rodimus/hmcs40/alpha8201.sv), which itself instantiates
//      hmcs40 + hmcs40_decoder.
//    - a small behavioural ROM model matching champbas_rom.sv's mcu_rom
//      instance (dpram_dc, 13-bit byte address, 1-cycle registered read —
//      see verilator/dpram_dc.v in the parent harness for the reference
//      timing model this reproduces; NOT instantiated from here, this is
//      an independent from-scratch model so this directory has zero
//      dependency on files outside it).
//
//  Loads the REAL alpha-8201_44801a75_2f25.bin (extracted from the
//  staged exctsccr.zip, CRC32 b77931ac verified against champbas.cpp's
//  ROM_LOAD line — see Rodimus_Chips_MiSTer/Claude/hmcs40/hmcs40_design_history_2026.md) via $readmemh from
//  rom/alpha8201_mcu.hex.
//============================================================================

module tb_top (
    input  wire        clk,
    input  wire        reset,

    input  wire        mcu_start,
    input  wire        bus_dir,

    input  wire [9:0]  ext_addr,
    input  wire [7:0]  ext_din,
    input  wire        ext_we,
    output wire [7:0]  ext_dout,

    output wire [10:0] dbg_pc,
    output wire [9:0]  dbg_op,
    output wire        dbg_illegal,
    output wire [9:0]  dbg_mcu_ram_addr,
    output wire        dbg_mcu_rd_en,
    output wire        dbg_mcu_wr_en
);

    wire [12:0] mcu_addr;
    wire [7:0]  mcu_data;

    // Behavioural stand-in for champbas_rom.sv's mcu_rom (dpram_dc):
    // 8192 x 8-bit, 1-cycle registered read on `clk`, loaded once at
    // elaboration. Real hardware loads this via ioctl_download at MRA
    // index 6 (champbas_rom.sv:150-160, not touched by this task).
    // Firmware selectable via +mcurom=<file>; default unchanged (8201, as used
    // by talbot/champbasj/exctsccrb). exctsccr and clones need the 8302
    // (rom/alpha8302_mcu.hex, CRC edabac6c) — champbas.cpp:1409.
    reg [7:0] rom [0:8191];
    string    rom_file;
    initial begin
        if (!$value$plusargs("mcurom=%s", rom_file))
            rom_file = "rom/alpha8201_mcu.hex";
        $readmemh(rom_file, rom);
        $display("[tb] MCU ROM = %s  rom[0..3] = %02x %02x %02x %02x", rom_file, rom[0], rom[1], rom[2], rom[3]);
    end

    reg [7:0] mcu_data_r;
    always @(posedge clk) mcu_data_r <= rom[mcu_addr];
    assign mcu_data = mcu_data_r;

    alpha8201 u_wrap (
        .clk(clk),
        .reset(reset),

        .mcu_start(mcu_start),
        .bus_dir(bus_dir),

        .ext_addr(ext_addr),
        .ext_din(ext_din),
        .ext_dout(ext_dout),
        .ext_we(ext_we),

        .mcu_addr(mcu_addr),
        .mcu_data(mcu_data),

        .dbg_pc(dbg_pc),
        .dbg_op(dbg_op),
        .dbg_illegal(dbg_illegal),
        .dbg_mcu_ram_addr(dbg_mcu_ram_addr),
        .dbg_mcu_rd_en(dbg_mcu_rd_en),
        .dbg_mcu_wr_en(dbg_mcu_wr_en)
    );

endmodule
