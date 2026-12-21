// nes_top - test-ROM harness board: t65sv + rp2a03 + rp2c0xsv + 2 KB RAM + 2 KB CIRAM + 8 KB WRAM + cart model.
// Test-only (verify/). The ROM is loaded at run time from +rom=<path> (iNES header parsed here; PRG / CHR placed, nothing else read).
// Cart models (phase 3, from MMC1.wiki / MMC3.wiki / CNROM.wiki): mapper 0 (NROM), 1 (MMC1B, SxROM), 3 (CNROM, AND bus conflicts),
// 4 (MMC3, IRQ clocked by filtered PPU A12 rises: low for 3 falling edges of M2; +mmc3alt=1 selects the alternate revision).
// The cart /IRQ is ANDed into the CPU's irq_n here (rp2a03 has no external IRQ pin: board-level work).
// Master clock: one `clk` = one master tick (21.477 MHz).  PPU dot = master/4 (inside the PPU), CPU = master/12 (mc counter here).
`default_nettype none
module nes_top #(
    parameter integer MODEL = 0,
    parameter integer PHASE = 0,
    parameter bit     PUT_INIT = 1'b0,     // rp2a03 get / put alignment at reset (DMA tests)
    parameter bit     FC_IRQ_EARLY = 1'b0, // rp2a03 APU frame IRQ one CPU clock earlier
    parameter bit     DMC_DMA_DOC = 1'b0,  // rp2a03 DMC DMA timing per DMA.wiki
    parameter integer WARMUP = 1,
    parameter integer EXEC_HIGH = 1,
    parameter integer MASK_DELAY = 1,
    parameter integer NMI_DELAY = 0
) (
    input  wire        clk,
    input  wire        rst,        // reset button: 2A03 reset + PPU /RST
    input  wire        por,        // power-on (PPU)
    output wire [8:0]  o_dot,
    output wire [8:0]  o_line,
    output wire        o_vbl,
    output wire        o_ce,       // CPU cycle end
    output wire        o_sync,
    output wire [15:0] o_a,
    output wire        o_rw,
    output wire [7:0]  o_d,
    output wire        o_unsupported,
    output wire        o_nmi_n,
    output wire        o_a12,
    output wire        o_irq_n
);
    // ---------------------------------------------------------------- ROM image
    reg [7:0] prg [0:262143] /*verilator public_flat_rw*/;
    reg [7:0] chr [0:131071] /*verilator public_flat_rw*/;
    reg [7:0] wram [0:8191]  /*verilator public_flat_rw*/;
    reg [7:0] ram [0:2047]   /*verilator public_flat_rw*/;
    reg [7:0] ciram [0:2047] /*verilator public_flat_rw*/;
    reg [17:0] prg_mask = 18'h3FFF;
    reg [7:0]  nprg_m1 = 8'd0;          // PRG 16 KB bank count - 1 (power of two counts)
    reg [7:0]  nchr_m1 = 8'd0;          // CHR 8 KB bank count - 1
    reg        chr_is_ram = 1'b1;
    reg        mir_v = 1'b0;
    reg [7:0]  mapper /*verilator public_flat_rw*/ = 8'd0;
    reg        unsupported = 1'b0;
    assign o_unsupported = unsupported;

    integer fd, fi, nprg, nchr, f6, f7, b, alt_i;
    reg mmc3_alt;
    initial begin if (!$value$plusargs("mmc3alt=%d", alt_i)) alt_i = 0; mmc3_alt = alt_i[0]; end
    reg [4095:0] rom_path;     // 512 chars (the cpu_interrupts_v2 5-branch_delays_irq path is > 128)
    initial begin
        for (fi = 0; fi < 262144; fi = fi + 1) prg[fi] = 8'hFF;
        for (fi = 0; fi < 131072; fi = fi + 1) chr[fi] = 8'h00;
        for (fi = 0; fi < 8192; fi = fi + 1) wram[fi] = 8'h00;
        for (fi = 0; fi < 2048; fi = fi + 1) begin ram[fi] = 8'h00; ciram[fi] = 8'h00; end
        if ($value$plusargs("rom=%s", rom_path)) begin
            fd = $fopen(rom_path, "rb");
            if (fd == 0) begin $display("nes_top: cannot open ROM"); unsupported = 1'b1; end
            else begin
                b = $fgetc(fd); b = $fgetc(fd); b = $fgetc(fd); b = $fgetc(fd);   // 'NES' 1A
                nprg = $fgetc(fd); nchr = $fgetc(fd); f6 = $fgetc(fd); f7 = $fgetc(fd);
                for (fi = 8; fi < 16; fi = fi + 1) b = $fgetc(fd);
                mapper = {f7[7:4], f6[7:4]};
                mir_v = f6[0];
                if (f6[2]) for (fi = 0; fi < 512; fi = fi + 1) b = $fgetc(fd);
                if (mapper != 8'd0 && mapper != 8'd1 && mapper != 8'd3 && mapper != 8'd4) unsupported = 1'b1;
                if (nprg > 16 || nchr > 16) unsupported = 1'b1;
                nprg_m1 = nprg - 1; nchr_m1 = (nchr == 0) ? 8'd0 : nchr - 1;
                for (fi = 0; fi < nprg * 16384; fi = fi + 1) if (fi < 262144) prg[fi] = $fgetc(fd);
                prg_mask = (nprg == 1) ? 18'h3FFF : (nprg == 2) ? 18'h7FFF : (nprg == 4) ? 18'hFFFF : (nprg == 8) ? 18'h1FFFF : 18'h3FFFF;
                chr_is_ram = (nchr == 0);
                for (fi = 0; fi < nchr * 8192; fi = fi + 1) if (fi < 131072) chr[fi] = $fgetc(fd);
                $fclose(fd);
            end
        end else begin $display("nes_top: no +rom="); unsupported = 1'b1; end
    end

    // ---------------------------------------------------------------- master divider
    // +mcinit=K (0..11): CPU divider value at reset release (CPU / PPU alignment, 12 values);
    // +m2shift=S (0..5): the PPU sees phi2 S master ticks earlier than the CPU's cycle end (the access executes S ticks
    //   earlier; read data is latched at the last m2-high tick, as the PPU's dout is defined)
    integer mcinit_i, m2shift_i;
    initial begin
        if (!$value$plusargs("mcinit=%d", mcinit_i)) mcinit_i = 4;   // alignment where every PPU timing test passes (REPORT.md)
        if (!$value$plusargs("m2shift=%d", m2shift_i)) m2shift_i = 0;
    end
    reg [3:0] mc = 4'd0;
    reg [3:0] rc = 4'd0;
    always @(posedge clk) begin
        if (rst) begin mc <= mcinit_i[3:0]; rc <= (rc == 4'd11) ? 4'd0 : rc + 4'd1; end
        else mc <= (mc == 4'd11) ? 4'd0 : mc + 4'd1;
    end
    wire ce_cpu = rst ? (rc == 4'd11) : (mc == 4'd11);
    wire [4:0] mcs5 = {1'b0, mc} + m2shift_i[4:0];
    wire [3:0] mcs = (mcs5 >= 5'd12) ? (mcs5[3:0] - 4'd12) : mcs5[3:0];
    wire m2     = !rst && (mcs >= 4'd6);
    assign o_ce = ce_cpu;

    // ---------------------------------------------------------------- CPU
    chip_pool_pkg::t65_i_t t65_i, t65_ic;
    chip_pool_pkg::t65_o_t t65_o;
    wire [15:0] ext_a;
    wire        ext_rw;
    wire  [7:0] ext_dout;
    reg   [7:0] ext_din;
    wire        nmi_n;
    wire        sync;
    wire [15:0] aux_a, aux_b;
    wire        oam_busy, oam_we;
    wire  [7:0] oam_d;
    rp2a03 #(.PUT_INIT(PUT_INIT), .FC_IRQ_EARLY(FC_IRQ_EARLY), .DMC_DMA_DOC(DMC_DMA_DOC)) u_2a03 (.clk(clk), .reset(rst), .ce(ce_cpu), .nmi_n(nmi_n), .t65_i(t65_i), .t65_o(t65_o),
        .ext_a(ext_a), .ext_rw(ext_rw), .ext_dout(ext_dout), .ext_din(ext_din), .aux_a(aux_a), .aux_b(aux_b),
        .oam_dma_busy(oam_busy), .oam_dma_we(oam_we), .oam_dma_d(oam_d));
    t65sv_t65 u_cpu (.clk(clk), .i(t65_ic), .o(t65_o), .sync(sync));
    // EXPERIMENT (+irqdly=N, default 0 = off): the CPU sees the combined /IRQ N CPU clocks late (localisation of cpu_interrupts_v2 4 / 5)
    integer irqdly_i;
    initial if (!$value$plusargs("irqdly=%d", irqdly_i)) irqdly_i = 0;
    reg [3:0] irq_sh = 4'hF;
    always @(posedge clk) if (ce_cpu) irq_sh <= {irq_sh[2:0], t65_i.irq_n & o_irq_n};
    always @* begin t65_ic = t65_i; t65_ic.irq_n = (irqdly_i == 0) ? (t65_i.irq_n & o_irq_n) : irq_sh[irqdly_i-1]; end
    assign o_sync = sync; assign o_a = ext_a; assign o_rw = ext_rw; assign o_d = ext_dout; assign o_nmi_n = nmi_n;

    // ---------------------------------------------------------------- PPU
    wire        cs = (ext_a[15:13] == 3'b001);
    wire  [7:0] ppu_dout;
    reg   [7:0] dout_q = 8'h00;
    always @(posedge clk) if (m2) dout_q <= ppu_dout;
    wire [13:0] va, vaddr;
    wire        ale, rd_n, wr_n, vd_oe;
    wire  [7:0] vd_o;
    reg   [7:0] vd_i;
    wire [5:0]  col; wire [2:0] emph; wire [8:0] dot, line;
    wire hblank, vblank, hsync, vsync, csync, pix_ce, in_picture;
    rp2c0xsv #(.MODEL(MODEL), .PHASE(PHASE), .WARMUP(WARMUP), .EXEC_HIGH(EXEC_HIGH), .MASK_DELAY(MASK_DELAY), .NMI_DELAY(NMI_DELAY)) u_ppu (
        .clk(clk), .ce_m(1'b1), .rst_n(~rst), .por(por),
        .cs(cs), .a(ext_a[2:0]), .rw(ext_rw), .m2(m2), .din(ext_dout), .dout(ppu_dout), .int_n(nmi_n),
        .va(va), .ale(ale), .rd_n(rd_n), .wr_n(wr_n), .vd_o(vd_o), .vd_i(vd_i), .vd_oe(vd_oe), .vaddr(vaddr),
        .col(col), .emph(emph), .dot(dot), .line(line), .hblank(hblank), .vblank(vblank), .hsync(hsync), .vsync(vsync),
        .csync(csync), .pix_ce(pix_ce), .in_picture(in_picture)
`ifdef VERILATOR
        , .dbg_v(), .dbg_t(), .dbg_x(), .dbg_w(), .dbg_vevt(), .dbg_reload(), .dbg_shift(), .dbg_oam_addr(), .dbg_oam_rd(),
        .dbg_oam_bus(), .dbg_soam_we(), .dbg_soam_wa(), .dbg_soam_wd(), .dbg_vbl(), .dbg_hit(), .dbg_ovf(), .dbg_found(),
        .dbg_spr0_cur(), .dbg_odd(), .dbg_ctrl(), .dbg_mask(), .dbg_rdbuf(), .dbg_cap(), .dbg_cap_kind(), .dbg_idx1(), .dbg_skip()
`endif
    );
    assign o_dot = dot; assign o_line = line; assign o_vbl = vblank; assign o_a12 = vaddr[12];


    // ---------------------------------------------------------------- mapper registers
    wire a12 = vaddr[12];
    // CNROM
    reg [7:0] cn_bank = 8'd0;
    // MMC1
    reg [4:0] m1_sr = 5'd0; reg [2:0] m1_n = 3'd0;
    reg [4:0] m1_ctl = 5'h0C, m1_chr0 = 5'd0, m1_chr1 = 5'd0, m1_prg = 5'd0;
    reg       prev_wr = 1'b0;                 // previous CPU cycle was a write (MMC1 ignores consecutive-cycle serial writes)
    // MMC3
    reg [2:0] m3_sel = 3'd0; reg m3_prgmode = 1'b0, m3_chrinv = 1'b0;
    reg [7:0] m3_r0 = 8'd0, m3_r1 = 8'd2, m3_r2 = 8'd4, m3_r3 = 8'd5, m3_r4 = 8'd6, m3_r5 = 8'd7, m3_r6 = 8'd0, m3_r7 = 8'd1;
    reg       m3_mir = 1'b0;                  // 0: ciram A10 = PPU A10, 1: PPU A11
    reg [7:0] m3_ramp = 8'h80;
    reg [7:0] m3_latch = 8'd0, m3_cnt = 8'd0; reg m3_reload = 1'b0, m3_en = 1'b0, m3_pend = 1'b0;
    reg       a12_prev = 1'b0, m2_prev = 1'b0; reg [1:0] a12_low = 2'd0;
    assign o_irq_n = ~m3_pend;

    // PRG address
    reg [17:0] prg_addr;
    wire [7:0] n8m1 = {nprg_m1[6:0], 1'b1};
    reg  [7:0] b8;
    always @* begin
        prg_addr = {3'b000, ext_a[14:0]} & prg_mask;
        b8 = 8'd0;
        case (mapper)
            8'd1: begin
                case (m1_ctl[3:2])
                    2'd0, 2'd1: prg_addr = {({4'b0, m1_prg[3:1], ext_a[14]} & nprg_m1[3:0]), ext_a[13:0]};
                    2'd2:       prg_addr = {(ext_a[14] ? ({4'b0, m1_prg[3:0]} & nprg_m1[3:0]) : 8'd0), ext_a[13:0]};
                    default:    prg_addr = {(ext_a[14] ? nprg_m1[3:0] : ({4'b0, m1_prg[3:0]} & nprg_m1[3:0])), ext_a[13:0]};
                endcase
            end
            8'd4: begin
                case (ext_a[14:13])
                    2'd0: b8 = m3_prgmode ? (n8m1 - 8'd1) : m3_r6;
                    2'd1: b8 = m3_r7;
                    2'd2: b8 = m3_prgmode ? m3_r6 : (n8m1 - 8'd1);
                    default: b8 = n8m1;
                endcase
                prg_addr = {(b8 & n8m1), ext_a[12:0]};
            end
            default: ;
        endcase
    end
    // PRG-RAM enable / write enable
    wire [4:0] m1_chrsel = m1_ctl[4] ? (a12 ? m1_chr1 : m1_chr0) : m1_chr0;
    wire wram_en    = (mapper == 8'd1) ? !(m1_prg[4] || m1_chrsel[4]) : (mapper == 8'd4) ? m3_ramp[7] : 1'b1;
    wire wram_we_ok = (mapper == 8'd4) ? (m3_ramp[7] && !m3_ramp[6]) : wram_en;

    // CHR address (PPU side), 17 bits
    reg [16:0] chr_addr;
    reg [7:0]  cb;
    wire [7:0] n1m1 = {nchr_m1[4:0], 3'b111};
    wire       cinv_a = a12 ^ m3_chrinv;
    always @* begin
        chr_addr = {4'b0, vaddr[12:0]}; cb = 8'd0;
        case (mapper)
            8'd3: chr_addr = {(cn_bank[3:0] & nchr_m1[3:0]), vaddr[12:0]};
            8'd1: begin
                cb = {3'b0, m1_ctl[4] ? (a12 ? m1_chr1 : m1_chr0) : {m1_chr0[4:1], a12}};
                chr_addr = {({3'b0, cb[4:0]} & (chr_is_ram ? 8'd1 : {nchr_m1[6:0], 1'b1})), vaddr[11:0]};
            end
            8'd4: begin
                if (!cinv_a) cb = vaddr[11] ? {m3_r1[7:1], vaddr[10]} : {m3_r0[7:1], vaddr[10]};
                else case (vaddr[11:10])
                    2'd0: cb = m3_r2; 2'd1: cb = m3_r3; 2'd2: cb = m3_r4; default: cb = m3_r5;
                endcase
                chr_addr = {(cb & (chr_is_ram ? 8'd7 : n1m1)), vaddr[9:0]};
            end
            default: ;
        endcase
    end

    // CPU writes to the mapper registers, MMC3 IRQ counter
    wire cpu_wr = ce_cpu && !rst && !ext_rw;
    wire [7:0] wd_cn = ext_dout & prg[prg_addr];          // CNROM: AND-type bus conflict
    always @(posedge clk) begin
        if (rst) begin
            prev_wr <= 1'b0;
        end
        if (ce_cpu && !rst) prev_wr <= !ext_rw;
        if (cpu_wr && ext_a[15]) begin
            case (mapper)
                8'd3: cn_bank <= wd_cn;
                8'd1: begin
                    if (ext_dout[7]) begin m1_sr <= 5'd0; m1_n <= 3'd0; m1_ctl <= m1_ctl | 5'h0C; end
                    else if (!prev_wr) begin
                        if (m1_n == 3'd4) begin
                            case (ext_a[14:13])
                                2'd0: m1_ctl  <= {ext_dout[0], m1_sr[4:1]};
                                2'd1: m1_chr0 <= {ext_dout[0], m1_sr[4:1]};
                                2'd2: m1_chr1 <= {ext_dout[0], m1_sr[4:1]};
                                default: m1_prg <= {ext_dout[0], m1_sr[4:1]};
                            endcase
                            m1_sr <= 5'd0; m1_n <= 3'd0;
                        end else begin m1_sr <= {ext_dout[0], m1_sr[4:1]}; m1_n <= m1_n + 3'd1; end
                    end
                end
                8'd4: case ({ext_a[14:13], ext_a[0]})
                    3'b000: begin m3_sel <= ext_dout[2:0]; m3_prgmode <= ext_dout[6]; m3_chrinv <= ext_dout[7]; end
                    3'b001: case (m3_sel)
                        3'd0: m3_r0 <= ext_dout & 8'hFE; 3'd1: m3_r1 <= ext_dout & 8'hFE;
                        3'd2: m3_r2 <= ext_dout; 3'd3: m3_r3 <= ext_dout; 3'd4: m3_r4 <= ext_dout; 3'd5: m3_r5 <= ext_dout;
                        3'd6: m3_r6 <= ext_dout & 8'h3F; default: m3_r7 <= ext_dout & 8'h3F;
                    endcase
                    3'b010: m3_mir <= ext_dout[0];
                    3'b011: m3_ramp <= ext_dout;
                    3'b100: m3_latch <= ext_dout;
                    3'b101: begin m3_cnt <= 8'd0; m3_reload <= 1'b1; end
                    3'b110: begin m3_en <= 1'b0; m3_pend <= 1'b0; end
                    default: m3_en <= 1'b1;
                endcase
                default: ;
            endcase
        end
        // MMC3 filtered A12 (3 falling edges of M2 with A12 low), counter clock on the rise
        a12_prev <= a12; m2_prev <= m2;
        if (mapper == 8'd4) begin
            if (a12) a12_low <= 2'd0;
            else if (m2_prev && !m2 && a12_low != 2'd3) a12_low <= a12_low + 2'd1;
            if (a12 && !a12_prev && a12_low == 2'd3) begin
                if (m3_cnt == 8'd0 || m3_reload) begin
                    m3_cnt <= m3_latch;
                    if (m3_latch == 8'd0 && m3_en && (!mmc3_alt || m3_reload)) m3_pend <= 1'b1;
                end else begin
                    m3_cnt <= m3_cnt - 8'd1;
                    if (m3_cnt == 8'd1 && m3_en) m3_pend <= 1'b1;
                end
                m3_reload <= 1'b0;
            end
        end
    end

    // MMC1_A12 evidence: dots at which the PRG-RAM enable (a function of live PPU A12 in 4 KB CHR mode) changes; +mmc1dbg=N prints N changes
    integer dbgn, dbgc = 0; reg wen_prev = 1'b1;
    initial if (!$value$plusargs("mmc1dbg=%d", dbgn)) dbgn = 0;
    always @(posedge clk) begin
        wen_prev <= wram_en;
        if (mapper == 8'd1 && wram_en != wen_prev && dbgc < dbgn) begin dbgc <= dbgc + 1; $display("wram_en=%0d at line %0d dot %0d", wram_en, o_line, o_dot); end
    end

    // ---------------------------------------------------------------- CPU bus decode
    reg [7:0] bus_last = 8'h00;         // last value on the CPU data bus (open bus for unmapped reads)
    always @* begin
        ext_din = bus_last;
        if (cs)                                 ext_din = (m2shift_i == 0) ? ppu_dout : dout_q;
        else if (ext_a[15:13] == 3'b000)        ext_din = ram[ext_a[10:0]];
        else if (ext_a[15:13] == 3'b011)        ext_din = wram_en ? wram[ext_a[12:0]] : bus_last;
        else if (ext_a[15])                     ext_din = prg[prg_addr];
        else if (ext_a == 16'h4016 || ext_a == 16'h4017) ext_din = {bus_last[7:5], 5'b00000};
    end
    always @(posedge clk) if (ce_cpu && !rst) begin
        bus_last <= (ext_rw) ? ext_din : ext_dout;
        if (!ext_rw) begin
            if (ext_a[15:13] == 3'b000) ram[ext_a[10:0]] <= ext_dout;
            if (ext_a[15:13] == 3'b011 && wram_we_ok) wram[ext_a[12:0]] <= ext_dout;
        end
    end

    // ---------------------------------------------------------------- PPU bus: CHR + CIRAM
    wire ci_a10 = (mapper == 8'd1) ? (m1_ctl[1] ? (m1_ctl[0] ? vaddr[11] : vaddr[10]) : m1_ctl[0]) :
                  (mapper == 8'd4) ? (m3_mir ? vaddr[11] : vaddr[10]) : (mir_v ? vaddr[10] : vaddr[11]);
    always @* begin
        if (!vaddr[13]) vd_i = chr[chr_addr];
        else            vd_i = ciram[{ci_a10, vaddr[9:0]}];
    end
    reg wr_prev = 1'b1;
    always @(negedge clk) begin
        wr_prev <= wr_n;
        if (!wr_n && wr_prev) begin
            if (!vaddr[13]) begin if (chr_is_ram) chr[chr_addr] <= vd_o; end
            else ciram[{ci_a10, vaddr[9:0]}] <= vd_o;
        end
    end
    // unused
    wire _unused = &{1'b0, col, emph, hblank, hsync, vsync, csync, pix_ce, in_picture, va, ale, rd_n, vd_oe, aux_a, aux_b, oam_busy, oam_we, oam_d, 1'b0};
endmodule
