// Sega 315-5195 memory mapper: decodes the 68000 address space into eight programmable regions, holds the 68000
// interrupt and reset requests, the sound-CPU mailbox (pbf) and a one-word bus transfer engine.
// Based on MAME 315_5195.cpp (Aaron Giles, BSD-3-Clause)
//
// Registers (8 bits, offset = A5:A1 of an access that no region maps, or the MCU port address; only D7-D0 connect):
//   00 / 01  data latch high / low (read back; written by the CPU or by a transfer read)
//   02       bits 1-0 = 11: 68000 held in reset (cpu_rst); reads 00 while 11, else 0F
//   03       write: byte for the sound CPU (snd_dout), raises pbf. read: byte from the sound CPU, clears mcu_int
//   04       write: 68000 interrupt, level = ~D2-D0, held until the 68000 acknowledges that level (D2-D0 = 7: no change)
//   05       write 01: transfer write {00, 01} to the word at {0A, 0B, 0C} << 1; write 02: transfer read of the word at
//            {07, 08, 09} << 1 into 00 / 01 (the address bit above A23 is dropped)
//   07-0C    transfer addresses
//   10 + 2n  region n size (bits 1-0: 0 = 64 KB, 1 = 128 KB, 2 = 512 KB, 3 = 2 MB)
//   11 + 2n  region n base A23-A16 (the bits inside the size are ignored)
//   reads of any other offset return the open-bus byte (obus) on the 16-bit ports, FF on the MCU port.
// MCU mode (K20 in the die trace by Furrtek / Sean Gonsalves, 2022): the first MCU port write sets it until rst; from
// then on only the MCU writes the registers: CPU register writes are acknowledged and ignored (reads still work).
// goldnaxe relies on it: its i8751 moves the sprite region every 256 frames while the 68000 is still copying sprites
// through the old base, and those stale writes land in the register space (a mapper that takes them needs the 68000
// frozen while the MCU works).
//
// Decode: region n covers the addresses whose bits above its size equal its base. Of the regions that cover an address,
// the lowest-numbered one the board claims (claim[n], computed by the board from dec_a / dec_rw / rsize) wins; reads and
// writes are claimed separately, so a region can be transparent for one direction. An access no region wins goes to
// the registers above. The board routes a won access by acc_rgn and the offset into the region.
//
// Ports and timing (all synchronous to clk):
//   cpu_req / mcu_req are levels, held with their fields until the one-clock ack, and dropped in the clock after it.
//   A CPU access the board claims passes straight through in the same clock: acc_req = cpu_req, cpu_ack = acc_ack,
//   cpu_dout = acc_din (no added latency). Register accesses, MCU accesses and transfers run on the internal engine:
//   the op happens in the first clock, the ack comes one clock after the last step. While the engine is busy, acc_*
//   carries its transfer (acc_dma = 1) and a CPU request waits. The CPU has priority over the MCU when both wait.
//   acc_req is a level until the board's one-clock acc_ack (read data on acc_din in that clock); the board serves
//   every acc_req exactly once.
//   A CPU read of the registers returns {FF, byte} (FF00 when only the upper byte is strobed: the registers are not
//   touched then; writes with LDS low do nothing).
//   Several events in one clock act in this order: snd_rd and iack first, then the engine's register op, then snd_wr
//   (so a set in the same clock as a clear wins). A transfer's own steps come in later clocks, so a snd_wr in the clock
//   of the register 05 write that starts it acts before the transfer.
//   rst is the device reset: registers, latches, pbf and mcu_int to 0. It does not clear a held interrupt (ipl): that
//   is the state of the 68000's interrupt input, which survives a reset; power-up clears it.

module sega_315_5195 (
    input  logic        clk,
    input  logic        rst,

    // 68000 accesses (from the board's bus logic)
    input  logic        cpu_req,
    input  logic [23:1] cpu_a,
    input  logic        cpu_rw,         // 1 = read
    input  logic  [1:0] cpu_be,         // {UDS, LDS}
    input  logic [15:0] cpu_din,
    output logic        cpu_ack,
    output logic [15:0] cpu_dout,

    // MCU register port (8-bit space, offset 00-1F)
    input  logic        mcu_req,
    input  logic  [4:0] mcu_a,
    input  logic        mcu_rw,
    input  logic  [7:0] mcu_din,
    output logic        mcu_ack,
    output logic  [7:0] mcu_dout,

    // decode: the board answers claim combinationally
    output logic [23:1] dec_a,
    output logic        dec_rw,
    output logic [15:0] rsize,          // region n size code at [2n+1:2n]
    input  logic  [7:0] claim,

    // region accesses for the board
    output logic        acc_req,
    output logic        acc_dma,
    output logic  [2:0] acc_rgn,
    output logic [23:1] acc_a,
    output logic [20:1] acc_off,        // acc_a inside the region (the bits below its size)
    output logic  [1:0] acc_size,
    output logic        acc_rw,
    output logic  [1:0] acc_be,
    output logic [15:0] acc_dout,
    input  logic        acc_ack,
    input  logic [15:0] acc_din,
    input  logic  [7:0] obus,           // open-bus byte (D7-D0 of the open-bus word) for reads of unused offsets

    // sound CPU mailbox
    input  logic        snd_rd,         // one-clock strobe: sound CPU reads snd_dout, clears pbf
    input  logic        snd_wr,         // one-clock strobe: sound CPU writes snd_din, raises mcu_int
    input  logic  [7:0] snd_din,
    output logic  [7:0] snd_dout,
    output logic        pbf,
    output logic        mcu_int,

    // 68000 control
    output logic  [2:0] ipl,            // held interrupt level, 0 = none
    output logic        irq_set,        // one clock after a register 04 write that set a level
    input  logic        iack,           // one-clock strobe: the 68000 acknowledges level iack_lvl
    input  logic  [2:0] iack_lvl,
    output logic        cpu_rst
);

localparam logic [1:0] S_IDLE = 2'd0, S_DMA = 2'd1, S_ACK = 2'd2;

logic  [1:0] st;
logic        own_mcu;               // the engine works for the MCU port (else the CPU port)
logic        mcu_mode = 1'b0;       // set by the first MCU port write, cleared by rst (header)
logic        op_cpu;                // the op is a CPU register access
logic [15:0] cpu_q;
logic  [7:0] mcu_q;
logic        dma_rw;                // 1 = transfer read
logic [23:1] dma_a;

logic  [7:0] r0, r1;
logic  [1:0] r2;
logic  [6:0] r7, ra;                // bit 7 would be A24: dropped
logic  [7:0] r8, r9, rb, rc;
logic [15:0] rsz;                   // region n size code at [2n+1:2n]
logic [63:0] rbase;                 // region n base at [8n+7:8n]
logic  [7:0] to_snd, from_snd;
logic        pbf_q, mcu_int_q;
logic        irq_q = 1'b0;          // power-up clear; rst leaves it
logic  [2:0] irq_lvl = 3'd0;
logic        irq_set_q;

// ---------------------------------------------------------------- decode
logic  [7:0] hit;
logic  [7:0] win;
logic        sel_ok;
logic  [2:0] sel;

// base bits that lie inside a region of size code s (not compared)
function automatic logic [7:0] mask_hi(input logic [1:0] s);
    case (s)
        2'd0:    mask_hi = 8'h00;
        2'd1:    mask_hi = 8'h01;
        2'd2:    mask_hi = 8'h07;
        default: mask_hi = 8'h1F;
    endcase
endfunction

assign dec_a  = (st == S_DMA) ? dma_a  : cpu_a;
assign dec_rw = (st == S_DMA) ? dma_rw : cpu_rw;

always_comb
    for (int n = 0; n < 8; n++)
        hit[n] = ((dec_a[23:16] ^ rbase[8*n +: 8]) & ~mask_hi(rsz[2*n +: 2])) == 8'h00;

assign win    = hit & claim;
assign sel_ok = |win;

always_comb begin
    if      (win[0]) sel = 3'd0;
    else if (win[1]) sel = 3'd1;
    else if (win[2]) sel = 3'd2;
    else if (win[3]) sel = 3'd3;
    else if (win[4]) sel = 3'd4;
    else if (win[5]) sel = 3'd5;
    else if (win[6]) sel = 3'd6;
    else             sel = 3'd7;
end

assign rsize = rsz;

// ---------------------------------------------------------------- region access to the board
logic        pass;                  // CPU access passing straight through
logic        dma_rgn;               // engine transfer to a region
logic  [1:0] sz_sel;

assign pass    = (st == S_IDLE) && cpu_req && sel_ok;
assign dma_rgn = (st == S_DMA) && sel_ok;
assign sz_sel  = rsz[{sel, 1'b0} +: 2];

assign acc_req  = pass || dma_rgn;
assign acc_dma  = (st == S_DMA);
assign acc_rgn  = sel;
assign acc_a    = dec_a;
assign acc_size = sz_sel;
assign acc_rw   = dec_rw;
assign acc_be   = (st == S_DMA) ? 2'b11 : cpu_be;
assign acc_dout = (st == S_DMA) ? {r0, r1} : cpu_din;

always_comb begin
    case (sz_sel)
        2'd0:    acc_off = {5'd0, dec_a[15:1]};
        2'd1:    acc_off = {4'd0, dec_a[16:1]};
        2'd2:    acc_off = {2'd0, dec_a[18:1]};
        default: acc_off = dec_a[20:1];
    endcase
end

// ---------------------------------------------------------------- register op (one clock, on the engine)
logic        op_go;                 // a register op happens in this clock
logic        op_unit;               // the 8-bit register lane is strobed
logic        op_p16;                // 16-bit port (open-bus byte for unused offsets) or the MCU port (FF)
logic        op_we;
logic  [4:0] op_off;
logic  [7:0] op_wd;
logic  [7:0] op_rd;
logic        op_dma;                // the op is a write of 01 / 02 to register 05

always_comb begin
    op_go   = 1'b0;
    op_unit = 1'b1;
    op_p16  = 1'b1;
    op_we   = 1'b0;
    op_off  = 5'd0;
    op_wd   = 8'h00;
    op_cpu  = 1'b0;
    if (st == S_IDLE && cpu_req && !sel_ok) begin
        op_go   = 1'b1;
        op_cpu  = 1'b1;
        op_unit = cpu_be[0];
        op_we   = !cpu_rw;
        op_off  = cpu_a[5:1];
        op_wd   = cpu_din[7:0];
    end else if (st == S_IDLE && !cpu_req && mcu_req) begin
        op_go   = 1'b1;
        op_p16  = 1'b0;
        op_we   = !mcu_rw;
        op_off  = mcu_a;
        op_wd   = mcu_din;
    end else if (st == S_DMA && !sel_ok) begin
        op_go   = 1'b1;
        op_we   = !dma_rw;
        op_off  = dma_a[5:1];
        op_wd   = r1;
    end
end

always_comb begin
    case (op_off)
        5'h00:   op_rd = r0;
        5'h01:   op_rd = r1;
        5'h02:   op_rd = (r2 == 2'b11) ? 8'h00 : 8'h0F;
        5'h03:   op_rd = from_snd;
        default: op_rd = op_p16 ? obus : 8'hFF;
    endcase
end

logic        op_wr, op_rdx;
assign op_wr  = op_go && op_unit && op_we && !(op_cpu && mcu_mode);   // MCU mode: CPU writes ignored
assign op_dma = op_wr && (op_off == 5'h05) && (op_wd == 8'h01 || op_wd == 8'h02);
assign op_rdx = op_go && op_unit && !op_we;

// ---------------------------------------------------------------- state
always_ff @(posedge clk) begin
    irq_set_q <= 1'b0;

    // interrupt: acknowledge first, then a register 04 write
    if (iack && irq_q && iack_lvl == irq_lvl)
        irq_q <= 1'b0;
    if (!rst && op_wr && op_off == 5'h04 && op_wd[2:0] != 3'b111) begin
        irq_q     <= 1'b1;
        irq_lvl   <= ~op_wd[2:0];
        irq_set_q <= 1'b1;
    end

    if (rst)                                        mcu_mode <= 1'b0;
    else if (op_go && !op_cpu && !op_p16 && op_we)  mcu_mode <= 1'b1;   // MCU port write

    if (rst) begin
        st        <= S_IDLE;
        own_mcu   <= 1'b0;
        cpu_q     <= 16'h0000;
        mcu_q     <= 8'h00;
        dma_rw    <= 1'b0;
        dma_a     <= 23'd0;
        r0        <= 8'h00;
        r1        <= 8'h00;
        r2        <= 2'b00;
        r7        <= 7'h00;
        r8        <= 8'h00;
        r9        <= 8'h00;
        ra        <= 7'h00;
        rb        <= 8'h00;
        rc        <= 8'h00;
        rsz       <= 16'h0000;
        rbase     <= 64'h0;
        to_snd    <= 8'h00;
        from_snd  <= 8'h00;
        pbf_q     <= 1'b0;
        mcu_int_q <= 1'b0;
    end else begin
        // sound side: snd_rd before the op, snd_wr after it
        if (snd_rd) pbf_q <= 1'b0;
        if (op_rdx && op_off == 5'h03) mcu_int_q <= 1'b0;
        if (snd_wr) begin
            from_snd  <= snd_din;
            mcu_int_q <= 1'b1;
        end

        // register writes
        if (op_wr) begin
            case (op_off)
                5'h00: r0 <= op_wd;
                5'h01: r1 <= op_wd;
                5'h02: r2 <= op_wd[1:0];
                5'h03: begin to_snd <= op_wd; pbf_q <= 1'b1; end
                5'h07: r7 <= op_wd[6:0];
                5'h08: r8 <= op_wd;
                5'h09: r9 <= op_wd;
                5'h0A: ra <= op_wd[6:0];
                5'h0B: rb <= op_wd;
                5'h0C: rc <= op_wd;
                default: ;
            endcase
            if (op_off[4]) begin
                if (op_off[0]) rbase[{op_off[3:1], 3'b000} +: 8] <= op_wd;
                else           rsz[{op_off[3:1], 1'b0} +: 2]     <= op_wd[1:0];
            end
        end

        // engine
        case (st)
            S_IDLE: begin
                if (op_go) begin
                    own_mcu <= !(cpu_req);
                    if (op_p16) cpu_q <= op_unit ? {8'hFF, op_rd} : 16'hFF00;
                    else        mcu_q <= op_rd;
                    if (op_dma) begin
                        st     <= S_DMA;
                        dma_rw <= (op_wd == 8'h02);
                        dma_a  <= (op_wd == 8'h02) ? {r7, r8, r9} : {ra, rb, rc};
                    end else
                        st <= S_ACK;
                end
            end
            S_DMA: begin
                if (sel_ok) begin
                    if (acc_ack) begin
                        if (dma_rw) begin
                            r0 <= acc_din[15:8];
                            r1 <= acc_din[7:0];
                        end
                        st <= S_ACK;
                    end
                end else begin
                    if (!op_we) begin
                        r0 <= 8'hFF;
                        r1 <= op_rd;
                    end
                    if (op_dma) begin
                        dma_rw <= (op_wd == 8'h02);
                        dma_a  <= (op_wd == 8'h02) ? {r7, r8, r9} : {ra, rb, rc};
                    end else
                        st <= S_ACK;
                end
            end
            default: st <= S_IDLE;
        endcase
    end
end

assign cpu_ack  = (pass && acc_ack) || (st == S_ACK && !own_mcu);
assign cpu_dout = pass ? acc_din : cpu_q;
assign mcu_ack  = (st == S_ACK) && own_mcu;
assign mcu_dout = mcu_q;
assign snd_dout = to_snd;
assign pbf      = pbf_q;
assign mcu_int  = mcu_int_q;
assign ipl      = irq_q ? irq_lvl : 3'd0;
assign irq_set  = irq_set_q;
assign cpu_rst  = (r2 == 2'b11);

endmodule
