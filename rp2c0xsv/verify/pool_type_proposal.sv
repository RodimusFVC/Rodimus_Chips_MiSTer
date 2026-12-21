// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Paste inside `package chip_pool_pkg;` in place of the master's rp2c0x_i_t / rp2c0x_o_t.  rtl/rp2c0xsv_fleet.sv is
// linted against a scratch copy of the stub package + exactly this text (verify/run_lint.sh).
// = the master's types (2026-12-18) + la_addr / la_valid / la_cpu / cpu_rd at the end of rp2c0x_o_t (2026-12-19).
//
// RP2C0x Ricoh RGB PPU (rtl/rodimus/rp2c0xsv, ours; wrapper rp2c0xsv_fleet).  One pair covers the PPU and its palette helper.
//   i: rst_n = /RST pin (warm reset), por = power-on, model = run-time PPU type (one rbf, many PPUs), ce_m = ONE PULSE PER MASTER TICK (21.477 MHz; the chip divides by
//      4 itself, PHASE parameter = the divider alignment), cs / a / rw / m2 / din = CPU bus (cs = board decode of
//      $2000-$3FFF; m2 = the 2A03's phi2; an access executes on the tick where cs & m2 falls), vd_i = PPU data bus in,
//      pal_we / pal_a / pal_d = palette ROM load (0xC0 bytes R,G,B per colour, values 0-7; MRA ROM, not in the RTL).
//   o: dout = CPU read data (combinational, valid while cs & rw), int_n = /NMI (active low), va / ale / rd_n / wr_n /
//      vd_o / vd_oe = the PPU pins (ALE dot: full address on va; board latch = vaddr), vaddr = externally latched PPU
//      address (mappers watch vaddr[12]), col / emph = palette index + emphasis, r / g / b = 3-bit DAC levels,
//      r8 / g8 / b8 = 8-bit expansion (registered one clk after col / emph), dot / line = beam position, hblank /
//      vblank / hsync / vsync / csync (active high) and pix_ce (one clk per dot) / in_picture (256 x 240 picture).
typedef struct packed {
    logic        rst_n;
    logic        por;
    logic  [2:0] model;     // run-time MODEL (0 2C02, 1 2C03B, 2 2C04, 3-6 2C05-01..04) when the wrapper's MODEL_RT = 1
    logic        ce_m;
    logic        cs;
    logic  [2:0] a;
    logic        rw;
    logic        m2;
    logic  [7:0] din;
    logic  [7:0] vd_i;
    logic        pal_we;
    logic  [7:0] pal_a;
    logic  [7:0] pal_d;
} rp2c0x_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        int_n;
    logic [13:0] va;
    logic        ale;
    logic        rd_n;
    logic        wr_n;
    logic  [7:0] vd_o;
    logic        vd_oe;
    logic [13:0] vaddr;
    logic  [5:0] col;
    logic  [2:0] emph;
    logic  [2:0] r;
    logic  [2:0] g;
    logic  [2:0] b;
    logic  [7:0] r8;
    logic  [7:0] g8;
    logic  [7:0] b8;
    logic  [8:0] dot;
    logic  [8:0] line;
    logic        hblank;
    logic        vblank;
    logic        hsync;
    logic        vsync;
    logic        csync;
    logic        pix_ce;
    logic        in_picture;
    logic [13:0] la_addr;    // CHR look-ahead: address of a coming pattern fetch (3-5 dots ahead), or v after $2006 / $2007
    logic        la_valid;   // one-clock pulse: la_addr is new
    logic        la_cpu;     // 1: la_addr is v for the next $2007 buffer refill (not a rendering fetch)
    logic        cpu_rd;     // the PPU-bus read in progress is the $2007 buffer refill
} rp2c0x_o_t;
