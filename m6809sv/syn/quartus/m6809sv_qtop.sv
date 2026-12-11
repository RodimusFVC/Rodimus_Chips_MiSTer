// Copyright (C) 2026 Rodimus
// Quartus 17 timing / size test for m6809sv: the CPU on 8 KB of M10K (mirrored over the 64 KB space), cen4 = clk / 4
// made inside, input pins registered, bus activity registered to output pins so nothing is optimised away.
// Revision macros: M6809SV_SEL=<n> selects MODEL (0 = "MC6809E" default, 1 = "MC6809", 2 = "KONAMI1");
// M6809SV_QTOP_MC6809IS builds the fleet's mc6809is (Qix copy, md5 1f4b7447) in the same top, as the size reference.
module m6809sv_qtop (
    input  logic       clk,             // core clock (m6809sv_qtop.sdc: 96 MHz)
    input  logic       reset_pin,
    input  logic       halt_pin,
    input  logic       irq_pin,
    input  logic       firq_pin,
    input  logic       nmi_pin,
    input  logic       mrdy_pin,
    input  logic       dma_pin,
    output logic [7:0] bus_sig,         // XOR of every bus address / data byte
    output logic [3:0] ctl_out          // BA, BS, LIC, AVMA
);
    logic       reset_n, halt_n, irq_n, firq_n, nmi_n, mrdy, dmabreq_n;
    logic [1:0] div;
    logic       cen4, fall_e, fall_q;
    always_ff @(posedge clk) begin
        reset_n <= ~reset_pin; halt_n <= ~halt_pin; irq_n <= ~irq_pin; firq_n <= ~firq_pin; nmi_n <= ~nmi_pin;
        mrdy <= ~mrdy_pin; dmabreq_n <= ~dma_pin;
        div  <= div + 2'd1;
        cen4 <= div == 2'd3;
    end

    logic [15:0] a;
    logic  [7:0] dout, din;
    logic        rw, ba, bs, lic, avma;

`ifdef M6809SV_QTOP_MC6809IS
    // mc6809is wants E / Q fall enables: four phases per E cycle from the same divider
    logic [1:0] ph;
    always_ff @(posedge clk) if (cen4) ph <= ph + 2'd1;
    assign fall_e = cen4 & (ph == 2'd3);
    assign fall_q = cen4 & (ph == 2'd2);
    logic busy;
    logic [111:0] regdata;
    mc6809is u_cpu (
        .CLK(clk), .fallE_en(fall_e), .fallQ_en(fall_q), .D(din), .DOut(dout), .ADDR(a), .RnW(rw), .BS(bs), .BA(ba),
        .nIRQ(irq_n), .nFIRQ(firq_n), .nNMI(nmi_n), .AVMA(avma), .BUSY(busy), .LIC(lic), .nHALT(halt_n),
        .nRESET(reset_n), .nDMABREQ(dmabreq_n), .RegData(regdata)
    );
`else
  `ifdef M6809SV_SEL
    localparam int SEL = `M6809SV_SEL;                  // 0 MC6809E, 1 MC6809, 2 KONAMI1
  `else
    localparam int SEL = 0;
  `endif
    localparam string MODEL = SEL == 1 ? "MC6809" : SEL == 2 ? "KONAMI1" : "MC6809E";
    logic e, q, busy, drive;
    // E models: E / Q levels from a quarter counter (Q high after the ph0 enable, E high after ph1)
    logic [1:0] ph;
    always_ff @(posedge clk) if (cen4) ph <= ph + 2'd1;
    wire q_lvl = (ph == 2'd1) || (ph == 2'd2), e_lvl = ph[1];
    m6809sv #(.MODEL(MODEL)) u_cpu (
        .clk(clk), .cen4(cen4), .e_in(e_lvl), .q_in(q_lvl), .reset_n(reset_n), .halt_n(halt_n), .nmi_n(nmi_n), .firq_n(firq_n), .irq_n(irq_n),
        .mrdy(mrdy), .dmabreq_n(dmabreq_n), .tsc(1'b0), .d(din), .a(a), .dout(dout), .rw(rw), .ba(ba), .bs(bs),
        .e(e), .q(q), .lic(lic), .avma(avma), .busy(busy), .drive(drive)
    );
    assign fall_e = 1'b0;
    assign fall_q = 1'b0;
`endif

    // 8 KB RAM, mirrored
    wire wr = ~rw;
    logic [7:0] ram [0:8191];
    always_ff @(posedge clk) begin
        if (wr) ram[a[12:0]] <= dout;
        din <= ram[a[12:0]];
    end

    always_ff @(posedge clk) begin
        bus_sig <= a[15:8] ^ a[7:0] ^ dout ^ din ^ {7'h00, wr};
        ctl_out <= {ba, bs, lic, avma};
    end
endmodule
