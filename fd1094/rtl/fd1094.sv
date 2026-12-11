// fd1094.sv -- Hitachi FD1094 (encrypted 68000) decryption, decrypt-on-read, plus the chip's state machine.
// Port of MAME src/mame/sega/fd1094.cpp (license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Andreas Naive,
// Charles MacDonald), md5 410ca83a...: decrypt_one(), change_state(), state(), device_reset(), the three callbacks.
// Checked against that code compiled standalone (verify/fd1094_ref.h, extracted verbatim): see REPORT.md.
//
// What it is: a clocked stage between the core's ROM store and the 68000's data input. Only words fetched from
// PROGRAM space (FC[1:0] == 2'b10) are decrypted; data reads are not (MAME: "words fetched from data space are not
// affected"), so the caller drives `opcode` = (FC[1:0] == 2'b10) and everything else passes through.
// Decryption of a word depends on: word address, encrypted word, key byte (8 KB key ROM, one byte per word address),
// the 8-bit state, the IRQ mode (state = key[0] while in IRQ mode), and "vector fetch".
//
// The 8 KB key is NOT in this module: it is a region of the core's shared ROM store, read through key_addr /
// key_data (a read port with ONE clock of latency: key_data in cycle n+1 is the byte of key_addr of cycle n).
// Besides the per-access main key byte, MAME needs key[0..3] as constants (global key = key[1..3] adjusted by the
// state, key[0] = IRQ-mode state): after every ev_reset this module fetches key[0..3] itself over the same port
// (5 clocks, `ready` = 0 meanwhile; see README "Key timing").
//
// Timing (EXTRA_STAGE = 0): LATENCY = 2 clocks, input cycle n -> dout valid in cycle n+2.
//   cycle n   : addr, din, opcode, vector_fetch, enable presented; key_addr = f(addr) (combinational);
//               the state used is the one held in cycle n (events presented in cycle n take effect for cycle n+1).
//   cycle n+1 : key_data = the main key byte; the decryption is evaluated, registered at the end of the cycle.
//   cycle n+2 : dout.
// EXTRA_STAGE = 1 registers the decrypted value before the final fix-ups and the PC-relative masking: LATENCY = 3.
// Every access (decrypted, data, or enable = 0) has the same latency; dout is a function of the inputs `LATENCY`
// clocks earlier, no valid / handshake signal is needed.
module fd1094 #(
    parameter EXTRA_STAGE = 0                 // 0: LATENCY 2, 1: LATENCY 3 (shorter critical path)
) (
    input  wire        clk,
    // ---- events (one clock pulse each, from the CPU; priority if several: reset > cmp > iack > rte) ----
    input  wire        ev_reset,              // CPU reset (also the power-up reset; hold or pulse, restarts the key fetch)
    input  wire        ev_iack,               // interrupt acknowledge (FC = 111)         -> enter IRQ mode
    input  wire        ev_rte,                // RTE executed                             -> leave IRQ mode
    input  wire        ev_cmp,                // CMPI.L #imm, Dn executed (cmp_reg / cmp_imm valid this clock)
    input  wire [2:0]  cmp_reg,               //   the register number n (only D0 does anything)
    input  wire [31:0] cmp_imm,               //   the 32-bit immediate (low word 0xFFFF and Dn = D0 -> state change)
    // ---- bus ----
    input  wire        enable,                // 0 = pass-through (game not encrypted), 1 = FD1094
    input  wire [22:0] addr,                  // word address = byte address bits [23:1]
    input  wire [15:0] din,                   // encrypted word from the ROM store
    input  wire        opcode,                // 1 = program-space access (FC[1:0] == 2'b10); 0 = data, passes through
    input  wire        vector_fetch,          // MAME's flag; only matters at word addresses 0..3 (see README); tie 1
    output wire [12:0] key_addr,              // key ROM byte address (valid in the cycle of addr; 1-clock-latency port)
    input  wire [7:0]  key_data,              // key byte of the previous cycle's key_addr
    output reg  [15:0] dout,                  // decrypted word, LATENCY clocks after din
    // ---- status ----
    output wire        ready,                 // 1 = key[0..3] loaded; accesses presented while 0 are not valid
    output wire [7:0]  state_o,               // MAME state() = irq mode ? key[0] : state
    output wire        irq_o                  // MAME m_irqmode
);

    // ======================================================================= state machine (MAME change_state)
    reg [7:0] state_r;                        // m_state
    reg       irq_r;                          // m_irqmode
    reg [2:0] ld;                             // key fetch step: 0..4 fetching, 5 = done
    reg [7:0] k0r, k1r, k2r, k3r;             // key[0..3]

    assign ready   = (ld == 3'd5);
    assign irq_o   = irq_r;
    assign state_o = irq_r ? k0r : state_r;   // fd1094.h state()

    wire _unused_ok = &{1'b0, cmp_imm[31:26]};   // MAME's change_state() only looks at newstate & 0x3ff

    wire cmp_hit =ev_cmp && (cmp_reg == 3'd0) && (cmp_imm[15:0] == 16'hffff);   // cmp_callback

    always @(posedge clk) begin
        if (ev_reset) begin                   // device_reset(): change_state(STATE_RESET) with newstate 0
            state_r <= 8'h00;
            irq_r   <= 1'b0;
            ld      <= 3'd0;
        end else begin
            if (ld != 3'd5) ld <= ld + 3'd1;
            if (cmp_hit) begin                // change_state(data >> 16): bits 9:8 pick the action, 7:0 the state
                case (cmp_imm[25:24])
                    2'd0: state_r <= cmp_imm[23:16];                          // 0x00xx select state xx
                    2'd1: begin state_r <= cmp_imm[23:16]; irq_r <= 1'b0; end // 0x01xx select state xx, leave IRQ mode
                    2'd2: irq_r <= 1'b1;                                      // 0x02xx enter IRQ mode
                    2'd3: irq_r <= 1'b0;                                      // 0x03xx leave IRQ mode
                endcase
            end else if (ev_iack) begin
                irq_r <= 1'b1;                // irq_callback: change_state(STATE_IRQ)
            end else if (ev_rte) begin
                irq_r <= 1'b0;                // rte_callback: change_state(STATE_RTE)
            end
        end
        // key[0..3]: key_data of step n is the byte requested in step n-1
        if (!ev_reset) begin
            if (ld == 3'd1) k0r <= key_data;
            if (ld == 3'd2) k1r <= key_data;
            if (ld == 3'd3) k2r <= key_data;
            if (ld == 3'd4) k3r <= key_data;
        end
    end

    // ======================================================================= key address
    // MAME: for address xx0000-xx0006 (but only if >= 000008) use key xx2000-xx2006:
    //   (address & 0x0ffc) == 0 && address >= 4  ->  main_key[(address & 0x1fff) | 0x1000], else main_key[address & 0x1fff]
    wire alt_key = (addr[11:2] == 10'd0) && (|addr[22:12]);
    wire [12:0] acc_key_addr = alt_key ? {1'b1, addr[11:0]} : addr[12:0];
    assign key_addr = ready ? acc_key_addr : {10'd0, ld};

    // ======================================================================= stage 1 registers (cycle n -> n+1)
    reg [15:0] s1_w;
    reg        s1_pass;                       // not decrypted: enable = 0 or data access
    reg        s1_vec;
    reg        s1_a12;                        // address & 0x1000 (selects key_F bit 7 / 6)
    reg        s1_lo4;                        // address < 4
    reg [1:0]  s1_a10;                        // address[1:0] (meaningful with s1_lo4)
    reg [7:0]  s1_st;                         // state in cycle n

    always @(posedge clk) begin
        s1_w    <= din;
        s1_pass <= ~(enable & opcode);
        s1_vec  <= vector_fetch;
        s1_a12  <= addr[12];
        s1_lo4  <= (addr[22:2] == 21'd0);
        s1_a10  <= addr[1:0];
        s1_st   <= state_o;
    end

    // ======================================================================= key decode (MAME decrypt_one, first half)
    reg [7:0] g1, g2, g3;                     // gkey1..3
    reg       key_f;                          // key_F
    reg       global_xor0, global_xor1, global_swap2, global_swap0a, global_swap0b, global_swap3, global_swap1, global_swap4;
    reg       key_0a, key_0b, key_0c, key_1a, key_1b, key_2a, key_2b, key_3a, key_3b, key_4a, key_4b;
    reg       key_5a, key_5b, key_6a, key_6b, key_7a;
    wire [7:0] mk = key_data;                 // mainkey

    always @* begin
        g1 = k1r;
        g2 = k2r;
        g3 = k3r;
        if (s1_st[0]) begin g1 = g1 ^ 8'h04; g2 = g2 ^ 8'h80; g3 = g3 ^ 8'h80; end
        if (s1_st[1]) begin g1 = g1 ^ 8'h01; g2 = g2 ^ 8'h10; g3 = g3 ^ 8'h01; end
        if (s1_st[2]) begin g1 = g1 ^ 8'h80; g2 = g2 ^ 8'h40; g3 = g3 ^ 8'h04; end
        if (s1_st[3]) begin g1 = g1 ^ 8'h20; g2 = g2 ^ 8'h02; g3 = g3 ^ 8'h20; end
        if (s1_st[4]) begin g1 = g1 ^ 8'h02; g1 = g1 ^ 8'h40; g2 = g2 ^ 8'h08; end
        if (s1_st[5]) begin g1 = g1 ^ 8'h08; g3 = g3 ^ 8'h08; g3 = g3 ^ 8'h10; end
        if (s1_st[6]) begin g1 = g1 ^ 8'h10; g2 = g2 ^ 8'h20; g2 = g2 ^ 8'h04; end
        if (s1_st[7]) begin g2 = g2 ^ 8'h01; g3 = g3 ^ 8'h02; g3 = g3 ^ 8'h40; end

        key_f = s1_a12 ? mk[7] : mk[6];
        // vector fetch: address <= 3 -> gkey3 = 0; <= 2 -> gkey2 = 0; <= 1 -> gkey1 = 0 and key_F = 0
        if (s1_vec && s1_lo4) begin
            g3 = 8'h00;
            if (s1_a10 != 2'd3) g2 = 8'h00;
            if (s1_a10[1] == 1'b0) begin g1 = 8'h00; key_f = 1'b0; end
        end

        global_xor0   = 1'b1 ^ g1[5];
        global_xor1   = 1'b1 ^ g1[2];
        global_swap2  = 1'b1 ^ g1[0];
        global_swap0a = 1'b1 ^ g2[5];
        global_swap0b = 1'b1 ^ g2[2];
        global_swap3  = 1'b1 ^ g3[6];
        global_swap1  = 1'b1 ^ g3[4];
        global_swap4  = 1'b1 ^ g3[2];

        key_0a = mk[0] ^ g3[1];
        key_0b = mk[0] ^ g1[7];
        key_0c = mk[0] ^ g1[1];
        key_1a = mk[1] ^ g2[7];
        key_1b = mk[1] ^ g1[3];
        key_2a = mk[2] ^ g3[7];
        key_2b = mk[2] ^ g1[4];
        key_3a = mk[3] ^ g2[0];
        key_3b = mk[3] ^ g3[3];
        key_4a = mk[4] ^ g2[3];
        key_4b = mk[4] ^ g3[0];
        key_5a = mk[5] ^ g3[5];
        key_5b = mk[5] ^ g1[6];
        key_6a = mk[6] ^ g2[1];
        key_6b = mk[6] ^ g2[6];
        key_7a = mk[7] ^ g2[4];
    end

    // ======================================================================= bit mangling (MAME decrypt_one, up to the last bitswap)
    reg [15:0] t;
    reg [15:0] pre;                           // value before the 3 fix-ups and the FFFF masking

    always @* begin
        t = s1_w;

        if (t[15]) begin                      // step 1
            t = {t[15], t[9], t[10], t[13], t[3], t[12], t[0], t[14], t[6], t[5], t[2], t[11], t[8], t[1], t[4], t[7]};
            if (!global_xor1)  if (~t[11])  t = t ^ 16'h3002;
            if (~t[5])                      t = t ^ 16'h0044;
            if (!key_1b)       if (~t[10])  t = t ^ 16'h0890;
            if (!global_swap2) if (!key_0c) t = t ^ 16'h0308;
            t = t ^ 16'h6561;
            if (!key_2b)       t = {t[15], t[10], t[13], t[12], t[11], t[14], t[9], t[8], t[7], t[6], t[0], t[4], t[3], t[2], t[1], t[5]};
        end

        if (t[14]) begin                      // step 2
            t = {t[13], t[14], t[7], t[0], t[8], t[6], t[4], t[2], t[1], t[15], t[3], t[11], t[12], t[10], t[5], t[9]};
            if (!global_xor0)  if (t[4])    t = t ^ 16'h0468;
            if (!key_3a)       if (t[8])    t = t ^ 16'h0081;
            if (!key_6a)       if (t[2])    t = t ^ 16'h0100;
            if (!key_5b)       if (!key_0b) t = t ^ 16'h3012;
            t = t ^ 16'h3523;
            if (!global_swap0b) t = {t[2], t[14], t[13], t[12], t[9], t[10], t[11], t[8], t[7], t[6], t[5], t[4], t[3], t[15], t[1], t[0]};
        end

        if (t[13]) begin                      // step 3
            t = {t[10], t[2], t[13], t[7], t[8], t[0], t[3], t[14], t[6], t[15], t[1], t[11], t[9], t[4], t[5], t[12]};
            if (!key_4a)       if (t[11])   t = t ^ 16'h010c;
            if (!key_1a)       if (t[7])    t = t ^ 16'h1000;
            if (!key_7a)       if (t[10])   t = t ^ 16'h0a21;
            if (!key_4b)       if (!key_0a) t = t ^ 16'h0080;
            if (!global_swap0a) if (!key_6b) t = t ^ 16'hc000;
            t = t ^ 16'h99a5;
            if (!key_5b)       t = {t[15], t[14], t[13], t[12], t[11], t[1], t[9], t[8], t[7], t[10], t[5], t[6], t[3], t[2], t[4], t[0]};
        end

        if (|t[15:13]) begin                  // step 4
            t = {t[15], t[13], t[14], t[5], t[6], t[0], t[9], t[10], t[4], t[11], t[1], t[2], t[12], t[3], t[7], t[8]};
            t = t ^ 16'h17ff;
            if (!global_swap4) t = {t[15], t[14], t[13], t[6], t[11], t[10], t[9], t[5], t[7], t[12], t[8], t[4], t[3], t[2], t[1], t[0]};
            if (!global_swap3) t = {t[13], t[15], t[14], t[12], t[11], t[10], t[9], t[8], t[7], t[6], t[5], t[4], t[3], t[2], t[1], t[0]};
            if (!global_swap2) t = {t[15], t[14], t[13], t[12], t[11], t[2], t[9], t[8], t[10], t[6], t[5], t[4], t[3], t[0], t[1], t[7]};
            if (!key_3b)       t = {t[15], t[14], t[13], t[12], t[11], t[10], t[4], t[8], t[7], t[6], t[5], t[9], t[1], t[2], t[3], t[0]};
            if (!key_2a)       t = {t[13], t[14], t[15], t[12], t[11], t[10], t[9], t[8], t[7], t[6], t[5], t[4], t[3], t[2], t[1], t[0]};
            if (!global_swap1) t = {t[15], t[14], t[13], t[12], t[9], t[8], t[11], t[10], t[7], t[6], t[5], t[4], t[3], t[2], t[1], t[0]};
            if (!key_5a)       t = {t[15], t[14], t[13], t[12], t[11], t[10], t[9], t[8], t[4], t[5], t[7], t[6], t[3], t[2], t[1], t[0]};
            if (!global_swap0a) t = {t[15], t[14], t[13], t[12], t[11], t[10], t[9], t[8], t[7], t[6], t[5], t[4], t[0], t[3], t[2], t[1]};
        end

        pre = {t[12], t[15], t[14], t[13], t[11], t[10], t[9], t[8], t[7], t[6], t[5], t[4], t[3], t[2], t[1], t[0]};
    end

    // ======================================================================= optional pipeline register
    wire [15:0] f_pre;
    wire        f_keyf, f_pass;
    wire [15:0] f_w;

    generate
        if (EXTRA_STAGE != 0) begin : g_x
            reg [15:0] x_pre, x_w;
            reg        x_keyf, x_pass;
            always @(posedge clk) begin
                x_pre  <= pre;
                x_w    <= s1_w;
                x_keyf <= key_f;
                x_pass <= s1_pass;
            end
            assign f_pre  = x_pre;
            assign f_w    = x_w;
            assign f_keyf = x_keyf;
            assign f_pass = x_pass;
        end else begin : g_n
            assign f_pre  = pre;
            assign f_w    = s1_w;
            assign f_keyf = key_f;
            assign f_pass = s1_pass;
        end
    endgenerate

    // ======================================================================= fix-ups and PC-relative masking
    reg [15:0] fin;
    always @* begin
        fin = f_pre;
        if ((fin[15] & ~fin[13] & ~fin[12] & ~fin[7]) == 1'b1) fin = fin ^ 16'h4000;                 // (val & 0xb080) == 0x8000
        if (fin[15:12] == 4'hc) fin = fin ^ 16'h0080;                                                // (val & 0xf000) == 0xc000
        if ((~fin[15] & ~fin[13] & ~fin[12] & ~fin[8]) == 1'b1) fin = fin ^ 16'h4000;                // (val & 0xb100) == 0x0000
    end

    wire hit;
    fd1094_mask u_mask (.val(fin[15:1]), .key_f(f_keyf), .hit(hit));

    always @(posedge clk) begin
        if (f_pass)    dout <= f_w;
        else if (hit)  dout <= 16'hffff;
        else           dout <= fin;
    end

endmodule
