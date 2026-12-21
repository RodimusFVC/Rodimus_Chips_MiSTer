//============================================================================
//
//  mm5837.sv — National Semiconductor MM5837 digital noise source
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//  Ported from MAME devices/sound/mm5837.cpp / .h, class mm5837_source (Dirk Best, BSD-3-Clause)
//
//  Port mapping: the 17-bit shift register of mm5837_source (x^17 + x^14 + 1, maximal length: 131071 shifts, all states
//  except all-zero). ce = one call of mm5837_source::clock(); out = the bit clock() returns (m_shift bit 16 after the
//  shift), held until the next ce.
//  MAME's `zero` term (m_shift == 0 feeds a 1 into the feedback) is not implemented: it can never be true. MAME's m_shift
//  is a u32 that is never masked (only bits 13 and 16 are ever read), so == 0 would need 32 zero bits; and the 17-bit
//  window of this LFSR is never all-zero from the 0x1ffff reset state (the lockstep bench walks the whole sequence and
//  counts the visited states: 131071, none zero). Dropping it saves a 17-input NOR.
//    rst   reset(): m_shift = 0x1ffff
//  The shift rate is a function of VDD (MAME mm5837_source::frequency(vdd), table in the README): the board / core
//  picks its own divider and drives ce. MAME's stream device calls clock() once per output sample at that rate; the
//  timer device once per period.
//
//============================================================================

module mm5837 (
    input  clk,
    input  rst,
    input  ce,                        // one pulse per shift clock
    output out
);

reg [16:0] shift;                     // m_shift

assign out = shift[16];

always @(posedge clk) begin
    if (rst)     shift <= 17'h1ffff;
    else if (ce) shift <= {shift[15:0], shift[13] ^ shift[16]};
end

endmodule
