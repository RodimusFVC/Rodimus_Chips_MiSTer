// z80pio bench. Modes (all: <clocks> <seed>):
//   ab      rtl/z80pio.sv with the new pins inactive (bstb_n 1, iei 1, inta 0, reti 0) vs the 2026-10-29 version:
//           every original output and register must match every clock; stimulus unconstrained (any word to either
//           port, resets, strobes, pins)
//   mame    rtl/z80pio.sv vs MAME's z80pio_device in a one-device z80_daisy_chain_interface
//   daisyA  chain PIO -> CTC (a_pio, a_ctc) vs MAME's chain {"z80pio", "z80ctc"}
//   daisyB  chain CTC -> PIO (senjyo's order: b_ctc, b_pio) vs MAME's chain {"z80ctc", "z80pio"}
// MAME order per clock: inta (daisy_get_irq_device()->z80daisy_irq_ack()) / reti (daisy_call_reti_device()); CTC
// clock (sched_tick(), when ce) and trigger levels; PIO strobe_a / strobe_b (pin levels) and port_a_write /
// port_b_write (pin values: MAME evaluates mode 3 there); then the CPU's register access. The bench acts like a Z80:
// inta only while INT is low, one bus action per clock (inta, reti, a write or a read). Reads are compared against
// MAME's data_read() before the clock.
// Pre-existing PIO-vs-MAME differences (the 2026-10-29 RTL, unchanged), handled exactly:
//   P1 no mode-2 word to port B (MAME ignores it, ours takes it) -> another mode (counted)
//   P2 port A mode 1 -> mode 2 while MAME's RDY differs from ours, or with a strobe edge in the same clock (MAME
//      clears RDY on a mode-1 strobe and sets it on
//      a mode-1 read; ours doesn't model input-mode RDY, ARDY unchanged by design) -> mode 0 (counted)
//   P3 reads compared in modes 0 / 3 only, data register only (mode 1 / 2: MAME reads the input latch and pulses
//      RDY, ours follows the pins; control register: MAME returns ICW bits, ours FF) (counted)
//   P4 no reset while a port waits for its IOR / mask word (MAME's reset keeps the wait, ours clears it) (counted)
//   ARDY vs MAME's RDY compared while port A is not in mode 1.
// CTC constraints R1-R3: see z80ctc/verify/tb_z80ctc.cpp.
#include "ref_z80.h"
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

double sc_time_stamp() { return 0; }

struct cpu_dev : device_t, z80_daisy_chain_interface {
	explicit cpu_dev(machine_config &mc) : device_t(mc, Z80CTC, "cpu", nullptr, 0), z80_daisy_chain_interface(mc, *this) { }
};

static long fails = 0, clk = 0;
#define CHK(tag, name, a, b) do { long a_ = (long)(a), b_ = (long)(b); if (a_ != b_) { \
	if (fails++ < 20) printf("clk %ld %s %s: rtl %lx ref %lx\n", clk, tag, name, a_, b_); } } while (0)

struct PioSt { int mode[2], next[2], outr[2], ior[2], icw[2], ie[2], ip[2], ius[2], vec[2], mask[2], match[2], rdy_a, rdy_b; };
struct CtcSt { int mode[4], waitt[4], run[4], tconst[4], down[4], presc[4], extclk[4], ipend[4], isvc[4], vector; };

#define PIO_GET(inst, s) do { for (int p_ = 0; p_ < 2; p_++) { \
	s.mode[p_] = r->tb_top__DOT__##inst##__DOT__mode[p_]; s.next[p_] = r->tb_top__DOT__##inst##__DOT__next[p_]; \
	s.outr[p_] = r->tb_top__DOT__##inst##__DOT__outr[p_]; s.ior[p_] = r->tb_top__DOT__##inst##__DOT__ior[p_]; \
	s.icw[p_] = (r->tb_top__DOT__##inst##__DOT__icw >> (8 * p_)) & 0xFF; \
	s.ie[p_] = BIT(r->tb_top__DOT__##inst##__DOT__ie_r, p_); s.ip[p_] = BIT(r->tb_top__DOT__##inst##__DOT__ip_r, p_); \
	s.ius[p_] = BIT(r->tb_top__DOT__##inst##__DOT__ius_r, p_); s.match[p_] = BIT(r->tb_top__DOT__##inst##__DOT__match_r, p_); \
	s.vec[p_] = (r->tb_top__DOT__##inst##__DOT__vec >> (8 * p_)) & 0xFF; \
	s.mask[p_] = (r->tb_top__DOT__##inst##__DOT__mask >> (8 * p_)) & 0xFF; } \
	s.rdy_a = r->tb_top__DOT__##inst##__DOT__rdy_a; s.rdy_b = r->tb_top__DOT__##inst##__DOT__rdy_b; } while (0)
#define CTC_GET(inst, s) do { for (int c_ = 0; c_ < 4; c_++) { \
	s.mode[c_] = r->tb_top__DOT__##inst##__DOT__mode[c_]; s.waitt[c_] = r->tb_top__DOT__##inst##__DOT__waitt[c_]; \
	s.run[c_] = r->tb_top__DOT__##inst##__DOT__run[c_]; s.tconst[c_] = r->tb_top__DOT__##inst##__DOT__tconst[c_]; \
	s.down[c_] = r->tb_top__DOT__##inst##__DOT__down[c_]; s.presc[c_] = r->tb_top__DOT__##inst##__DOT__presc[c_]; \
	s.extclk[c_] = r->tb_top__DOT__##inst##__DOT__extclk[c_]; s.ipend[c_] = r->tb_top__DOT__##inst##__DOT__ipend[c_]; \
	s.isvc[c_] = r->tb_top__DOT__##inst##__DOT__isvc[c_]; } s.vector = r->tb_top__DOT__##inst##__DOT__vector; } while (0)

struct Sys {
	machine_config mc;
	z80pio_device *pio = nullptr;
	z80ctc_device *ctc = nullptr;
	cpu_dev *cpu = nullptr;
	int pio_line = 0, ctc_line = 0, zc[4] = {0, 0, 0, 0};
	u8 pa = 0, pb = 0;
	Sys(bool with_pio, bool with_ctc, bool ctc_first) {
		static z80_daisy_config cfg[3];
		int k = 0;
		if (with_ctc) {
			ctc = new z80ctc_device(mc, "z80ctc", nullptr, 1);
			ctc->device_add_mconfig(mc);
			ctc->m_intr_cb.f = [this](int s) { ctc_line = s; };
			for (int i = 0; i < 4; i++) ctc->m_zc_cb[i].f = [this, i](int s) { if (s) zc[i]++; };
		}
		if (with_pio) {
			pio = new z80pio_device(mc, "z80pio", nullptr, 1);
			pio->m_out_int_cb.f = [this](int s) { pio_line = s; };
			pio->m_in_pa_cb.f = [this](offs_t) { return pa; };
			pio->m_in_pb_cb.f = [this](offs_t) { return pb; };
		}
		if (with_ctc && ctc_first) cfg[k++].devname = "z80ctc";
		if (with_pio) cfg[k++].devname = "z80pio";
		if (with_ctc && !ctc_first) cfg[k++].devname = "z80ctc";
		cfg[k].devname = nullptr;
		cpu = new cpu_dev(mc);
		cpu->daisy_init(cfg);
		if (ctc) { ctc->start(); ctc->reset(); }
		if (pio) { pio->start(); pio->strobe_a(1); pio->strobe_b(1); pio->reset(); }
	}
};

static void cmp_pio(const char *tag, const PioSt &s, z80pio_device &d)
{
	for (int p = 0; p < 2; p++) {
		z80pio_device::pio_port &q = d.m_port[p];
		char t[32]; snprintf(t, sizeof t, "%s port %c", tag, 'A' + p);
		CHK(t, "mode", s.mode[p], q.m_mode);               CHK(t, "next word", s.next[p], q.m_next_control_word);
		CHK(t, "output", s.outr[p], q.m_output);           CHK(t, "IOR", s.ior[p], q.m_ior);
		CHK(t, "ICW", s.icw[p], q.m_icw);                  CHK(t, "IE", s.ie[p], q.m_ie);
		CHK(t, "IP", s.ip[p], q.m_ip);                     CHK(t, "IUS", s.ius[p], q.m_ius);
		CHK(t, "vector", s.vec[p], q.m_vector);            CHK(t, "mask", s.mask[p], q.m_mask);
		CHK(t, "match", s.match[p], q.m_match);
	}
	if (s.mode[0] != 1) CHK(tag, "ARDY", s.rdy_a, d.m_port[0].m_rdy);
	CHK(tag, "BRDY", s.rdy_b, d.m_port[1].m_rdy);
}

static long n_r1 = 0;
static void cmp_ctc(const char *tag, const CtcSt &s, z80ctc_device &c, const int *zc, const u8 zc_rtl)
{
	for (int i = 0; i < 4; i++) {
		z80ctc_channel_device &ch = *c.m_channel[i];
		char t[32]; snprintf(t, sizeof t, "%s ch%d", tag, i);
		CHK(t, "mode", s.mode[i], ch.m_mode & 0xFF);       CHK(t, "waiting", s.waitt[i], BIT(ch.m_mode, 8));
		CHK(t, "tconst", s.tconst[i], ch.m_tconst & 0xFF);  CHK(t, "INT pending", s.ipend[i], BIT(ch.m_int_state, 0));
		CHK(t, "in service", s.isvc[i], BIT(ch.m_int_state, 1));
		int rv = s.down[i];
		if (!(s.mode[i] & 0x40) && s.run[i] && !s.waitt[i] && s.presc[i] == 0) { rv = (rv + 1) & 0xFF; n_r1++; }
		CHK(t, "read", rv, ch.read());
		CHK(t, "ZC/TO", BIT(zc_rtl, i), zc[i]);
	}
	CHK(tag, "vector", s.vector, c.m_vector >> 3);
}

int main(int argc, char **argv)
{
	if (argc < 4) { printf("usage: %s ab|mame|daisyA|daisyB <clocks> <seed>\n", argv[0]); return 2; }
	const char *mode = argv[1];
	bool ab = !strcmp(mode, "ab"), mame = !strcmp(mode, "mame"), dA = !strcmp(mode, "daisyA"), dB = !strcmp(mode, "daisyB");
	if (!(ab || mame || dA || dB)) { printf("bad mode %s\n", mode); return 2; }
	bool daisy = dA || dB;
	long n = atol(argv[2]);
	std::mt19937_64 rng(atol(argv[3]));
	auto R = [&](int m) { return int(rng() % m); };
	auto rb = [&]() { return u8(rng()); };

	Vtb_top *t = new Vtb_top;
	auto *r = t;
	Sys *M = ab ? nullptr : new Sys(true, daisy, dB);

	// power-up: one PIO reset clock, one CTC reset clock (as the cores do)
	t->clk = 0; t->reset = 1; t->cs = 0; t->wr = 0; t->ba_sel = 0; t->cd_sel = 0; t->din = 0; t->pa_in = 0; t->pb_in = 0;
	t->astb_n = 1; t->bstb_n = 1; t->iei = 1; t->inta = 0; t->reti = 0;
	t->ctc_reset_n = 0; t->ce = 0; t->wr_stb = 0; t->wsel = 0; t->wdata = 0; t->trg = 0; t->trg_en = 1; t->inta_c = 0; t->reti_c = 0;
	t->eval(); t->clk = 1; t->eval(); t->clk = 0; t->eval(); t->reset = 0; t->ctc_reset_n = 1;

	u8 pa = 0, pb = 0, trg = 0; int astb = 1, bstb = 1, trg_en = 1;
	long n_pw = 0, n_prd = 0, n_cw = 0, n_ia = 0, n_reti = 0, n_rst = 0, n_nested = 0, n_both_pend = 0;
	long n_ack[2][4] = {{0}}, n_ackpio[2] = {0, 0}, n_p1 = 0, n_p2 = 0, n_p3 = 0, n_p4 = 0, n_r2d = 0, n_r2k = 0, n_r3 = 0;
	long n_intlow = 0, n_ipsrc[3] = {0, 0, 0};

	for (clk = 1; clk <= n; clk++) {
		PioSt ps{}; CtcSt cs{};
		if (mame || ab) PIO_GET(u_new, ps);
		else if (dA) { PIO_GET(a_pio, ps); CTC_GET(a_ctc, cs); }
		else { PIO_GET(b_pio, ps); CTC_GET(b_ctc, cs); }
		bool dut_int = ab ? false : !(mame ? t->int_n_n : dA ? t->a_int_n : t->b_int_n);
		bool any_svc = (ps.ius[0] | ps.ius[1]) != 0;
		for (int i = 0; daisy && i < 4; i++) any_svc |= cs.isvc[i] != 0;

		// ---- this clock's inputs
		if (R(100) < 15) pa ^= u8(1 << R(8));
		if (R(100) < 15) pb ^= u8(1 << R(8));
		if (R(100) < 4) astb ^= 1;
		if (!ab && R(100) < 4) bstb ^= 1;
		int ce = R(3) == 0;
		if (daisy && R(100) < 10) trg ^= u8(1 << R(4));
		if (daisy && R(2000) == 0) trg_en ^= 1;
		int rst = 0, pw = 0, prd = 0, ba = R(2), cd = R(2), cw = 0, wsel = 0, ia = 0, rt = 0; u8 din = rb(), wd = 0;
		int k = R(1000);
		if (k < 1 && R(ab ? 20 : 200) == 0) {
			if (!ab && (ps.next[0] || ps.next[1])) n_p4++;                                      // P4
			else rst = 1;
		}
		else if (!ab && dut_int && R(100) < 30) { ia = 1; n_nested += any_svc; }
		else if (!ab && any_svc && R(100) < 5) rt = 1;
		else if (k < 60) {                                       // PIO write
			pw = 1; cd = R(100) < 60;
			if (cd) {
				int nx = ps.next[ba];
				if (nx == 1) din = R(3) == 0 ? 0xFF : rb();                                     // IOR
				else if (nx == 2) din = R(2) ? u8(0xFF ^ (1 << R(8)) ^ (1 << R(8))) : rb();     // mask
				else {
					int c = R(100);
					if (c < 15) din = u8(rb() & 0xFE);                                          // vector
					else if (c < 45) din = u8((R(4) << 6) | (rb() & 0x30) | 0x0F);              // mode
					else if (c < 75) din = u8((rb() & 0xF0) | 0x07);                            // ICW
					else if (c < 92) din = u8((rb() & 0xF0) | 0x03);                            // enable flip-flop
					else din = u8(rb() | 1);
					if (!ab && (din & 0x0F) == 0x0F) {
						int m = din >> 6;
						if (ba == 1 && m == 2) { din = u8((din & 0x3F) | ((R(2) ? 1 : 3) << 6)); n_p1++; }       // P1
						bool arise = astb && !M->pio->m_port[0].m_stb;          // a mode-1 strobe edge in this clock
						if (ba == 0 && m == 2 && ps.mode[0] == 1 && (arise || ps.rdy_a != (int)M->pio->m_port[0].m_rdy)) {
							din = u8(din & 0x3F); n_p2++;                                                       // P2
						}
					}
				}
			}
		} else if (k < 110) prd = 1;                             // PIO read
		else if (daisy && k < 150) {                             // CTC write
			cw = 1; wsel = R(4);
			int md = cs.mode[wsel];
			if (md & 0x04) wd = R(5) == 0 ? rb() : u8(1 + R(8));
			else if (R(10) < 2) wd = u8(rb() & 0xFE);
			else {
				wd = u8(rb() | 1);
				wd = u8((wd & ~0x04) | (R(3) ? 0x04 : 0));
				wd = u8((wd & ~0x02) | (R(4) == 0 ? 0x02 : 0));
				wd = u8((wd & ~0x80) | (R(3) ? 0x80 : 0));
				wd = u8((wd & ~0x20) | (R(5) == 0 ? 0x20 : 0));
				wd = u8((wd & ~0x40) | (R(3) == 0 ? 0x40 : 0));
				bool running = !(md & 0x40) && cs.run[wsel] && !cs.waitt[wsel];
				int nb = BIT(trg, wsel);
				bool starting = trg_en && !(md & 0x40) && cs.waitt[wsel] && nb != cs.extclk[wsel] && ((md & 0x10) ? nb : !nb);
				int top = (md & 0x20) ? 255 : 15;
				if (starting) { cw = 0; n_r2d++; }
				else if (running) {
					if (ce ? cs.presc[wsel] == top : cs.presc[wsel] == 0) { cw = 0; n_r2d++; }
					else if (!(wd & 0x02) && ((wd ^ md) & 0x60)) { wd = u8((wd & ~0x60) | (md & 0x60)); n_r2k++; }
				}
				if (cw && (md & 0x40) && !(wd & 0x40) && (wd & 0x04) && !(wd & 0x02) && cs.run[wsel]) { wd |= 0x02; n_r3++; }
			}
		}

		t->reset = rst; t->cs = pw || prd; t->wr = pw; t->ba_sel = ba; t->cd_sel = cd; t->din = din;
		t->pa_in = pa; t->pb_in = pb; t->astb_n = astb; t->bstb_n = bstb;
		t->iei = 1; t->inta = mame ? ia : 0; t->reti = mame ? rt : 0;
		t->ce = ce; t->wr_stb = cw; t->wsel = wsel; t->wdata = wd; t->trg = trg; t->trg_en = trg_en;
		t->inta_c = daisy ? ia : 0; t->reti_c = daisy ? rt : 0;
		t->eval();

		// ---- reads (before the clock)
		if (prd && !ab) {
			int dut_dout = mame ? t->dout_n : dA ? t->a_dout : t->b_dout;
			M->pa = pa; M->pb = pb;
			if (!cd && (ps.mode[ba] == 0 || ps.mode[ba] == 3)) CHK("PIO", "read", dut_dout, M->pio->data_read(ba));
			else n_p3++;
		}
		// ---- the models
		long expv = -2;
		int pend_pio = 0, pend_ctc = 0;
		if (!ab) {
			M->pa = pa; M->pb = pb;
			for (int i = 0; i < 4; i++) M->zc[i] = 0;
			if (ia) {
				pend_pio = M->pio->z80daisy_irq_state() & Z80_DAISY_INT;
				pend_ctc = M->ctc ? (M->ctc->z80daisy_irq_state() & Z80_DAISY_INT) : 0;
				n_both_pend += pend_pio && pend_ctc;
				device_z80daisy_interface *d = M->cpu->daisy_get_irq_device();
				if (d == M->pio) {
					int port = M->pio->m_port[0].m_ip ? 0 : 1;
					n_ackpio[port]++;
				} else if (d && M->ctc) {
					for (int i = 0; i < 4; i++) if (M->ctc->m_channel[i]->m_int_state & Z80_DAISY_INT) { n_ack[1][i]++; break; }
				}
				expv = d ? d->z80daisy_irq_ack() : -1;
			}
			if (rt) M->cpu->daisy_call_reti_device();
			if (M->ctc) {
				if (ce) sched_tick();
				if (trg_en) { M->ctc->trg0(BIT(trg, 0)); M->ctc->trg1(BIT(trg, 1)); M->ctc->trg2(BIT(trg, 2)); M->ctc->trg3(BIT(trg, 3)); }
			}
			int ip0 = M->pio->m_port[0].m_ip, ip1 = M->pio->m_port[1].m_ip;
			M->pio->strobe_a(astb); M->pio->strobe_b(bstb);
			if (!ip0 && M->pio->m_port[0].m_ip) n_ipsrc[0]++;
			if (!ip1 && M->pio->m_port[1].m_ip) n_ipsrc[1]++;
			ip0 = M->pio->m_port[0].m_ip; ip1 = M->pio->m_port[1].m_ip;
			M->pio->port_a_write(pa); M->pio->port_b_write(pb);
			if ((!ip0 && M->pio->m_port[0].m_ip) || (!ip1 && M->pio->m_port[1].m_ip)) n_ipsrc[2]++;
			if (rst) { M->pio->reset(); M->pio_line = 0; }   // MAME's reset doesn't re-evaluate the line (its chain state does)
			else if (pw) M->pio->write((cd << 1) | ba, din);
			if (cw) M->ctc->write(wsel, wd);
		}
		t->clk = 1; t->eval(); t->clk = 0; t->eval();
		n_pw += pw; n_prd += prd; n_cw += cw; n_ia += ia; n_reti += rt; n_rst += rst;

		if (ab) {
#define AB(name, f) CHK("ab", name, r->tb_top__DOT__u_new__DOT__##f, r->tb_top__DOT__u_old__DOT__##f)
			CHK("ab", "dout", t->dout_n, t->dout_o);
			CHK("ab", "pa_out", t->pa_out_n, t->pa_out_o);   CHK("ab", "pb_out", t->pb_out_n, t->pb_out_o);
			CHK("ab", "pa_upd", t->pa_upd_n, t->pa_upd_o);   CHK("ab", "pb_upd", t->pb_upd_n, t->pb_upd_o);
			CHK("ab", "ardy", t->ardy_n, t->ardy_o);
			for (int p = 0; p < 2; p++) {
				AB("mode", mode[p]); AB("next", next[p]); AB("outr", outr[p]); AB("ior", ior[p]);
			}
			AB("rdy_a", rdy_a); AB("rdy_hold", rdy_hold); AB("astb_d", astb_d);
			n_intlow += !t->int_n_n;
		} else {
			PioSt s{};
			if (mame) PIO_GET(u_new, s); else if (dA) PIO_GET(a_pio, s); else PIO_GET(b_pio, s);
			cmp_pio("PIO", s, *M->pio);
			int rint;
			if (mame) {
				rint = !t->int_n_n;
				CHK("PIO", "INT line", rint, M->pio_line);
				if (!ia) CHK("PIO", "IEO", t->ieo_n, !(M->pio->z80daisy_irq_state() & Z80_DAISY_IEO));
				if (ia) { CHK("PIO", "ack_oe", t->ack_oe_n, expv >= 0); if (expv >= 0) CHK("PIO", "ack vector", t->ackv_n, expv); }
			} else {
				CtcSt c{};
				if (dA) CTC_GET(a_ctc, c); else CTC_GET(b_ctc, c);
				cmp_ctc("CTC", c, *M->ctc, M->zc, dA ? r->tb_top__DOT__a_ctc__DOT__zc_to : r->tb_top__DOT__b_ctc__DOT__zc_to);
				rint = !(dA ? t->a_int_n : t->b_int_n);
				int pio_ieo = !(M->pio->z80daisy_irq_state() & Z80_DAISY_IEO), ctc_ieo = !(M->ctc->z80daisy_irq_state() & Z80_DAISY_IEO);
				if (!ia) {
					if (dA) { CHK("chain", "PIO IEO", t->a_ieo_pio, pio_ieo); CHK("chain", "CTC IEO", t->a_ieo_ctc, pio_ieo && ctc_ieo); }
					else    { CHK("chain", "CTC IEO", t->b_ieo_ctc, ctc_ieo); CHK("chain", "PIO IEO", t->b_ieo_pio, ctc_ieo && pio_ieo); }
				}
				if (ia) {
					CHK("chain", "two devices drive the vector", dA ? t->a_both : t->b_both, 0);
					CHK("chain", "ack vector", dA ? t->a_vec : t->b_vec, expv >= 0 ? expv : 0xFF);
				}
			}
			CHK("chain", "INT", rint, M->cpu->daisy_update_irq_state() == ASSERT_LINE);
			n_intlow += rint;
		}
		if (fails > 20) break;
	}
	if (ab)
		printf("z80pio ab: %ld clocks, %ld PIO writes, %ld resets: %s (%ld mismatches)\n", clk - 1, n_pw, n_rst,
		       fails ? "FAIL" : "PASS", fails);
	else {
		printf("z80pio %s: %ld clocks, %ld PIO writes, %ld PIO reads, %ld CTC writes, %ld PIO resets, %ld inta "
		       "(PIO A %ld B %ld, CTC ch0-3 %ld %ld %ld %ld; nested %ld; both devices pending %ld), %ld reti, INT-low clocks %ld, "
		       "PIO IP from strobes A %ld B %ld, from mode 3 %ld; P1 %ld P2 %ld P3 %ld P4 %ld, R1 %ld R2 %ld/%ld R3 %ld: %s (%ld mismatches)\n",
		       mode, clk - 1, n_pw, n_prd, n_cw, n_rst, n_ia, n_ackpio[0], n_ackpio[1], n_ack[1][0], n_ack[1][1],
		       n_ack[1][2], n_ack[1][3], n_nested, n_both_pend, n_reti, n_intlow, n_ipsrc[0], n_ipsrc[1], n_ipsrc[2],
		       n_p1, n_p2, n_p3, n_p4, n_r1, n_r2d, n_r2k, n_r3, fails ? "FAIL" : "PASS", fails);
	}
	delete t;
	return fails ? 1 : 0;
}
