// pool_type_proposal.sv -- typedefs proposed for RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv (master, not edited here).
// Replace the master's ym3526 block (from the "// YM3526 OPL" comment to "} ym3526_o_t;") with the block below.
// verify/make_scratch_pkg.py does exactly that to a scratch copy of the master package, which rtl/ym3526sv_fleet.sv is
// linted against. One pair for every TYPE (YM3526 / YM3812 / run-time select / Y8950).
// History: in the master since 2026-12-02; opl2 (TYPE 2 select) added 2026-12-11; the TYPE 3 (Y8950) fields added
// 2026-12-13 as a superset (new fields last in both structs), IN THE MASTER since 2026-12-13 (chip_pool_pkg.sv md5
// 37554936; this block = the master's text). Users tie the new input fields (mem_ack 0, mem_rd 0, kb_in 0, io_in 0)
// at their next sync.

// YM3526 OPL / YM3812 OPL2 / Y8950 MSX-Audio FM (rtl/rodimus/ym3526sv, ours). rst is on the bus (first field,
// synchronous, high = power-on reset). ce = chip clock (phiM) enable: one sample per 72 ce (maniach: 3 MHz). cs_n / we_n
// / rd_n / a0 / din = the chip's bus: a write happens when the /CS + /WR strobe ends, with A0 / D of its last clk (A0 0 =
// address, 1 = data); TYPE 0 / 1 / 2: rd_n has no effect (dout is live: status for A0 = 0, 0xFF for A0 = 1); TYPE 3: a
// read happens when the /CS + /RD strobe (/WR high) ends (side effects: a status read clears masked timer flags, a read
// of register 0F moves ADPCM memory). ic_n = /IC: a falling edge resets registers, voices and timers (tie 1 if the board
// never pulses it). opl2 = chip select of a TYPE 2 instance (1 = YM3812, 0 = YM3526), taken while rst is high; ignored
// by TYPE 0 / 1 / 3 (tie 0 where unused). TYPE 3 only (tie 0 elsewhere): mem_ack / mem_rd = ADPCM memory answer
// (mem_rd taken in the clk with mem_ack while mem_req is high), kb_in = keyboard IN0-IN7 (register 05), io_in = IO0-IO3
// (register 19). Outputs: dout = read data, irq_n = /IRQ (timer A / B flags; TYPE 3 also the ADPCM EOS / BUF RDY flags, per the datasheet), snd = sound (signed; 32768 = full scale;
// TYPE 3: FM + ADPCM), sample_ce = one clk when snd changes, ovf = sticky: a bus event was dropped or (TYPE 3) the
// ADPCM memory answered too late (rates outside the chip README's contract); TYPE 3 only (0 elsewhere): mem_req /
// mem_we / mem_a / mem_wd = ADPCM memory request (held until mem_ack; 21-bit byte address), kb_out / kb_we = keyboard
// OUT0-OUT7 (register 06) + one-clk write pulse, io_out / io_dir / io_we = I/O port value, direction (1 = out), pulse
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
    logic        opl2;
    logic        mem_ack;
    logic  [7:0] mem_rd;
    logic  [7:0] kb_in;
    logic  [3:0] io_in;
} ym3526_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] snd;
    logic        sample_ce;
    logic        ovf;
    logic        mem_req;
    logic        mem_we;
    logic [20:0] mem_a;
    logic  [7:0] mem_wd;
    logic  [7:0] kb_out;
    logic        kb_we;
    logic  [3:0] io_out;
    logic  [3:0] io_dir;
    logic        io_we;
} ym3526_o_t;
