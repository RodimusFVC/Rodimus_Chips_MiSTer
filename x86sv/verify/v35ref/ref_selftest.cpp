// ref_selftest.cpp -- selftest of the MAME V25 / V35 reference model (v35_ref.h) + the cycle CSV writer.
//   ref_selftest              run every check on the V35 (required) and the V25 (free extra), exit non-zero on any FAIL
//   ref_selftest --csv <dir>  write cycles_v35.csv and cycles_v25.csv into <dir>
// Expected values come from reading MAME's code (register map, SFR bit meanings, vector numbers); no timing is
// hand-simulated: where the check is "how many cycles", the measured value is printed or bounded by the table value.
#include "v35_ref.h"
#include <cstdarg>
#include <string>

static int g_pass = 0, g_fail = 0;
static std::string g_tag;
static std::string sfmt(const char *f, ...)
{
	char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b;
}
static void check(bool ok, const char *name, const std::string &detail = "")
{
	printf("%s  [%s] %s%s%s\n", ok ? "PASS" : "FAIL", g_tag.c_str(), name, detail.empty() ? "" : "  -- ", detail.c_str());
	if (ok) g_pass++; else g_fail++;
}

// ------------------------------------------------------------------ helpers
static const u32 CODE = 0x10000;                 // main code: 1000:0000
static const u32 HAND = 0x30000;                 // handlers:  3000:xxxx
static const u32 STK  = 0x20000;                 // stack:     2000:0400

template <class M> static void vec(M &r, int n, u16 seg, u16 off) { r.poke16(n * 4, off); r.poke16(n * 4 + 2, seg); }
template <class M> static void start(M &r, std::initializer_list<int> code)
{
	for (int i = 0; i < 2000; i++) r.poke(CODE + i, 0x90);                   // NOP sled behind the code
	r.load(CODE, code); r.set_cs_ip(0x1000, 0); r.wr(SS) = 0x2000; r.wr(SP) = 0x0400; r.acc_log.clear();
}
template <class M> static int run(M &r, int n) { int c = 0; while (n-- > 0) c += r.step(); return c; }
template <class M> static u16 stk(M &r, int k) { return r.peek16(STK + r.sp() + k); }
static std::initializer_list<int> SFR_DS = {0xba, 0xe0, 0xff, 0x8e, 0xda};     // mov dx,FFE0 ; mov ds,dx  (DS -> internal data area)
// code = SFR_DS prologue + body
template <class M> static void start_sfr(M &r, std::initializer_list<int> body)
{
	std::vector<int> v(SFR_DS); v.insert(v.end(), body.begin(), body.end());
	for (int i = 0; i < 2000; i++) r.poke(CODE + i, 0x90);                   // NOP sled behind the code
	for (size_t i = 0; i < v.size(); i++) r.poke(CODE + i, (u8)v[i]);
	r.set_cs_ip(0x1000, 0); r.wr(SS) = 0x2000; r.wr(SP) = 0x0400; r.acc_log.clear();
}

// ------------------------------------------------------------------ the suite
template <class M> static void suite(const char *tag, int busw)
{
	g_tag = tag;

	// ---- reset
	{
		M r; r.power_up(); r.reset();
		check(r.ps() == 0xffff && r.ip() == 0 && r.phys_pc() == 0xffff0, "reset: PS:IP = FFFF:0000 (fetch from FFFF0)", sfmt("PS=%04x IP=%04x", r.ps(), r.ip()));
		check(r.ss() == 0 && r.ds0() == 0 && r.ds1() == 0, "reset: SS = DS0 = DS1 = 0");
		check(r.rb() == 7, "reset: register bank 7", sfmt("RB=%d", r.rb()));
		check(r.psw() == 0xf002, "reset: PSW = F002 (RB7, MF=1 native, IBRK=1, IF=0)", sfmt("PSW=%04x", r.psw()));
		check(r.m_IDB == 0xffe00 && r.m_PCK == 8 && r.m_TB == 20 && r.m_RAMEN == 1, "reset: IDB=FFE00 PCK=8 TB=2^20 RAMEN=1");
		check(r.m_unmasked_irq == (INT_IRQ | NMI_IRQ) && r.m_pending_irq == 0, "reset: only INT + NMI unmasked, nothing pending");
		r.load(0xffff0, {0xb0, 0x5a});               // mov al,5A
		r.step();
		check(r.al() == 0x5a && r.ip() == 2, "reset: first instruction fetched from FFFF0 (MOV AL,5A)", sfmt("AL=%02x IP=%04x cycles=%d", r.al(), r.ip(), r.last_cycles));
		bool f0 = r.acc_log.size() >= 2 && r.acc_log[0].space == SP_PROG && r.acc_log[0].fetch && r.acc_log[0].addr == 0xffff0 && r.acc_log[1].fetch && r.acc_log[1].addr == 0xffff1;
		check(f0, "reset: fetch events logged (program space, fetch flag, FFFF0 / FFFF1)");
		check(r.last_cycles >= (busw == 16 ? 4 : 5), "reset: MOV AL,imm8 costs >= its CLKS table value", sfmt("%d cycles (table 4 V35 / 5 V25, + prefetch refill)", r.last_cycles));
		check(r.cycles_total() == r.last_cycles && r.clk_total() == (s64)r.last_cycles * 8, "time: CLKIN clocks = states * PCK");
	}

	// ---- register banks live in internal RAM
	{
		M r; r.power_up(); r.reset();
		start(r, {0xb8, 0x34, 0x12,                      // mov ax,1234
		          0xba, 0xe0, 0xff, 0x8e, 0xda,          // mov dx,FFE0 ; mov ds,dx
		          0x8b, 0x1e, 0xfe, 0x00,                // mov bx,[00FE]     (bank 7 AW, seen through the internal-RAM address)
		          0xc7, 0x06, 0xfa, 0x00, 0x99, 0x88});  // mov word [00FA],8899  (bank 7 DW)
		run(r, 6);
		check(r.bw() == 0x1234, "bank: register written, read back through internal-RAM address (AW @ IDB+FE)", sfmt("BW=%04x", r.bw()));
		check(r.dw() == 0x8899, "bank: memory write to IDB+FA changes DW", sfmt("DW=%04x", r.dw()));
		check(r.iram16()[7 * 16 + 15] == 0x1234 && r.iram()[0xfe] == 0x34 && r.iram()[0xff] == 0x12, "bank: AW = internal RAM word 7*16+15 (bytes FE / FF), AL low byte");
		bool ext = false, data = false;
		for (auto &e : r.acc_log) {
			if (e.space == SP_PROG && !e.fetch && e.addr >= 0xffe00) ext = true;
			if (e.space == SP_DATA && e.addr == 0xfe && !e.write && e.width == 2) data = true;
		}
		check(!ext && data, "bank: accesses to FFE00-FFFFF go to the internal data space, not the external bus");
	}

	// ---- SFR access through IDB, IDB relocation moves it
	{
		M r; r.power_up(); r.reset();
		start_sfr(r, {0xa0, 0xe1, 0x01,                  // mov al,[01E1]       RFM
		              0xc6, 0x06, 0xe1, 0x01, 0x55,      // mov byte [01E1],55
		              0x8a, 0x1e, 0xe1, 0x01,            // mov bl,[01E1]
		              0xc6, 0x06, 0xff, 0x01, 0x80,      // mov byte [01FF],80  IDB := 80  (window 80E00-80FFF)
		              0xba, 0xe0, 0x80, 0x8e, 0xda,      // mov dx,80E0 ; mov ds,dx
		              0xa0, 0xe1, 0x01,                  // mov al,[01E1]       now at 80FE1
		              0xba, 0xe0, 0xff, 0x8e, 0xda,      // mov dx,FFE0 ; mov ds,dx
		              0xc6, 0x06, 0xe1, 0x01, 0x11,      // mov byte [01E1],11  old window = external memory now
		              0xba, 0x00, 0xf0, 0x8e, 0xda,      // mov dx,F000 ; mov ds,dx
		              0xa0, 0xff, 0xff});                // mov al,[FFFF]       FFFFF still reads the IDB register
		run(r, 2 + 3);
		check(r.al() == 0xfc, "SFR: RFM reads its reset value FC through IDB+1E1", sfmt("AL=%02x", r.al()));
		check(r.br(BL) == 0x55 && r.m_RFM == 0x55, "SFR: write + read back RFM");
		run(r, 1);
		check(r.m_IDB == 0x80e00 && r.dpeek(0x1ff) == 0x80, "SFR: write to IDB register relocates the area (IDB = 80E00)", sfmt("IDB=%05x", r.m_IDB));
		run(r, 3);
		check(r.al() == 0x55, "SFR: after relocation RFM is reached at the new base (80FE1)", sfmt("AL=%02x", r.al()));
		run(r, 3);
		check(r.peek(0xfffe1) == 0x11, "SFR: after relocation FFE00+ is plain external memory (write lands in program space)");
		check(r.m_RFM == 0x55, "SFR: ...and did not touch RFM");
		run(r, 3);
		check(r.al() == 0x80, "SFR: byte at FFFFF still reads the IDB register (value 80)", sfmt("AL=%02x", r.al()));
	}

	// ---- INTP0 through the on-chip interrupt controller
	{
		M r; r.power_up(); r.reset();
		vec(r, 24, 0x3000, 0x0100);
		r.load(HAND + 0x100, {0x90, 0x0f, 0x92, 0xcf}); // nop ; FINT ; iret
		start_sfr(r, {0xc6, 0x06, 0x4c, 0x01, 0x03,      // mov byte [014C],03   EXIC0: unmask, priority 3
		              0xfb, 0x90, 0x90, 0x90, 0x90});    // ei ; nops
		run(r, 3);
		check((r.m_unmasked_irq & INTP0) && r.m_priority_intp == 3 && r.dpeek(0x14c) == 0x03, "INTP0: EXIC0 write unmasks it, priority 3", sfmt("EXIC0=%02x", r.dpeek(0x14c)));
		run(r, 1);                                        // ei
		u16 psw0 = r.psw(); u16 ip0 = r.ip();
		r.set_input_line(NEC_INPUT_LINE_INTP0, ASSERT_LINE);
		int cyc = r.step();
		check(r.ps() == 0x3000 && r.ip() == 0x0101, "INTP0: vectored entry through vector 24 (+ first handler insn in the same step)", sfmt("PS:IP=%04x:%04x, step = %d cycles", r.ps(), r.ip(), cyc));
		check(r.sp() == 0x03fa && stk(r, 0) == ip0 && stk(r, 2) == 0x1000 && stk(r, 4) == psw0, "INTP0: IP, PS, flags stacked", sfmt("IP=%04x PS=%04x F=%04x (want %04x %04x %04x)", stk(r, 0), stk(r, 2), stk(r, 4), ip0, 0x1000, psw0));
		check(r.dpeek(0x1fc) == 0x08 && r.dpeek(0x1ef) == 24, "INTP0: ISPR = priority bit 3, IRQS = vector 24", sfmt("ISPR=%02x IRQS=%02x", r.dpeek(0x1fc), r.dpeek(0x1ef)));
		check(!(r.m_pending_irq & INTP0) && !(r.dpeek(0x14c) & 0x80) && !r.m_IF && !r.m_TF, "INTP0: request flag cleared, IF / TF cleared on entry");
		run(r, 1);
		check(r.dpeek(0x1fc) == 0x00, "INTP0: FINT (0F 92) clears the in-service bit", sfmt("ISPR=%02x", r.dpeek(0x1fc)));
		run(r, 1);
		check(r.ps() == 0x1000 && r.ip() == ip0 && r.m_IF && r.sp() == 0x0400, "INTP0: IRET returns, IF restored");
	}
	{
		M r; r.power_up(); r.reset();
		vec(r, 24, 0x3000, 0x0100);
		r.load(HAND + 0x100, {0x90, 0xcf});
		start_sfr(r, {0xfb, 0x90, 0x90, 0x90, 0x90, 0xc6, 0x06, 0x4c, 0x01, 0x83, 0x90, 0x90});     // 83 = unmask, keep request, priority 3
		run(r, 3);                                       // mov dx / mov ds / ei
		r.set_input_line(NEC_INPUT_LINE_INTP0, ASSERT_LINE);
		run(r, 4);
		check(r.ps() == 0x1000 && r.dpeek(0x14c) == 0xc7, "INTP0: masked source stays pending (EXIC0 = C7), no interrupt", sfmt("PS=%04x EXIC0=%02x", r.ps(), r.dpeek(0x14c)));
		run(r, 1);                                       // mov byte [014C],83 -> unmask
		run(r, 1);
		check(r.ps() == 0x3000, "INTP0: ...taken once unmasked", sfmt("PS=%04x", r.ps()));
		check(r.dpeek(0x108) == 0xf0 + 0x0d, "P1 read shows the interrupt input state (INTP0 low)", sfmt("P1=%02x", r.dpeek(0x108)));
	}

	// ---- timer 0 interval interrupt
	{
		M r; r.power_up(); r.reset();
		vec(r, 28, 0x3000, 0x0200);
		r.load(HAND + 0x200, {0x90, 0x0f, 0x92, 0xcf});    // nop ; FINT ; iret
		start_sfr(r, {0xc7, 0x06, 0x82, 0x01, 0x0a, 0x00, // mov word [0182],000A  MD0 = 10
		              0xc6, 0x06, 0x9c, 0x01, 0x02,       // mov byte [019C],02    TMIC0: unmask, priority 2
		              0xc6, 0x06, 0x90, 0x01, 0x80,       // mov byte [0190],80    TMC0: run, interval, /6
		              0xfb});
		run(r, 4);                                        // mov dx, mov ds, MD0, TMIC0
		s64 t0 = r.cycles_total();
		run(r, 2);                                        // TMC0 write, ei
		check(r.m_TMC0 == 0x80 && r.m_MD0 == 10 && r.m_timers[0]->due >= 0, "timer0: interval mode armed (MD0 = 10, /6 -> 60 states)");
		s64 entry[2] = {-1, -1}; int n = 0; u16 prev = r.ps();
		for (int i = 0; i < 300 && n < 2; i++) {
			s64 c0 = r.cycles_total(); r.step();
			if (r.ps() == 0x3000 && prev != 0x3000) entry[n++] = c0;
			prev = r.ps();
		}
		// the write that arms the timer is the step that began at t0 (timer reference = the states charged so far in that step)
		check(n >= 1 && entry[0] - (t0 + 60) >= 0 && entry[0] - (t0 + 60) < 10, "timer0: INTTU0 taken at the first step starting at/after 60 states", sfmt("armed at %lld, first entry step starts at %lld (+%lld)", (long long)t0, (long long)entry[0], (long long)(entry[0] - t0)));
		// the second request (due t0+120) waits for the handler's IRET (IF=0 inside it); the timer itself must not drift
		check(n >= 2 && entry[1] >= t0 + 120, "timer0: second interrupt taken only after the request at t0+120 (IF stays clear in the handler until IRET)", sfmt("second entry step starts at %lld (+%lld)", (long long)entry[1], (long long)(entry[1] - t0)));
		check(r.m_timers[0]->due >= 0 && (r.m_timers[0]->due - t0 * 8) % (60 * 8) == 0, "timer0: periodic timer stays on its 60-state grid (no drift)");
	}
	// timer 1 (MD1 / TMC1 -> INTTU1 | INTTU2) and the time base
	{
		M r; r.power_up(); r.reset();
		start_sfr(r, {0xc7, 0x06, 0x8a, 0x01, 0x05, 0x00,   // mov word [018A],0005  MD1 = 5
		              0xc6, 0x06, 0x91, 0x01, 0x80});       // mov byte [0191],80    TMC1: run, /6
		run(r, 3);
		s64 t0 = r.cycles_total();
		run(r, 1);
		check(r.m_timers[2]->due >= 0 && r.m_TM1 == 5, "timer1: armed (MD1 = 5 -> 30 states)");
		s64 first = -1; const u32 both = INTTU1 | INTTU2;
		for (int i = 0; i < 30 && first < 0; i++) { r.step(); if ((r.m_pending_irq & both) == both) first = r.cycles_total(); }
		check(first >= t0 + 30 && first < t0 + 40, "timer1: INTTU1 + INTTU2 requested once 30 states have passed (first visible after the step that crosses)", sfmt("armed %lld, visible at %lld", (long long)t0, (long long)first));
	}
	{
		M r; r.power_up(); r.reset();
		vec(r, 31, 0x3000, 0x0300);
		r.load(HAND + 0x300, {0x90, 0xcf});
		start_sfr(r, {0xc6, 0x06, 0xec, 0x01, 0x00,         // mov byte [01EC],00   TBIC: unmask
		              0xc6, 0x06, 0xeb, 0x01, 0x42,         // mov byte [01EB],42   PRC: RAM on, time base 2^10, PCK 8
		              0xfb});
		run(r, 3);
		s64 t0 = r.cycles_total();
		run(r, 2);                                           // PRC write, ei
		check(r.m_TB == 10 && r.m_PCK == 8 && r.dpeek(0x1eb) == 0x42, "time base: PRC write -> 2^10 clocks, PCK 8, RAMEN", sfmt("PRC=%02x", r.dpeek(0x1eb)));
		s64 entry = -1; u16 prev = r.ps();
		for (int i = 0; i < 1500 && entry < 0; i++) { s64 c0 = r.cycles_total(); r.step(); if (r.ps() == 0x3000 && prev != 0x3000) entry = c0; prev = r.ps(); }
		check(entry >= 0 && entry - (t0 + 1024) >= 0 && entry - (t0 + 1024) < 10, "time base: INTTB (vector 31) after 2^10 states", sfmt("armed %lld, entry %lld (+%lld)", (long long)t0, (long long)entry, (long long)(entry - t0)));
	}

	// ---- register-bank instructions
	{
		M r; r.power_up(); r.reset();
		r.iram16()[3 * 16 + 1] = 0x0200;                     // bank 3 VECTOR_PC
		r.iram16()[3 * 16 + 6] = 0x1000;                     // bank 3 PS (every bank has its own segment registers)
		start(r, {0xb8, 0x03, 0x00, 0x0f, 0x2d, 0xc0, 0x90});  // mov ax,3 ; BRKCS ax ; nop
		r.load(CODE + 0x200, {0x0f, 0x91});                  // RETRBI
		run(r, 1);
		u16 psw0 = r.psw();
		run(r, 1);
		check(r.rb() == 3 && r.ip() == 0x0200 && r.ps() == 0x1000, "BRKCS: switches to bank 3 (its own PS) and loads IP from its VECTOR_PC", sfmt("RB=%d PS:IP=%04x:%04x", r.rb(), r.ps(), r.ip()));
		check(r.iram16()[3 * 16 + 2] == psw0 && r.iram16()[3 * 16 + 3] == 6, "BRKCS: PSW saved in PSW_SAVE, return IP in PC_SAVE of the new bank", sfmt("PSW_SAVE=%04x (want %04x) PC_SAVE=%04x", r.iram16()[3 * 16 + 2], psw0, r.iram16()[3 * 16 + 3]));
		check(!r.m_IF && !r.m_TF, "BRKCS: IF / TF cleared");
		run(r, 1);
		check(r.rb() == 7 && r.ip() == 6 && r.psw() == psw0, "RETRBI: back to bank 7, IP and flags restored", sfmt("RB=%d IP=%04x PSW=%04x", r.rb(), r.ip(), r.psw()));
	}
	{
		M r; r.power_up(); r.reset();
		r.iram16()[5 * 16 + 3] = 0x0300;                     // bank 5 PC_SAVE
		r.iram16()[5 * 16 + 2] = 0x0242;                     // bank 5 PSW_SAVE: IF, ZF, IBRK
		start(r, {0xb8, 0x05, 0x00, 0x0f, 0x94, 0xc0});      // mov ax,5 ; TSKSW ax
		run(r, 1);
		u16 psw0 = r.psw();
		run(r, 1);
		check(r.rb() == 5 && r.ip() == 0x0300 && r.m_IF && (r.psw() & 0x0040), "TSKSW: task switch to bank 5, IP and flags taken from its save slots", sfmt("RB=%d IP=%04x PSW=%04x", r.rb(), r.ip(), r.psw()));
		check(r.iram16()[7 * 16 + 2] == psw0 && r.iram16()[7 * 16 + 3] == 6, "TSKSW: old bank keeps PSW / IP in its save slots", sfmt("PSW_SAVE=%04x PC_SAVE=%04x", r.iram16()[7 * 16 + 2], r.iram16()[7 * 16 + 3]));
	}
	{
		M r; r.power_up(); r.reset();
		r.iram16()[7 * 16 + 2] = 5 << 12;                    // current bank's PSW_SAVE says "previous bank = 5"
		r.iram16()[5 * 16 + 5] = 0x4000; r.iram16()[5 * 16 + 11] = 0x0800;   // bank 5 SS / SP
		start(r, {0x0f, 0x25});                              // MOVSPA
		run(r, 1);
		check(r.ss() == 0x4000 && r.sp() == 0x0800, "MOVSPA: SS:SP loaded from the bank named in PSW_SAVE", sfmt("SS:SP=%04x:%04x", r.ss(), r.sp()));
	}
	{
		M r; r.power_up(); r.reset();
		start(r, {0xb8, 0x06, 0x00, 0x0f, 0x95, 0xc0});      // mov ax,6 ; MOVSPB ax
		run(r, 2);
		check(r.iram16()[6 * 16 + 5] == 0x2000 && r.iram16()[6 * 16 + 11] == 0x0400, "MOVSPB: current SS:SP stored into bank 6", sfmt("SS=%04x SP=%04x", r.iram16()[6 * 16 + 5], r.iram16()[6 * 16 + 11]));
	}

	// ---- NMI, INT (vector from the ack hook), HLT wake, WAIT / POLL
	{
		M r; r.power_up(); r.reset();
		vec(r, 2, 0x3000, 0x0400); r.load(HAND + 0x400, {0x90, 0xcf});
		start(r, {0x90, 0x90, 0x90, 0x90});
		run(r, 1);
		check(r.dpeek(0x108) == 0xff, "NMI: P1 reads FF with no interrupt input low");
		u16 psw0 = r.psw();
		r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE);
		r.step();
		check(r.ps() == 0x3000 && r.ip() == 0x0401 && stk(r, 0) == 1 && stk(r, 2) == 0x1000 && stk(r, 4) == psw0, "NMI: vector 2, entered with IF clear, state stacked", sfmt("PS:IP=%04x:%04x", r.ps(), r.ip()));
		check(r.dpeek(0x108) == 0xfe, "NMI: P1 bit 0 shows the NMI input", sfmt("P1=%02x", r.dpeek(0x108)));
		run(r, 1);                                           // iret
		run(r, 3);
		check(r.ps() == 0x1000, "NMI: edge triggered -- held line does not re-enter");
		r.set_input_line(INPUT_LINE_NMI, CLEAR_LINE); r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE);
		r.step();
		check(r.ps() == 0x3000, "NMI: released and asserted again enters again");
	}
	{
		M r; r.power_up(); r.reset();
		vec(r, 0x50, 0x3000, 0x0500); r.load(HAND + 0x500, {0x90, 0xcf});
		r.irq_ack = [](int line, offs_t) { return line == 0 ? 0x50 : 0xff; };
		start(r, {0xfb, 0x90, 0x90, 0x90});
		run(r, 1);
		r.set_input_line(0, HOLD_LINE);
		r.step();
		check(r.ps() == 0x3000 && r.ip() == 0x0501, "INT: maskable interrupt, vector supplied by the acknowledge hook (0x50)", sfmt("PS:IP=%04x:%04x", r.ps(), r.ip()));
		check(r.m_curstate[0] == CLEAR_LINE && !(r.m_pending_irq & INT_IRQ), "INT: HOLD_LINE cleared on acknowledge");
	}
	{
		M r; r.power_up(); r.reset();
		vec(r, 2, 0x3000, 0x0400); r.load(HAND + 0x400, {0x90, 0xcf});
		start(r, {0xf4, 0x90});
		run(r, 1);
		check(r.m_halted == 1, "HLT: halted");
		r.acc_log.clear();
		int c = r.step();
		check(r.m_halted == 1 && r.acc_log.empty() && c == 1 && r.ip() == 1, "HLT: halted step = one idle cycle, no bus access", sfmt("cycles=%d", c));
		r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE);
		r.step();
		check(r.m_halted == 0 && r.ps() == 0x3000, "HLT: NMI wakes the CPU and is taken");
	}
	{
		M r; r.power_up(); r.reset();
		start(r, {0x9b, 0x90});
		run(r, 1);
		check(r.ip() == 1, "WAIT: POLL high (default) -> falls through", sfmt("IP=%04x", r.ip()));
		r.set_cs_ip(0x1000, 0);
		r.set_input_line(NEC_INPUT_LINE_POLL, 0);
		run(r, 3);
		check(r.ip() == 0, "WAIT: POLL low -> instruction repeats");
		r.set_input_line(NEC_INPUT_LINE_POLL, 1);
		run(r, 1);
		check(r.ip() == 1, "WAIT: POLL released -> continues");
	}

	// ---- REP MOVSW
	{
		M r; r.power_up(); r.reset();
		for (int i = 0; i < 8; i++) r.poke16(0x20000 + 2 * i, 0x1111 * (i + 1));
		start(r, {0xf3, 0xa5, 0x90});
		r.wr(DS0) = 0x2000; r.wr(DS1) = 0x3000; r.wr(IX) = 0; r.wr(IY) = 0; r.wr(CW) = 8;
		int steps = 0, cyc = 0;
		do { cyc += r.step(); steps++; } while (r.m_rep_params != 0 && steps < 50);
		bool eq = true; for (int i = 0; i < 8; i++) if (r.peek16(0x30000 + 2 * i) != 0x1111 * (i + 1)) eq = false;
		check(eq && r.cw() == 0 && r.ix() == 16 && r.iy() == 16 && r.ip() == 2, "REP MOVSW: 8 words copied, CW = 0, IX / IY advanced, IP past the instruction", sfmt("CW=%d IX=%d IY=%d IP=%d", r.cw(), r.ix(), r.iy(), r.ip()));
		check(steps == 8, "REP MOVSW: one element per step (1-cycle budget), as MAME resumes it", sfmt("%d steps, %d cycles", steps, cyc));
		int w2 = 0, w1 = 0;
		bool ok = true;
		for (auto &e : r.acc_log) if (e.space == SP_PROG && !e.fetch && e.addr >= 0x20000 && e.addr < 0x30010) {
			(e.width == 2 ? w2 : w1)++;
			if (busw == 16 && (e.be != 3 || (e.addr & 1))) ok = false;
		}
		check(busw == 16 ? (w2 == 16 && w1 == 0 && ok) : (w1 == 32 && w2 == 0), "REP MOVSW: bus pattern (V35: 16 word cycles; V25: 32 byte cycles)", sfmt("%d word + %d byte accesses", w2, w1));
	}

	// ---- MUL / DIV
	{
		M r; r.power_up(); r.reset();
		vec(r, 0, 0x3000, 0x0500); r.load(HAND + 0x500, {0x90});
		auto one = [&](std::initializer_list<int> code, u16 aw, u16 dw, u16 bw) { start(r, code); r.wr(AW) = aw; r.wr(DW) = dw; r.wr(BW) = bw; r.step(); };
		one({0xf7, 0xe3}, 0x1234, 0, 0x0100);
		check(r.aw() == 0x3400 && r.dw() == 0x0012 && (r.psw() & 0x0801) == 0x0801, "MULU word: 1234 * 0100 = 00123400, CF = OF = 1", sfmt("DX:AX=%04x:%04x", r.dw(), r.aw()));
		one({0xf7, 0xeb}, 0xfffe, 0, 3);
		check(r.aw() == 0xfffa && r.dw() == 0xffff && (r.psw() & 0x0801) == 0, "MUL word: -2 * 3 = -6, CF = OF = 0", sfmt("DX:AX=%04x:%04x", r.dw(), r.aw()));
		one({0xf7, 0xf3}, 0x3400, 0x0012, 0x0100);
		check(r.aw() == 0x1234 && r.dw() == 0, "DIVU word: 00123400 / 0100 = 1234 rem 0", sfmt("AX=%04x DX=%04x", r.aw(), r.dw()));
		one({0xf7, 0xfb}, 0xfffa, 0xffff, 3);
		check(r.aw() == 0xfffe && r.dw() == 0, "DIV word: -6 / 3 = -2 rem 0", sfmt("AX=%04x DX=%04x", r.aw(), r.dw()));
		start(r, {0xf6, 0xe3}); r.wr(AW) = 0x0010; r.br(BL) = 0x20; r.step();
		check(r.aw() == 0x0200, "MULU byte: 10 * 20 = 0200", sfmt("AX=%04x", r.aw()));
		start(r, {0xf6, 0xf3}); r.wr(AW) = 0x0205; r.br(BL) = 0x10; r.step();
		check(r.al() == 0x20 && r.ah() == 0x05, "DIVU byte: 0205 / 10 = 20 rem 5", sfmt("AL=%02x AH=%02x", r.al(), r.ah()));
		one({0xf7, 0xf3}, 0x3400, 0x0012, 0);
		check(r.ps() == 0x3000 && r.ip() == 0x0500 && stk(r, 0) == 2 && stk(r, 2) == 0x1000, "DIV by zero: vector 0 entered, return IP after the instruction", sfmt("PS:IP=%04x:%04x", r.ps(), r.ip()));
		one({0xf7, 0xf3}, 0x0000, 0x0100, 0x0010);          // quotient 0x10000 / ... = overflow
		check(r.ps() == 0x3000 && r.aw() == 0x0000 && r.dw() == 0x0100, "DIVU overflow: divide interrupt, AX / DX unchanged (V30-style)", sfmt("AX=%04x DX=%04x", r.aw(), r.dw()));
	}

	// ---- decryption table, BRKS / BRKN / RETI
	{
		static u8 tab[256];
		for (int i = 0; i < 256; i++) tab[i] = (u8)(i ^ 0xa5);               // plain = tab[encrypted]; non-identity
		auto enc = [&](int plain) { return plain ^ 0xa5; };
		{
			M r; r.power_up(); r.set_decryption_table(tab); r.reset();
			check(r.m_MF == 0 && (r.psw() & 0x8000) == 0, "decrypt: table set before reset -> starts in secure mode (MF = 0)");
			r.load(0xffff0, {enc(0xb0), 0x5a});                                // mov al,5A  (opcode encrypted, operand plain)
			r.step();
			check(r.al() == 0x5a && r.ip() == 2, "decrypt: opcode byte decrypted, operand byte NOT", sfmt("AL=%02x", r.al()));
		}
		{
			M r; r.power_up(); r.reset(); r.set_decryption_table(tab);
			check(r.m_MF == 1, "decrypt: table set after reset -> native mode, plain opcodes");
			vec(r, 0x40, 0x3000, 0x0600); vec(r, 0x41, 0x3000, 0x0700);
			r.load(HAND + 0x600, {enc(0xb0), 0x7b,                 // mov al,7B
			                      enc(0x83), 0xc0, 0x05,           // add ax,5      (ModRM C0 and imm 05 are not decrypted)
			                      enc(0x63), 0x41,                 // BRKN 41
			                      enc(0xcf)});                     // iret
			r.load(HAND + 0x700, {0xb3, 0x33, 0xcf});              // native: mov bl,33 ; iret
			start(r, {0xf1, 0x40, 0x90});                          // BRKS 40
			r.wr(AW) = 0;
			u16 psw0 = r.psw();
			r.step();
			check(r.m_MF == 0 && r.ps() == 0x3000 && r.ip() == 0x0600 && stk(r, 4) == psw0, "BRKS: enters secure mode (MF = 0), vector 40; flags pushed with MF = 1", sfmt("MF=%d PS:IP=%04x:%04x", r.m_MF, r.ps(), r.ip()));
			r.step();
			check(r.al() == 0x7b, "secure: MOV AL,imm8 -- opcode decrypted, immediate plain", sfmt("AL=%02x", r.al()));
			r.step();
			check(r.aw() == 0x0080 && r.ip() == 0x0605, "secure: ADD AX,imm8 (83 C0 05) -- opcode decrypted; ModRM and immediate NOT", sfmt("AX=%04x IP=%04x", r.aw(), r.ip()));
			r.step();
			check(r.m_MF == 1 && r.ps() == 0x3000 && r.ip() == 0x0700, "BRKN: leaves secure mode (MF = 1), vector 41", sfmt("MF=%d PS:IP=%04x:%04x", r.m_MF, r.ps(), r.ip()));
			r.step();
			check(r.br(BL) == 0x33, "native after BRKN: plain opcodes execute");
			r.step();
			check(r.m_MF == 0 && r.ps() == 0x3000 && r.ip() == 0x0607, "RETI after BRKN: back in secure mode (MF restored from the stacked flags)", sfmt("MF=%d IP=%04x", r.m_MF, r.ip()));
			r.step();
			check(r.m_MF == 1 && r.ps() == 0x1000 && r.ip() == 2 && r.psw() == psw0, "RETI after BRKS: back in native mode, caller resumed", sfmt("MF=%d PS:IP=%04x:%04x", r.m_MF, r.ps(), r.ip()));
		}
	}

	// ---- ports
	{
		M r; r.power_up(); r.reset();
		r.port_in[2] = 0x3c; r.port_in[3] = 0x77;
		start_sfr(r, {0xa0, 0x10, 0x01,                          // mov al,[0110]  P2
		              0x8a, 0x1e, 0x38, 0x01,                    // mov bl,[0138]  PT
		              0xc6, 0x06, 0x10, 0x01, 0xa5,              // mov byte [0110],A5
		              0xc6, 0x06, 0x08, 0x01, 0xff,              // mov byte [0108],FF   P1: only the upper nibble is an output
		              0xc6, 0x06, 0x00, 0x01, 0x12});            // mov byte [0100],12
		run(r, 2 + 5);
		check(r.al() == 0x3c && r.br(BL) == 0x77, "ports: P2 / PT input callbacks", sfmt("AL=%02x BL=%02x", r.al(), r.br(BL)));
		check(r.port_log.size() == 3 && r.port_log[0].port == 2 && r.port_log[0].data == 0xa5 && r.port_log[1].port == 1 && r.port_log[1].data == 0xf0 && r.port_log[2].port == 0 && r.port_log[2].data == 0x12, "ports: P2 / P1 (upper nibble only) / P0 output callbacks", sfmt("%zu events", r.port_log.size()));
	}

	// ---- I/O space + retry
	{
		M r; r.power_up(); r.reset();
		r.io[0x20] = 0x99; r.io[0x21] = 0x88;
		int calls = 0;
		r.redo_hook = [&](const acc_ev &) { return calls++ == 0; };
		start(r, {0xe4, 0x20, 0x90});                            // in al,20
		r.step();
		check(r.ip() == 0 && r.al() != 0x99 && r.m_io_retry, "I/O retry: first attempt redone (IP restored, AL untouched)", sfmt("IP=%04x", r.ip()));
		r.step();
		check(r.ip() == 2 && r.al() == 0x99 && !r.m_io_retry, "I/O retry: second attempt completes");
		int ioev = 0; for (auto &e : r.acc_log) if (e.space == SP_IO) ioev++;
		check(ioev == 2, "I/O: both attempts logged (space I/O, address 0020)", sfmt("%d events", ioev));
		r.redo_hook = nullptr; r.acc_log.clear();
		r.load(CODE + 0x10, {0xe5, 0x20});                      // in ax,20
		r.set_cs_ip(0x1000, 0x10);
		r.step();
		int w = 0, nio = 0; for (auto &e : r.acc_log) if (e.space == SP_IO) { nio++; w += e.width; }
		check(r.aw() == 0x8899 && w == 2 && (busw == 16 ? nio == 1 : nio == 2), "I/O: IN AX,20 -> one 16-bit cycle on V35, two byte cycles on V25", sfmt("AX=%04x, %d I/O accesses", r.aw(), nio));
	}

	// ---- DMA (memory to memory, burst, bytes) + TC pin
	{
		M r; r.power_up(); r.reset();
		for (int i = 0; i < 4; i++) r.poke(0x20000 + i, 0x41 + i);
		r.iram16()[0] = 0; r.iram16()[1] = 0; r.iram16()[2] = 0x2030; r.iram16()[3] = 4;   // SAR0, DAR0, SARH|DARH, TC0 (bank 0 area)
		start_sfr(r, {0xc6, 0x06, 0xa0, 0x01, 0x11,              // DMAC0 = 11 (SAR+, DAR+)
		              0xc6, 0x06, 0xa1, 0x01, 0x0c});            // DMAM0 = 0C (enable + start, memory to memory, burst, bytes)
		run(r, 4);
		int dma_cycles = 0, dma_steps = 0;
		for (int i = 0; i < 14; i++) { bool dma = r.m_dma_channel != -1; int c = r.step(); if (dma) { dma_steps++; dma_cycles += c; } }
		bool eq = true; for (int i = 0; i < 4; i++) if (r.peek(0x30000 + i) != 0x41 + i) eq = false;
		check(eq && r.iram16()[3] == 0, "DMA0: 4 bytes copied memory to memory, TC counted down to 0");
		bool tc = false; for (size_t i = 0; i + 1 < r.pin_log.size(); i++) if (r.pin_log[i].line == 2 && r.pin_log[i].state == 1 && r.pin_log[i + 1].line == 2 && r.pin_log[i + 1].state == 0) tc = true;
		check(tc && (r.m_pending_irq & INTD0) && r.m_dmam[0] == 0, "DMA0: TC pin pulsed, INTD0 requested, channel disabled");
		check(r.iram16()[0] == 4 && r.iram16()[1] == 4, "DMA0: SAR / DAR incremented; one transfer per step, 4 states each (burst releases the bus after every transfer: DMA, insn, DMA, ...)", sfmt("SAR=%d DAR=%d, %d DMA steps / %d cycles", r.iram16()[0], r.iram16()[1], dma_steps, dma_cycles));
		check(dma_steps == 4 && dma_cycles == 16, "DMA0: 4 DMA steps of 4 cycles");
	}

	// ---- serial transmit bit timing through the timer scheduler
	{
		M r; r.power_up(); r.reset();
		start_sfr(r, {0xc6, 0x06, 0x69, 0x01, 0x00,              // SCC0 = 0   (prescale /2)
		              0xc6, 0x06, 0x6a, 0x01, 0x04,              // BRG0 = 4   (bit time = PCK * 2 * 4 = 64 clocks)
		              0xc6, 0x06, 0x68, 0x01, 0x89,              // SCM0 = 89  (tx enable, 8 bits, async)
		              0xc6, 0x06, 0x62, 0x01, 0xa5});            // TXB0 = A5
		run(r, 2 + 3);
		check((r.m_pending_irq & INTST0) != 0, "serial: enabling the transmitter requests INTST0 (MAME: manual A.3)");
		size_t ev0 = r.pin_log.size();
		run(r, 1);                                                // TXB0 write: start bit goes out
		// the start bit is the first TxD0 event of the write step (later bit events may already have fired inside the same step)
		bool started = r.pin_log.size() > ev0 && r.pin_log[ev0].line == 0 && r.pin_log[ev0].state == 0;
		s64 t0 = started ? r.pin_log[ev0].clk : 0;
		r.m_pending_irq = 0;
		run(r, 40);
		auto level = [&](s64 t) { int lv = 1; for (auto &e : r.pin_log) if (e.line == 0 && e.clk <= t) lv = e.state; return lv; };
		int byte = 0; for (int k = 0; k < 8; k++) byte |= level(t0 + (2 * (k + 1) + 1) * 32) << k;
		bool framing = started && level(t0 + 32) == 0 && level(t0 + (2 * 9 + 1) * 32) == 1;
		check(started && framing && byte == 0xa5, "serial: frame A5 on TxD0 -- start, 8 data bits LSB first, stop, 64 clocks per bit", sfmt("decoded %02x", byte));
		check((r.m_pending_irq & INTST0) && level(t0 + 40 * 64) == 1, "serial: INTST0 requested at the end of the frame, line idles high");
	}
}

// ------------------------------------------------------------------ cycle CSV
static std::string mnem(const char *h)
{
	std::string s = h; if (s.rfind("i_", 0) == 0) s = s.substr(2);
	size_t u = s.find('_'); return u == std::string::npos ? s : s.substr(0, u);
}
template <class M> static int measure(M &r, std::initializer_list<int> code)
{
	r.reset(); r.log_bus = false;
	r.load(CODE, {0, 0, 0, 0, 0, 0, 0, 0}); r.load(CODE, code);
	r.set_cs_ip(0x1000, 0);
	r.wr(SS) = 0x2000; r.wr(SP) = 0x0400; r.wr(DS0) = 0x3000; r.wr(DS1) = 0x3000;
	r.wr(AW) = 0x0405; r.wr(CW) = 0x0003; r.wr(DW) = 0x0000; r.wr(BW) = 0x0007; r.wr(BP) = 0x0300; r.wr(IX) = 0x0010; r.wr(IY) = 0x0020;
	r.m_prefetch_count = r.m_prefetch_size; r.m_prefetch_reset = 0;       // full prefetch queue: no refill stall, cycles = the handler's CLK charge
	return r.step();
}
template <class M> static void csv(const char *path)
{
	FILE *f = fopen(path, "w"); if (!f) { perror(path); exit(2); }
	fprintf(f, "opcode,handler,mnemonic,mame_cycles,legal,note\n");
	M r; r.power_up();
	for (int op = 0; op < 256; op++) {
		int cyc = measure(r, {op, 0xc0, 0x01, 0, 0, 0});
		bool legal = std::string(v25_insn_names[op]) != "i_invalid";
		fprintf(f, "0x%02x,%s,%s,%d,%d,%s\n", op, v25_insn_names[op], mnem(v25_insn_names[op]).c_str(), cyc, legal ? 1 : 0, v25_insn_notes[op]);
	}
	for (int op = 0; op < 256; op++) {
		int cyc = measure(r, {0x0f, op, 0xc0, 0x01, 0, 0});
		bool legal = v25_0f_names[op][0] != 0;
		fprintf(f, "0f %02x,i_pre_v25,%s,%d,%d,%s\n", op, legal ? v25_0f_names[op] : "", cyc, legal ? 1 : 0, v25_0f_notes[op]);
	}
	fclose(f);
}

int main(int argc, char **argv)
{
	if (argc >= 3 && !strcmp(argv[1], "--csv")) {
		std::string d = argv[2];
		csv<v35_model>((d + "/cycles_v35.csv").c_str());
		csv<v25_model>((d + "/cycles_v25.csv").c_str());
		printf("wrote %s/cycles_v35.csv and %s/cycles_v25.csv\n", d.c_str(), d.c_str());
		return 0;
	}
	suite<v35_model>("V35", 16);
	suite<v25_model>("V25", 8);
	printf("%s: %d PASS, %d FAIL\n", g_fail ? "SELFTEST FAIL" : "SELFTEST PASS", g_pass, g_fail);
	return g_fail ? 1 : 0;
}
