// tb_5195.cpp -- lockstep bench: sega_315_5195 + the 16B routing helper (Verilator, tb_top) against MAME's own mapper and
// 16B memory_mapper() callback (ref_5195.h, through the harness ref_board.h).
//
// The bench is the board: a CPU requester and an MCU requester (levels held until the ack, dropped for >= 1 clock after),
// a board memory answering acc_req after 0-3 (sometimes 12) wait clocks, sound-CPU latch reads / writes, interrupt
// acknowledges, resets. MAME is applied at the clock where the chip's contract says the access takes effect:
//   * a CPU access MAME maps to a region passes through: expected as acc_req in the same clock, MAME's access is made
//     when the board answers (board event, data);
//   * a CPU access to the registers, or any MCU access, happens on the engine in the first clock it is free (CPU before
//     MCU): MAME's access (including any transfer it starts) is made in that clock; the ack must come in the next clock,
//     or, after a transfer, once every board access MAME made has been matched by the RTL in order;
//   * in one clock: latch read and acknowledge, then the access, then latch write.
// Compared: every board access (target, word address, read / write, data, byte mask) in order, every read value (CPU
// 16 bits, MCU 8 bits, latch), ack timing, and after every clock outside a transfer the outputs (pbf, mcu_int,
// snd_dout, ipl vs MAME's 68000 line states, cpu_rst vs the reset line, rsize, irq_set count) and the registers.
//
// Modes: directed <seed> | sizes <seed> | overlap <seed> | rand <clocks> <seed>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_board.h"

static Vtb_top *top = nullptr;
static ref_board *R;
static board_mem B;                               // the RTL side's board memory
static size_t ref_ev = 0;                         // next MAME board access to match
static unsigned long long n_clk = 0;

struct rng { u64 s; u32 next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u32)(s >> 11); } u32 below(u32 n) { return next() % n; } };
static rng G{ 1 };

// ---------------------------------------------------------------- counters and coverage
static unsigned long long n_cpu_rd_rgn, n_cpu_wr_rgn, n_cpu_rd_reg, n_cpu_wr_reg, n_mcu_rd, n_mcu_wr, n_dma, n_dma_ev,
	n_snd_rd, n_snd_wr, n_iack, n_rst, n_board_ev, n_cmp, n_cfg;
enum {
	C_WIN_RD0, C_WIN_WR0 = C_WIN_RD0 + 8, C_SIZE = C_WIN_WR0 + 8, C_REG_RD = C_SIZE + 32, C_REG_WR = C_REG_RD + 32,
	C_OVERLAP = C_REG_WR + 32, C_FALL_RD, C_FALL_WR, C_ROM_CLAMP, C_OPEN_CPU, C_OPEN_DMA, C_UDS_REG_RD, C_UDS_REG_WR,
	C_DMA_RD_RGN, C_DMA_WR_RGN, C_DMA_RD_REG, C_DMA_WR_REG, C_DMA_NESTED, C_SNDRD_REG3W_SAME, C_REG3R_SNDWR_SAME,
	C_IACK_MATCH, C_IACK_OTHER, C_IACK_REG4_SAME, C_CPURST_ON, C_CPURST_OFF, C_RB, C_TGT = C_RB + 6, C_A24_DROP = C_TGT + 12,
	C_PASS_WAIT, C_CPU_WAIT_MCU, C_MCU_WAIT_CPU, C_NCOV };
static unsigned long long cov[C_NCOV];

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu)\n", what, got, want, n_clk);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }

// ---------------------------------------------------------------- config
static int cfg_rb = 4;                           // MAME segas16b_rom_board
static u32 cfg_rom = 0x80000, cfg_wram = 0x4000;
static offs_t cur_pc = 0;
static unsigned long long rtl_irqset = 0;

static void setup(int rb, u32 rom, u32 wram, u64 seed)
{
	cfg_rb = rb; cfg_rom = rom; cfg_wram = wram;
	// a new board is a power-on on both sides
	delete top;
	top = new Vtb_top;
	top->clk = 0;
	delete R;
	R = new ref_board;
	R->mcu_lock = true;    // the RTL has the die's MCU mode (ref_board.h)
	R->setup(rb, rom, wram, seed);
	B.init(rom, wram, seed);
	ref_ev = R->mem.log.size();
	rtl_irqset = 0;
	top->romboard = rb - 1;
	top->rom_64k = rom >> 16;
	top->wram_256k = wram == 0x40000;
	cur_pc = 0;
	R->cpu.m_pc = 0;
	n_cfg++;
	cov[C_RB + rb - 1]++;
}

// ---------------------------------------------------------------- requesters
struct cpu_op { offs_t a; int rw; int be; u16 d; };
struct mcu_op { int off; int rw; u8 d; };
struct requester {
	bool pend = false, accepted = false, engine = false;
	int gap = 0;
	u64 since = 0;
	u16 ref_q = 0;
};
static requester RC, RM;
static cpu_op CO;
static mcu_op MO;
static std::deque<cpu_op> qc;                    // queued CPU ops
static std::deque<mcu_op> qm;
static bool eng_busy = false, eng_dma = false;
static int eng_owner = 0;                        // 0 CPU, 1 MCU
static u64 eng_op_clk = 0;
static int acc_wait = -1;
static bool hold_mcu = false, hold_cpu = false;  // a pending register-05 write must not be overtaken
static int prev_cpurst = 0;

static u16 lane_mask(int be) { return (be & 2 ? 0xff00 : 0) | (be & 1 ? 0x00ff : 0); }
static bool all_idle() { return !RC.pend && !RM.pend && !eng_busy && qc.empty() && qm.empty(); }

static bool cpu_is_reg(const cpu_op &o)
{
	const shim_install *i = R->space.find(o.rw ? R->space.rd : R->space.wr, o.a & 0xffffff);
	return i->tgt == T_MAPPER;
}
static offs_t dma_waddr() { return ((R->mapper.m_regs[0x0a] << 17) | (R->mapper.m_regs[0x0b] << 9) | (R->mapper.m_regs[0x0c] << 1)) & 0xffffff; }
// would a transfer write loop forever (MAME recurses without end): target = register 05 with D7-D0 = 01
static bool dma_loops()
{
	const offs_t a = dma_waddr();
	const shim_install *i = R->space.find(R->space.wr, a);
	return i->tgt == T_MAPPER && ((a >> 1) & 0x1f) == 5 && R->mapper.m_regs[1] == 1;
}

static offs_t dma_raddr() { return ((R->mapper.m_regs[7] << 17) | (R->mapper.m_regs[8] << 9) | (R->mapper.m_regs[9] << 1)) & 0xffffff; }
// coverage: a transfer read that hits an unused register (open bus), a transfer write that starts another transfer
static void classify_dma(int kind)
{
	bool rd = kind == 2;
	if (kind == 1) {
		const offs_t a = dma_waddr();
		if (R->space.find(R->space.wr, a)->tgt == T_MAPPER && ((a >> 1) & 0x1f) == 5 && R->mapper.m_regs[1] == 2) { cov[C_DMA_NESTED]++; rd = true; }
	}
	if (rd) {
		const offs_t a = dma_raddr();
		if (R->space.find(R->space.rd, a)->tgt == T_MAPPER && ((a >> 1) & 0x1f) >= 4) cov[C_OPEN_DMA]++;
	}
}

// open bus: the word MAME's open_bus_r() returns for the current PC (the bench keeps the PC where that read has no side
// effects: not on register offsets 0-3)
static u8 obus_now()
{
	const int t = R->resolve_rd(cur_pc);
	if (t == T_MAPPER) {
		// MAME: the open-bus read lands on the registers again: offsets 0-3 read back a register (03 would also
		// clear mcu_int), the others recurse (-> FF). Between ops the bench keeps the PC off offsets 0-3; only a
		// transfer that remaps the PC's region can put it there, and then this is MAME's value unless the same
		// transfer also rewrote that register
		const int off = (cur_pc >> 1) & 0x1f;
		return off == 0 ? R->mapper.m_regs[0] : off == 1 ? R->mapper.m_regs[1] : off == 2 ? ((R->mapper.m_regs[2] & 3) == 3 ? 0x00 : 0x0f) :
		       off == 3 ? R->mapper.m_from_sound : 0xff;
	}
	return R->peek_word(cur_pc) & 0xff;
}
static bool pc_on_low_regs() { return R->resolve_rd(cur_pc) == T_MAPPER && ((cur_pc >> 1) & 0x1f) < 4; }
static void pick_pc()
{
	for (int k = 0; k < 24; k++) {
		offs_t a;
		const u32 w = G.below(4);
		if (w == 0) a = G.next() & 0xfffffe;
		else {
			const int n = G.below(8);
			const u32 mask = (const u32[]){ 0xffff, 0x1ffff, 0x7ffff, 0x1fffff }[R->mapper.m_regs[0x10 + 2 * n] & 3];
			a = (((u32)R->mapper.m_regs[0x11 + 2 * n] << 16) & ~mask) | (G.next() & mask & ~1u);
		}
		const int t = R->resolve_rd(a);
		if (t == T_MAPPER && ((a >> 1) & 0x1f) < 4) continue;
		cur_pc = a;
		R->cpu.m_pc = a;
		return;
	}
}

// ---------------------------------------------------------------- one clock
struct clk_ev { int rst = 0, snd_rd = 0, snd_wr = 0, iack = 0; u8 snd_d = 0; int iack_lvl = 0; };

static void check_state()
{
	auto &M = R->mapper;
	eq("pbf", top->pbf, M.m_pbf_callback.state == ASSERT_LINE);
	eq("mcu_int", top->mcu_int, M.m_mcu_int_callback.state == ASSERT_LINE);
	eq("snd_dout", top->snd_dout, M.m_to_sound);
	eq("ipl", top->ipl, R->cpu.held_level());
	if (R->cpu.held_count() > 1) fail("more than one held line", R->cpu.held_count(), 1);
	eq("cpu_rst", top->cpu_rst, R->cpu.reset_line == ASSERT_LINE);
	u16 rs = 0;
	u64 rb = 0;
	for (int n = 0; n < 8; n++) { rs |= (M.m_regs[0x10 + 2 * n] & 3) << (2 * n); rb |= (u64)M.m_regs[0x11 + 2 * n] << (8 * n); }
	eq("rsize", top->rsize, rs);
	n_cmp++;
	if (top->tb_top__DOT__dut__DOT__rbase != rb) fail("region bases", (unsigned)(top->tb_top__DOT__dut__DOT__rbase >> 32), (unsigned)(rb >> 32));
	eq("r0", top->tb_top__DOT__dut__DOT__r0, M.m_regs[0]);
	eq("r1", top->tb_top__DOT__dut__DOT__r1, M.m_regs[1]);
	eq("r2", top->tb_top__DOT__dut__DOT__r2, M.m_regs[2] & 3);
	eq("r7", top->tb_top__DOT__dut__DOT__r7, M.m_regs[7] & 0x7f);
	eq("r8", top->tb_top__DOT__dut__DOT__r8, M.m_regs[8]);
	eq("r9", top->tb_top__DOT__dut__DOT__r9, M.m_regs[9]);
	eq("rA", top->tb_top__DOT__dut__DOT__ra, M.m_regs[10] & 0x7f);
	eq("rB", top->tb_top__DOT__dut__DOT__rb, M.m_regs[11]);
	eq("rC", top->tb_top__DOT__dut__DOT__rc, M.m_regs[12]);
	eq("from_sound", top->tb_top__DOT__dut__DOT__from_snd, M.m_from_sound);
	eq("irq_set count", (unsigned)rtl_irqset, (unsigned)(R->cpu.line_writes / 8));
}

static void ref_cpu(const cpu_op &o, u16 &q)
{
	const u16 m = lane_mask(o.be);
	if (o.rw) q = R->cpu_read(o.a & ~1u, m);
	else R->cpu_write(o.a & ~1u, o.d, m);
}

static bool rom_kind(int n) { return n == 0 || (n == 1 && cfg_rb <= 4) || (n == 2 && cfg_rb <= 2); }
static void cover_decode(const cpu_op &o, int w)
{
	// which regions cover the address, which one MAME picked
	const offs_t a = o.a & 0xffffff;
	int hits = 0;
	for (int n = 0; n < 8; n++) {
		const u32 mask = (const u32[]){ 0xffff, 0x1ffff, 0x7ffff, 0x1fffff }[R->mapper.m_regs[0x10 + 2 * n] & 3];
		if ((a & ~mask) == (((u32)R->mapper.m_regs[0x11 + 2 * n] << 16) & ~mask)) hits |= 1 << n;
	}
	if (__builtin_popcount(hits) >= 2 && w >= 0) cov[C_OVERLAP]++;
	const int lower = w < 0 ? hits : (hits & ((1 << w) - 1));
	if (lower) cov[o.rw ? C_FALL_RD : C_FALL_WR]++;
	for (int n = 0; n < 3; n++) if (o.rw && (lower & (1 << n)) && rom_kind(n)) cov[C_ROM_CLAMP]++;
	if (w >= 0) {
		cov[(o.rw ? C_WIN_RD0 : C_WIN_WR0) + w]++;
		cov[C_SIZE + 4 * w + (R->mapper.m_regs[0x10 + 2 * w] & 3)]++;
	}
}

static void pick_pc();
static void step(const clk_ev &ev)
{
	if (!(eng_busy && eng_dma)) while (pc_on_low_regs()) pick_pc();
	top->rst = ev.rst;
	top->cpu_req = RC.pend; top->cpu_a = CO.a >> 1; top->cpu_rw = CO.rw; top->cpu_be = CO.be; top->cpu_din = CO.d;
	top->mcu_req = RM.pend; top->mcu_a = MO.off; top->mcu_rw = MO.rw; top->mcu_din = MO.d;
	top->snd_rd = ev.snd_rd; top->snd_wr = ev.snd_wr; top->snd_din = ev.snd_d;
	top->iack = ev.iack; top->iack_lvl = ev.iack_lvl;
	top->obus = obus_now();
	top->acc_ack = 0; top->acc_din = G.next() & 0xffff;
	top->clk = 0; top->eval();

	// is a pass-through expected in this clock
	bool pass_exp = false;
	if (!ev.rst && !eng_busy && RC.pend && !RC.accepted && !cpu_is_reg(CO)) pass_exp = true;
	if (!ev.rst && !eng_busy && RC.pend && !RC.accepted && cpu_is_reg(CO) && RM.pend) cov[C_MCU_WAIT_CPU]++;
	if (!ev.rst && eng_busy && RC.pend) cov[C_CPU_WAIT_MCU] += (eng_owner == 1);

	// RTL side board
	bool served = false;
	board_ev rev{};
	if (top->acc_req) {
		if (!pass_exp && !(eng_busy && eng_dma)) fail("unexpected acc_req", 1, 0);
		if (pass_exp) {
			eq("pass acc_a", top->acc_a, CO.a >> 1);
			eq("pass acc_rw", top->acc_rw, CO.rw);
			eq("pass acc_be", top->acc_be, CO.be);
			if (!CO.rw) eq("pass acc_dout", top->acc_dout, CO.d);
		} else {
			eq("dma acc_be", top->acc_be, 3);
			eq("dma flag", top->acc_dma, 1);
		}
		if (acc_wait < 0) { const u32 k = G.below(16); acc_wait = k < 6 ? 0 : k < 10 ? 1 : k < 13 ? 2 : k < 15 ? 3 : 12; }
		if (acc_wait == 0) {
			const u16 m = lane_mask(top->acc_be);
			if (top->acc_rw) top->acc_din = B.read(top->tgt, top->tgt_a, m);
			else B.write(top->tgt, top->tgt_a, top->acc_dout, m);
			rev = B.log.back();
			top->acc_ack = 1;
			top->eval();
			served = true;
			acc_wait = -1;
			n_board_ev++;
			cov[C_TGT + top->tgt]++;
		} else {
			acc_wait--;
			if (pass_exp) cov[C_PASS_WAIT]++;
		}
	} else {
		if (pass_exp) fail("missing acc_req for a region access", 0, 1);
		acc_wait = -1;
	}

	// MAME, in the chip's order: latch read and acknowledge, the access, latch write
	bool op_now = false, snd_wr_done = false;
	if (ev.rst) {
		R->reset();
		ref_ev = R->mem.log.size();
		n_rst++;
	} else {
		if (ev.snd_rd) { const u8 v = R->snd_read(); eq("latch read", top->snd_dout, v); n_snd_rd++; }
		if (ev.iack) {
			if (R->cpu.line[ev.iack_lvl] == HOLD_LINE) cov[C_IACK_MATCH]++; else cov[C_IACK_OTHER]++;
			R->cpu.acknowledge(ev.iack_lvl);
			n_iack++;
		}
		if (pass_exp && served) {
			cover_decode(CO, top->acc_rgn);
			u16 q = 0;
			const size_t before = R->mem.log.size();
			ref_cpu(CO, q);
			if (R->mem.log.size() != before + 1) fail("MAME made no single board access for a region access", (unsigned)(R->mem.log.size() - before), 1);
			if (!(rev == R->mem.log[ref_ev])) {
				const board_ev &e = R->mem.log[ref_ev];
				printf("board access: rtl tgt %d a %X wr %d d %04X m %04X / mame tgt %d a %X wr %d d %04X m %04X\n", rev.tgt, rev.a,
				       rev.wr, rev.d, rev.mask, e.tgt, e.a, e.wr, e.d, e.mask);
				fail("board access", 0, 1);
			}
			ref_ev++;
			if (CO.rw) { eq("cpu read (region)", top->cpu_dout, q); n_cpu_rd_rgn++; } else n_cpu_wr_rgn++;
			eq("pass ack", top->cpu_ack, 1);
			RC.accepted = true;
		} else if (served) {
			// a transfer's board access: must be the next one MAME made
			if (ref_ev >= R->mem.log.size()) fail("transfer board access MAME did not make", 0, 1);
			if (!(rev == R->mem.log[ref_ev])) {
				const board_ev &e = R->mem.log[ref_ev];
				printf("transfer access: rtl tgt %d a %X wr %d d %04X m %04X / mame tgt %d a %X wr %d d %04X m %04X\n", rev.tgt, rev.a,
				       rev.wr, rev.d, rev.mask, e.tgt, e.a, e.wr, e.d, e.mask);
				fail("transfer board access", 0, 1);
			}
			ref_ev++;
			n_dma_ev++;
			cov[rev.wr ? C_DMA_WR_RGN : C_DMA_RD_RGN]++;
		}
		if (!eng_busy && RC.pend && !RC.accepted && cpu_is_reg(CO)) {
			// CPU register access on the engine
			const int off = (CO.a >> 1) & 0x1f;
			const bool unit = CO.be & 1;
			cover_decode(CO, -1);
			eng_dma = unit && !CO.rw && off == 5 && ((CO.d & 0xff) == 1 || (CO.d & 0xff) == 2);
			if (!unit) cov[CO.rw ? C_UDS_REG_RD : C_UDS_REG_WR]++;
			else cov[(CO.rw ? C_REG_RD : C_REG_WR) + off]++;
			if (CO.rw && unit && off >= 4) cov[C_OPEN_CPU]++;
			if (!CO.rw && unit && off == 3 && ev.snd_rd) cov[C_SNDRD_REG3W_SAME]++;
			if (CO.rw && unit && off == 3 && ev.snd_wr) cov[C_REG3R_SNDWR_SAME]++;
			if (!CO.rw && unit && off == 4 && ev.iack) cov[C_IACK_REG4_SAME]++;
			if (eng_dma && (CO.d & 0xff) == 1 && dma_loops()) fail("bench produced a looping transfer", 0, 1);
			if (eng_dma) classify_dma(CO.d & 0xff);
			if (eng_dma && ev.snd_wr) { R->snd_write(ev.snd_d); n_snd_wr++; snd_wr_done = true; }   // before the transfer steps
			const size_t before = R->mem.log.size();
			ref_cpu(CO, RC.ref_q);
			if (eng_dma) { n_dma++; if (R->mem.log.size() == before) cov[(CO.d & 0xff) == 1 ? C_DMA_WR_REG : C_DMA_RD_REG]++; }
			if (CO.rw) n_cpu_rd_reg++; else n_cpu_wr_reg++;
			eng_busy = true; eng_owner = 0; eng_op_clk = n_clk; RC.accepted = true; op_now = true;
		} else if (!eng_busy && !RC.pend && RM.pend && !RM.accepted) {
			const int off = MO.off;
			eng_dma = !MO.rw && off == 5 && (MO.d == 1 || MO.d == 2);
			cov[(MO.rw ? C_REG_RD : C_REG_WR) + off]++;
			if (!MO.rw && off == 3 && ev.snd_rd) cov[C_SNDRD_REG3W_SAME]++;
			if (MO.rw && off == 3 && ev.snd_wr) cov[C_REG3R_SNDWR_SAME]++;
			if (!MO.rw && off == 4 && ev.iack) cov[C_IACK_REG4_SAME]++;
			if (eng_dma && MO.d == 1 && dma_loops()) fail("bench produced a looping transfer", 0, 1);
			if (eng_dma) classify_dma(MO.d);
			if (eng_dma && ev.snd_wr) { R->snd_write(ev.snd_d); n_snd_wr++; snd_wr_done = true; }
			const size_t before = R->mem.log.size();
			if (MO.rw) { RM.ref_q = R->mcu_read(off); n_mcu_rd++; } else { R->mcu_write(off, MO.d); n_mcu_wr++; }
			if (eng_dma) { n_dma++; if (R->mem.log.size() == before) cov[MO.d == 1 ? C_DMA_WR_REG : C_DMA_RD_REG]++; }
			eng_busy = true; eng_owner = 1; eng_op_clk = n_clk; RM.accepted = true; op_now = true;
		}
		if (op_now && eng_dma) {
			const offs_t ra = ((R->mapper.m_regs[7] << 17) | (R->mapper.m_regs[8] << 9) | (R->mapper.m_regs[9] << 1));
			if (ra & 0x1000000) cov[C_A24_DROP]++;
		}
		if (ev.snd_wr && !snd_wr_done) { R->snd_write(ev.snd_d); n_snd_wr++; }
	}

	// acks
	if (top->cpu_ack) {
		if (pass_exp && served) {
			// checked above
		} else if (eng_busy && eng_owner == 0 && !op_now && (eng_dma || n_clk == eng_op_clk + 1)) {
			if (CO.rw) eq("cpu read (registers)", top->cpu_dout, RC.ref_q);
			if (eng_dma && ref_ev != R->mem.log.size()) fail("transfer ended before every board access", (unsigned)ref_ev, (unsigned)R->mem.log.size());
			eng_busy = false;
		} else fail("unexpected cpu_ack", 1, 0);
		RC.pend = false; RC.accepted = false; RC.gap = 1 + (G.below(4) == 0 ? G.below(4) : 0);
	} else if (eng_busy && eng_owner == 0 && !eng_dma && n_clk == eng_op_clk + 1) fail("missing cpu_ack", 0, 1);
	if (top->mcu_ack) {
		if (eng_busy && eng_owner == 1 && !op_now && (eng_dma || n_clk == eng_op_clk + 1)) {
			if (MO.rw) eq("mcu read", top->mcu_dout, RM.ref_q);
			if (eng_dma && ref_ev != R->mem.log.size()) fail("transfer ended before every board access", (unsigned)ref_ev, (unsigned)R->mem.log.size());
			eng_busy = false;
		} else fail("unexpected mcu_ack", 1, 0);
		RM.pend = false; RM.accepted = false; RM.gap = 1 + (G.below(4) == 0 ? G.below(4) : 0);
	} else if (eng_busy && eng_owner == 1 && !eng_dma && n_clk == eng_op_clk + 1) fail("missing mcu_ack", 0, 1);
	if (eng_busy && eng_dma && n_clk - eng_op_clk > 400) fail("transfer hang", 0, 1);
	if ((RC.pend || RM.pend) && n_clk - std::min(RC.pend ? RC.since : ~0ull, RM.pend ? RM.since : ~0ull) > 2000) fail("request hang", 0, 1);

	if (getenv("TB_TRACE") && n_clk >= strtoull(getenv("TB_TRACE"), nullptr, 0))
		printf("clk %llu rst %d cpu %d/%d a %06X rw %d be %d d %04X ack %d q %04X | mcu %d off %X rw %d d %02X ack %d q %02X | acc %d dma %d rgn %d "
		       "a %06X tgt %d ack %d | st %d op_go %d sel_ok %d claim %02X | pc %06X obus %02X\n", n_clk, ev.rst, RC.pend, RC.accepted, CO.a,
		       CO.rw, CO.be, CO.d, top->cpu_ack, top->cpu_dout, RM.pend, MO.off, MO.rw, MO.d, top->mcu_ack, top->mcu_dout, top->acc_req,
		       top->acc_dma, top->acc_rgn, top->acc_a << 1, top->tgt, top->acc_ack, top->tb_top__DOT__dut__DOT__st,
		       top->tb_top__DOT__dut__DOT__op_go, top->tb_top__DOT__dut__DOT__sel_ok, top->claim, cur_pc, top->obus);
	top->clk = 1; top->eval();
	n_clk++;
	if (top->irq_set) rtl_irqset++;
	if (!(eng_busy && eng_dma)) {
		check_state();
		if (top->cpu_rst != prev_cpurst) cov[top->cpu_rst ? C_CPURST_ON : C_CPURST_OFF]++;
		prev_cpurst = top->cpu_rst;
	}
}

// ---------------------------------------------------------------- stimulus
static const u8 BASES[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x07, 0x08, 0x10, 0x1f, 0x20, 0x21, 0x3e, 0x3f, 0x40, 0x41,
	0x44, 0x80, 0x84, 0xc4, 0xe0, 0xfe, 0xff };
static u32 size_mask(int n) { return (const u32[]){ 0xffff, 0x1ffff, 0x7ffff, 0x1fffff }[R->mapper.m_regs[0x10 + 2 * n] & 3]; }
static u32 region_base(int n) { return ((u32)R->mapper.m_regs[0x11 + 2 * n] << 16) & ~size_mask(n); }

static offs_t region_addr(int n)
{
	static const u32 OFFS[] = { 0, 2, 0x7fe, 0x800, 0xffe, 0x1000, 0x3ffe, 0x4000, 0xfffe, 0x10000, 0x10ffe, 0x11000, 0x1fffe,
		0x20000, 0x3fffe, 0x40000, 0x7fffe, 0x80000, 0xffffe, 0x100000, 0x1ffffe };
	const u32 mask = size_mask(n);
	u32 o = G.below(3) ? OFFS[G.below(sizeof OFFS / 4)] : G.next();
	if (G.below(4) == 0) o += (G.below(5) - 2) * 2;
	return region_base(n) | (o & mask & ~1u);
}
// an address that reaches register `off` (writes or reads), or ~0 if none found
static offs_t reg_addr(int off, int rw)
{
	for (int k = 0; k < 40; k++) {
		const offs_t page = k < 8 ? 0xfe0000 : k < 16 ? (G.next() & 0xff) << 16 : G.next() & 0xffffc0;
		const offs_t a = (page & 0xffffc0) | (off << 1);
		const shim_install *i = R->space.find(rw ? R->space.rd : R->space.wr, a);
		if (i->tgt == T_MAPPER) return a;
	}
	return ~0u;
}
static u8 reg_value(int off)
{
	if (off >= 0x10) return (off & 1) ? (G.below(3) ? BASES[G.below(sizeof BASES)] : G.next() & 0xff) : (G.below(4) ? G.below(4) : G.next() & 0xff);
	switch (off) {
	case 2: return G.below(4) ? G.below(4) : G.next() & 0xff;
	case 4: return G.next() & 0xff;
	case 5: return G.below(4) ? 1 + G.below(2) : G.next() & 0xff;
	case 1: return G.below(4) == 0 ? 2 : G.next() & 0xff;
	default: return G.next() & 0xff;
	}
}
static int pick_reg_off()
{
	const u32 k = G.below(100);
	if (k < 35) return 0x10 + G.below(16);
	if (k < 45) return 5;
	if (k < 55) return G.below(2);
	if (k < 70) return 7 + G.below(6);
	if (k < 78) return 3;
	if (k < 86) return 4;
	if (k < 90) return 2;
	return G.below(32);
}
// transfer address registers aimed at something interesting
static offs_t dma_target()
{
	const u32 k = G.below(10);
	if (k < 6) return region_addr(G.below(8));
	if (k < 9) { const offs_t a = reg_addr(G.below(3) == 0 ? 5 : G.below(32), G.below(2)); if (a != ~0u) return a; }
	return G.next() & 0xfffffe;
}
static void q_dma_addr(bool mcu, bool rd)
{
	const offs_t t = dma_target();
	const int r0 = rd ? 7 : 10;
	const u8 v[3] = { (u8)(((t >> 17) & 0x7f) | (G.below(4) == 0 ? 0x80 : 0)), (u8)(t >> 9), (u8)(t >> 1) };
	for (int i = 0; i < 3; i++) {
		if (mcu) qm.push_back(mcu_op{ r0 + i, 0, v[i] });
		else {
			const offs_t a = reg_addr(r0 + i, 0);
			if (a == ~0u) qm.push_back(mcu_op{ r0 + i, 0, v[i] });
			else qc.push_back(cpu_op{ a | 1, 0, 1, (u16)(v[i] * 0x101) });
		}
	}
}

static cpu_op gen_cpu()
{
	const u32 k = G.below(100);
	cpu_op o{};
	o.be = G.below(10) < 6 ? 3 : G.below(5) < 3 ? 1 : 2;
	o.d = G.next() & 0xffff;
	if (k < 14) {
		const int off = pick_reg_off();
		const offs_t a = reg_addr(off, 0);
		if (a == ~0u) return gen_cpu();
		const u8 v = reg_value(off);
		o.a = a | (o.be == 1 ? 1 : 0);
		o.rw = 0;
		o.d = (G.below(4) ? v * 0x101 : (G.next() & 0xff00) | v);
		if (off == 5 && G.below(3) == 0) q_dma_addr(false, v == 2);
		return o;
	}
	if (k < 22) {
		const offs_t a = reg_addr(G.below(32), 1);
		if (a == ~0u) return gen_cpu();
		o.a = a; o.rw = 1;
		return o;
	}
	o.rw = G.below(2);
	o.a = k < 85 ? region_addr(G.below(8)) : G.next() & 0xfffffe;
	return o;
}
static mcu_op gen_mcu()
{
	mcu_op o{};
	o.rw = G.below(10) < 4;
	o.off = o.rw ? (G.below(3) ? G.below(4) : G.below(32)) : pick_reg_off();
	o.d = o.rw ? 0 : reg_value(o.off);
	if (!o.rw && o.off == 5 && G.below(3) == 0) q_dma_addr(true, o.d == 2);
	return o;
}

// start a queued or random op on an idle requester (never one that would loop a transfer)
static bool start_cpu(const cpu_op &o)
{
	CO = o;
	const int off = (o.a >> 1) & 0x1f;
	if (!o.rw && (o.be & 1) && off == 5 && (o.d & 0xff) == 1 && cpu_is_reg(o)) {
		if (RM.pend) return false;
		if (dma_loops()) CO.d = (CO.d & 0xff00) | 0x02;
		hold_mcu = true;
	}
	RC.pend = true; RC.accepted = false; RC.since = n_clk;
	return true;
}
static bool start_mcu(const mcu_op &o)
{
	MO = o;
	if (!o.rw && o.off == 5 && o.d == 1) {
		if (RC.pend) return false;
		if (dma_loops()) MO.d = 0x02;
		hold_cpu = true;
	}
	RM.pend = true; RM.accepted = false; RM.since = n_clk;
	return true;
}

static clk_ev gen_events(bool allow)
{
	clk_ev e;
	if (!allow || (eng_busy && eng_dma)) return e;
	if (G.below(100) < 4) e.snd_rd = 1;
	if (G.below(100) < 4) { e.snd_wr = 1; e.snd_d = G.next() & 0xff; }
	if (G.below(100) < 3) { e.iack = 1; e.iack_lvl = G.below(3) ? std::max(1, R->cpu.held_level()) : 1 + G.below(7); }
	return e;
}

// run clocks; random requests with the given rates (per mille per idle clock); ends with every requester idle
static void run(u64 clocks, int cpu_rate, int mcu_rate, bool events)
{
	const u64 end = n_clk + clocks;
	while (n_clk < end || !all_idle()) {
		const bool more = n_clk < end;
		if (!RC.pend && !hold_cpu) {
			if (RC.gap > 0) RC.gap--;
			else if (!qc.empty()) { if (start_cpu(qc.front())) qc.pop_front(); }
			else if (more && (int)G.below(1000) < cpu_rate) start_cpu(gen_cpu());
		}
		if (!RC.pend) hold_mcu = false;
		if (!RM.pend && !hold_mcu) {
			if (RM.gap > 0) RM.gap--;
			else if (!qm.empty()) { if (start_mcu(qm.front())) qm.pop_front(); }
			else if (more && (int)G.below(1000) < mcu_rate) start_mcu(gen_mcu());
		}
		if (!RM.pend) hold_cpu = false;
		if (!RC.pend && !RM.pend && !eng_busy && G.below(64) == 0) pick_pc();
		clk_ev e = gen_events(events && more);
		if (more && all_idle() && G.below(20000) == 0) { e = clk_ev{}; e.rst = 1; }
		step(e);
	}
}
static void idle(int n) { for (int i = 0; i < n; i++) step(clk_ev{}); }
static void cpu_w(offs_t a, u16 d, int be) { qc.push_back(cpu_op{ a, 0, be, d }); }
static void cpu_r(offs_t a, int be = 3) { qc.push_back(cpu_op{ a, 1, be, 0 }); }
static void mcu_w(int off, u8 d) { qm.push_back(mcu_op{ off, 0, d }); }
static void mcu_r(int off) { qm.push_back(mcu_op{ off, 1, 0 }); }
static void drain() { run(0, 0, 0, false); }
static void reset_all() { clk_ev e; e.rst = 1; step(e); }

// ---------------------------------------------------------------- directed
// region layouts: {base, size} for regions 0-7. "standard" = the 16B layout MAME's hard-wired bootleg map shows
// (system16b_bootleg_map: ROM at 0, tile 0x400000 / text 0x410000, sprites 0x440000, palette 0x840000, I/O 0xC40000, work
// RAM 0xFFC000, 5704 tile bank 0x3F0000), with the ROM regions laid out for each ROM board; "outrunb" = MAME's explicit
// register image for the OutRun bootleg (init_outrunb).
static void layout_standard(int rb, u8 img[16])
{
	const u8 r012[6][6] = {                 // base0, size0, base1, size1, base2, size2
		{ 0x00, 0, 0x01, 0, 0x02, 0 },      // 5358 small: three 64 KB windows
		{ 0x00, 1, 0x02, 1, 0x04, 1 },      // 5358: three 128 KB windows
		{ 0x00, 2, 0x20, 2, 0x3f, 0 },      // 5521
		{ 0x00, 2, 0x20, 2, 0x3f, 0 },      // 5704
		{ 0x00, 2, 0x3e, 0, 0x3f, 0 },      // 5797: math chips at 0x3E0000, second compare chip at 0x3F0000
		{ 0x00, 2, 0x3e, 0, 0x3f, 0 } };    // Korean
	const u8 *p = r012[rb - 1];
	const u8 hi[5][2] = { { 0xff, 0 }, { 0x44, 0 }, { 0x40, 1 }, { 0x84, 0 }, { 0xc4, 0 } };   // regions 3-7
	img[0] = p[1]; img[1] = p[0]; img[2] = p[3]; img[3] = p[2]; img[4] = p[5]; img[5] = p[4];
	for (int i = 0; i < 5; i++) { img[6 + 2 * i] = hi[i][1]; img[7 + 2 * i] = hi[i][0]; }
}
static const u8 OUTRUNB_IMG[16] = { 0x02, 0x00, 0x0d, 0x10, 0x00, 0x12, 0x0c, 0x13, 0x08, 0x14, 0x0f, 0x20, 0x00, 0x00, 0x00, 0x00 };

// the boot write order: register image through byte writes at the mapper's page (0xFE00xx), ascending or descending
static void boot(const u8 img[16], bool descending)
{
	for (int i = 0; i < 16; i++) {
		const int k = descending ? 15 - i : i;
		cpu_w(0xfe0020 + 2 * k + 1, img[k] * 0x101, 1);
		drain();
	}
}
// read and write every region's interesting offsets plus random ones, and the register page
static void sweep_regions(int per)
{
	for (int n = 0; n < 8; n++)
		for (int i = 0; i < per; i++) {
			const offs_t a = region_addr(n);
			if (G.below(3)) cpu_r(a, G.below(4) ? 3 : 1 + G.below(2));
			else cpu_w(a, G.next() & 0xffff, G.below(4) ? 3 : 1 + G.below(2));
			drain();
		}
	for (int off = 0; off < 32; off++) { const offs_t a = reg_addr(off, 1); if (a != ~0u) { cpu_r(a); drain(); } }
}

static void directed(u64 seed)
{
	for (int rb = 1; rb <= 6; rb++)
		for (u32 rom : { 0x20000u, 0x30000u, 0x40000u, 0x60000u, 0x80000u, 0xc0000u }) {
			setup(rb, rom, (rb == 4 && rom == 0xc0000) ? 0x40000 : 0x4000, seed + rb * 77 + rom);
			reset_all();
			idle(2);
			// right after reset: everything at 0, region 0 wins below 0x10000
			cpu_r(0x000000); cpu_r(0x00fffe); cpu_r(0x010000); cpu_w(0x000010, 0x1234, 3); cpu_r(0xfe0004); drain();
			u8 img[16];
			layout_standard(rb, img);
			boot(img, (rom >> 16) & 1);
			sweep_regions(24);
			// i8751-style traffic: IRQ level, sound byte, 68000 reset hold / release, transfers to and from work RAM
			for (int i = 0; i < 16; i++) {
				mcu_w(0x04, 0xf8 | (G.below(8))); mcu_w(0x03, G.next() & 0xff);
				const offs_t w = 0xff0000 | (G.next() & 0x3ffe);
				mcu_w(0x0a, (w >> 17) & 0x7f); mcu_w(0x0b, w >> 9); mcu_w(0x0c, w >> 1);
				mcu_w(0x00, G.next() & 0xff); mcu_w(0x01, G.next() & 0xff); mcu_w(0x05, 0x01);
				mcu_w(0x07, (w >> 17) & 0x7f); mcu_w(0x08, w >> 9); mcu_w(0x09, w >> 1); mcu_w(0x05, 0x02);
				mcu_r(0x00); mcu_r(0x01); mcu_r(0x03); mcu_r(0x02);
				mcu_w(0x02, 0x03); mcu_r(0x02); mcu_w(0x02, 0x00);
				drain();
				clk_ev e; e.iack = 1; e.iack_lvl = std::max(1, R->cpu.held_level()); step(e);
				e = clk_ev{}; e.snd_rd = 1; step(e);
				e = clk_ev{}; e.snd_wr = 1; e.snd_d = G.next() & 0xff; step(e);
			}
			// nested transfers: a transfer write that lands on register 05 with D7-D0 = 02 starts a transfer read
			for (int i = 0; i < 12; i++) {
				const offs_t w = reg_addr(5, 0);
				if (w == ~0u) break;
				const offs_t rd = G.below(3) ? region_addr(G.below(8)) : reg_addr(G.below(32), 1);
				if (rd == ~0u) continue;
				mcu_w(0x0a, (w >> 17) & 0x7f); mcu_w(0x0b, w >> 9); mcu_w(0x0c, w >> 1);
				mcu_w(0x07, (rd >> 17) & 0x7f); mcu_w(0x08, rd >> 9); mcu_w(0x09, rd >> 1);
				mcu_w(0x00, G.next() & 0xff); mcu_w(0x01, 0x02);
				drain();
				if (i & 1) mcu_w(0x05, 0x01);
				else { const offs_t a = reg_addr(5, 0); if (a != ~0u) cpu_w(a | 1, 0x0101, 1); else mcu_w(0x05, 0x01); }
				mcu_r(0x00); mcu_r(0x01);
				drain();
			}
			// the OutRun bootleg's explicit image, written through the MCU port (MAME: configure_explicit = these writes)
			for (int k = 0; k < 16; k++) mcu_w(0x10 + k, OUTRUNB_IMG[k]);
			drain();
			sweep_regions(16);
			// back to the standard layout, descending
			boot(img, true);
			run(4000, 300, 100, true);
		}
}

// every size and every base of every region, alone over the reset layout and with a second region on top
static void sizes(u64 seed)
{
	setup(4, 0x80000, 0x4000, seed);
	reset_all();
	for (int n = 0; n < 8; n++)
		for (int s = 0; s < 4; s++)
			for (int b = 0; b < 256; b++) {
				mcu_w(0x10 + 2 * n, s | (G.below(4) == 0 ? G.next() & 0xfc : 0));
				mcu_w(0x11 + 2 * n, b);
				drain();
				for (int i = 0; i < 4; i++) {
					const offs_t a = region_addr(n);
					if (G.below(2)) cpu_r(a, G.below(4) ? 3 : 1 + G.below(2)); else cpu_w(a, G.next() & 0xffff, 3);
				}
				cpu_r((region_base(n) - 2) & 0xfffffe);
				cpu_r((region_base(n) + size_mask(n) + 1) & 0xfffffe);
				drain();
			}
	for (int rb = 1; rb <= 6; rb++) {
		setup(rb, (const u32[]){ 0x20000, 0x30000, 0x40000, 0x60000, 0x80000, 0xc0000 }[G.below(6)], G.below(4) ? 0x4000 : 0x40000, seed + rb);
		reset_all();
		for (int i = 0; i < 3000; i++) {
			const int n = G.below(8);
			mcu_w(0x10 + 2 * n, G.below(4)); mcu_w(0x11 + 2 * n, G.below(2) ? BASES[G.below(sizeof BASES)] : G.next() & 0xff);
			drain();
			for (int j = 0; j < 6; j++) { const offs_t a = region_addr(G.below(8)); if (G.below(3)) cpu_r(a); else cpu_w(a, G.next(), 3); }
			drain();
		}
	}
}

// every pair of regions on the same base with every size pair; accesses where they overlap
static void overlap(u64 seed)
{
	for (int rb = 1; rb <= 6; rb++) {
		setup(rb, (const u32[]){ 0x30000, 0x30000, 0x60000, 0x80000, 0x60000, 0x40000 }[rb - 1], 0x4000, seed + rb);
		reset_all();
		for (int i = 0; i < 8; i++)
			for (int j = i + 1; j < 8; j++)
				for (int si = 0; si < 4; si++)
					for (int sj = 0; sj < 4; sj++) {
						const u8 b = G.below(2) ? BASES[G.below(sizeof BASES)] : G.next() & 0xff;
						for (int n = 0; n < 8; n++) if (n != i && n != j) { mcu_w(0x10 + 2 * n, 0); mcu_w(0x11 + 2 * n, 0xfe ^ (n << 4)); }
						mcu_w(0x10 + 2 * i, si); mcu_w(0x11 + 2 * i, b);
						mcu_w(0x10 + 2 * j, sj); mcu_w(0x11 + 2 * j, b ^ (G.below(3) ? 0 : 1 << G.below(5)));
						drain();
						for (int k = 0; k < 6; k++) {
							const offs_t a = region_addr(G.below(2) ? i : j);
							if (G.below(3)) cpu_r(a, G.below(4) ? 3 : 1 + G.below(2)); else cpu_w(a, G.next(), 3);
						}
						drain();
					}
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	const std::string mode = argc > 1 ? argv[1] : "directed";
	const u64 seed = strtoull(argc > 2 ? argv[argc - 1] : "1", nullptr, 0);
	G.s = 0x9e3779b97f4a7c15ULL ^ (seed * 0x2545F4914F6CDD1DULL);
	setup(4, 0x80000, 0x4000, seed);
	top->eval();
	reset_all();
	if (mode == "directed") directed(seed);
	else if (mode == "sizes") sizes(seed);
	else if (mode == "overlap") overlap(seed);
	else if (mode == "rand") {
		const u64 clocks = strtoull(argv[2], nullptr, 0);
		const int rbs[6] = { 1, 2, 3, 4, 5, 6 };
		const u64 per = clocks / 4;
		for (int k = 0; k < 4; k++) {
			const int rb = rbs[G.below(6)];
			const u32 rom = (const u32[]){ 0x10000, 0x20000, 0x30000, 0x40000, 0x60000, 0x80000, 0xc0000, 0x100000 }[G.below(8)];
			setup(rb, rom, G.below(3) ? 0x4000 : 0x40000, seed * 16 + k);
			reset_all();
			u8 img[16];
			layout_standard(rb, img);
			if (G.below(2)) boot(img, G.below(2));
			run(per, 200 + G.below(500), 20 + G.below(300), true);
		}
	} else { printf("unknown mode %s\n", mode.c_str()); return 2; }
	drain();
	printf("PASS %s: clocks %llu, cpu region reads %llu, cpu region writes %llu, cpu register reads %llu, cpu register writes %llu, "
	       "mcu reads %llu, mcu writes %llu, transfers %llu, transfer board accesses %llu, latch reads %llu, latch writes %llu, "
	       "iacks %llu, resets %llu, configs %llu, board accesses %llu, compares %llu, mismatches 0\n",
	       mode.c_str(), n_clk, n_cpu_rd_rgn, n_cpu_wr_rgn, n_cpu_rd_reg, n_cpu_wr_reg, n_mcu_rd, n_mcu_wr, n_dma, n_dma_ev,
	       n_snd_rd, n_snd_wr, n_iack, n_rst, n_cfg, n_board_ev, n_cmp);
	printf("COV");
	for (int i = 0; i < C_NCOV; i++) printf(" %llu", cov[i]);
	printf("\n");
	delete R;
	delete top;
	return 0;
}
