// mame_bus_dump.cpp -- run test cases on the MAME MC6809E reference (../m6809_ref.h) and dump the per-cycle bus log.
// Input (stdin), one case per line:  <id> KEY=VAL ...
//   PC A B X Y U S DP CC (hex)     registers before the first step (others: power-up values after reset)
//   MEM=aaaa:hhhh...               bytes at aaaa (repeatable); memory is cleared per case
//   STEPS=n                        number of step() calls (default 1)
//   LINE=k:IRQ|FIRQ|NMI|HALT:0|1   set_input_line before step k (1-based; repeatable)
//   LDS=1                          mark S as loaded (NMI armed), as after an LDS
// Output, per bus access:  <id> <step> <cyc> <addr> <R|W> <dummy> <kind>   (kind: O opcode, A arg, D data)
//         per step:        <id> <step> END <cycles> <pc> <irq_entry> <wait>
// Written 2026-12-02 for the m6809sv datasheet-vs-MAME bus comparison (ds_vs_mame.py).  Our code; the reference is
// MAME's (BSD-3-Clause), see ../README.md.
#include "../m6809_ref.h"
#include <iostream>
#include <sstream>
#include <string>

int main()
{
	m6809_ref<mc6809e_device> r;
	r.power_up();
	std::string line;
	while (std::getline(std::cin, line)) {
		if (line.empty() || line[0] == '#') continue;
		std::istringstream is(line);
		std::string id, kv; is >> id;
		std::fill(r.mem.begin(), r.mem.end(), 0);
		struct Ln { int k, ln, st; }; std::vector<Ln> lines;
		int steps = 1; bool lds = false;
		std::vector<std::pair<std::string, int>> regs;
		while (is >> kv) {
			auto eq = kv.find('='); std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
			if (k == "MEM") {
				auto c = v.find(':'); int a = std::stoi(v.substr(0, c), nullptr, 16); std::string h = v.substr(c + 1);
				for (size_t i = 0; i + 1 < h.size(); i += 2) r.mem[(a + i / 2) & 0xffff] = std::stoi(h.substr(i, 2), nullptr, 16);
			} else if (k == "STEPS") steps = std::stoi(v);
			else if (k == "LDS") lds = v == "1";
			else if (k == "LINE") {
				auto c1 = v.find(':'), c2 = v.rfind(':');
				int st = std::stoi(v.substr(0, c1)); std::string n = v.substr(c1 + 1, c2 - c1 - 1); int s = std::stoi(v.substr(c2 + 1));
				int ln = n == "IRQ" ? M6809_IRQ_LINE : n == "FIRQ" ? M6809_FIRQ_LINE : n == "NMI" ? INPUT_LINE_NMI : INPUT_LINE_HALT;
				lines.push_back({st, ln, s ? ASSERT_LINE : CLEAR_LINE});
			} else regs.push_back({k, std::stoi(v, nullptr, 16)});
		}
		r.m_input_queue.clear(); r.m_suspend = 0;
		r.execute_set_input(M6809_IRQ_LINE, CLEAR_LINE); r.execute_set_input(M6809_FIRQ_LINE, CLEAR_LINE);
		r.execute_set_input(INPUT_LINE_NMI, CLEAR_LINE);
		// reset() fetches the vector: give it one so PC is defined, then registers override
		u8 v0 = r.mem[0xfffe], v1 = r.mem[0xffff];
		r.reset();
		r.mem[0xfffe] = v0; r.mem[0xffff] = v1;
		for (auto &p : regs) {
			const std::string &k = p.first; int v = p.second;
			if (k == "PC") r.set_pc(v); else if (k == "A") r.set_a(v); else if (k == "B") r.set_b(v);
			else if (k == "X") r.set_x(v); else if (k == "Y") r.set_y(v); else if (k == "U") r.set_u(v);
			else if (k == "S") r.set_s(v); else if (k == "DP") r.set_dp(v); else if (k == "CC") r.set_cc(v);
			else { std::fprintf(stderr, "%s: unknown key %s\n", id.c_str(), k.c_str()); return 2; }
		}
		r.m_lds_encountered = lds;
		for (int st = 1; st <= steps; st++) {
			for (auto &l : lines) if (l.k == st) r.set_input_line(l.ln, l.st);
			r.bus_log.clear();
			int c = r.step();
			for (auto &e : r.bus_log)
				std::printf("%s %d %d %04X %c %d %c\n", id.c_str(), st, e.cyc, e.addr, e.write ? 'W' : 'R', e.dummy ? 1 : 0,
					e.kind == BK_OPCODE ? 'O' : e.kind == BK_ARG ? 'A' : 'D');
			std::printf("%s %d END %d %04X %d %d\n", id.c_str(), st, c, r.pc(), r.last_irq_entry ? 1 : 0, r.last_wait ? 1 : 0);
		}
	}
	return 0;
}
