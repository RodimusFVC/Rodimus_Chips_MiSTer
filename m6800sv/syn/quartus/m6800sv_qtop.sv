// Copyright (C) 2026 Rodimus
// Quartus 17 timing / size test for m6800sv: the CPU on 8 KB of M10K (mirrored over the 64 KB space), cen4 = clk / 4
// made inside, input pins registered, bus activity registered to output pins so nothing is optimised away.
// Revision macros: M6800SV_SEL=<n> selects MODEL (0 = "MC6802" default, 1 = "MC6800", 2 = "MC6808", 3 = "MC6801",
// 4 = "MC6803", 5 = "HD6301V1", 6 = "HD63701V0"; 6801 / 6301 families: ports from / to pins, the on-chip ROM read from the
// test RAM's top 2 KB / 4 KB); M6800SV_QTOP_JT680X builds jotego's
// jt680x (6802 microcode, Rodimus_Chips_MiSTer/jt680x_6802) in the same top instead, as the size reference.
module m6800sv_qtop (
    input  logic       clk,             // core clock (m6800sv_qtop.sdc: 96 MHz)
    input  logic       reset_pin,
    input  logic       halt_pin,
    input  logic       irq_pin,
    input  logic       nmi_pin,
    input  logic       mr_pin,
    input  logic [7:0] port_pin,        // 6801 family: every port's input bits (P20-P22 also give the mode)
    output logic [7:0] bus_sig,         // XOR of every bus address / data byte
    output logic       ba_out
);
    logic       reset_n, halt_n, irq_n, nmi_n, mr;
    logic [7:0] pin_q;
    logic [1:0] div;
    logic       cen4;
    always_ff @(posedge clk) begin
        reset_n <= ~reset_pin; halt_n <= ~halt_pin; irq_n <= ~irq_pin; nmi_n <= ~nmi_pin; mr <= ~mr_pin;
        pin_q <= port_pin;
        div  <= div + 2'd1;
        cen4 <= div == 2'd3;
    end

    logic [15:0] a;
    logic  [7:0] dout, din;
    logic        wr, ba;
    logic [13:0] rom_a;
    logic  [7:0] rom_d, port_sig;

`ifdef M6800SV_QTOP_JT680X
    jt680x u_cpu (
        .rst(~reset_n), .clk(clk), .cen(cen4), .wr(wr), .addr(a), .din(din), .dout(dout), .ext_halt(~halt_n),
        .ba(ba), .irq(~irq_n), .nmi(~nmi_n), .irq_icf(1'b0), .irq_ocf(1'b0), .irq_tof(1'b0), .irq_sci(1'b0),
        .irq_cmf(1'b0), .irq2(1'b0)
    );
    wire vma = 1'b1;
    assign rom_a = 14'h0000; assign port_sig = 8'h00;
    localparam int SEL = 0;
`else
  `ifdef M6800SV_SEL
    localparam int SEL = `M6800SV_SEL;                  // 0 MC6802, 1 MC6800, 2 MC6808
  `else
    localparam int SEL = 0;
  `endif
    localparam string MODEL = SEL == 1 ? "MC6800" : SEL == 2 ? "MC6808" : SEL == 3 ? "MC6801" : SEL == 4 ? "MC6803" :
                              SEL == 5 ? "HD6301V1" : SEL == 6 ? "HD63701V0" : "MC6802";
    logic rw, vma, e, q, x_cs, os3_n;
    logic [7:0] p1_out, p1_ddr, p3_out, p3_ddr, p4_out, p4_ddr;
    logic [4:0] p2_out, p2_ddr;
    logic [2:0] mode;
    m6800sv #(.MODEL(MODEL)) u_cpu (
        .clk(clk), .cen4(cen4), .reset_n(reset_n), .halt_n(halt_n), .mr(mr), .re(1'b1), .irq_n(irq_n),
        .nmi_n(nmi_n), .d(din), .a(a), .dout(dout), .rw(rw), .vma(vma), .ba(ba), .e(e), .q(q), .x_cs(x_cs),
        .rom_a(rom_a), .rom_d(rom_d), .p1_in(pin_q), .p2_in(pin_q[4:0]), .p3_in(pin_q), .p4_in(pin_q), .is3_n(pin_q[7]),
        .p1_out(p1_out), .p1_ddr(p1_ddr), .p2_out(p2_out), .p2_ddr(p2_ddr), .p3_out(p3_out), .p3_ddr(p3_ddr),
        .p4_out(p4_out), .p4_ddr(p4_ddr), .os3_n(os3_n), .mode(mode)
    );
    assign wr = ~rw & x_cs;
    always_ff @(posedge clk)
        port_sig <= p1_out ^ p1_ddr ^ p3_out ^ p3_ddr ^ p4_out ^ p4_ddr ^ {p2_out, 3'b000} ^ {p2_ddr, os3_n, mode[1:0]};
`endif

    // 8 KB RAM, mirrored
    logic [7:0] ram [0:8191];
    always_ff @(posedge clk) begin
        if (wr && vma) ram[a[12:0]] <= dout;
        din <= ram[a[12:0]];
        rom_d <= ram[(SEL >= 5) ? {1'b1, rom_a[11:0]} : {2'b11, rom_a[10:0]}];   // on-chip ROM image (2 K / 4 K)
    end

    always_ff @(posedge clk) begin
        bus_sig <= a[15:8] ^ a[7:0] ^ dout ^ din ^ {7'h00, wr} ^ port_sig;
        ba_out  <= ba;
    end
endmodule
