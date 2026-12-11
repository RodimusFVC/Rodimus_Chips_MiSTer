// HMCS40 execution oracle -- MAME's UNMODIFIED cpu/hmcs40 core, driven directly.
//
// Bar: MAME parity. MAME runs Talbot correctly, so anything that matches it
// architecturally cannot be our bug. This does not claim silicon accuracy.
//
// Device: HD44801 (HMCS44 family, CMOS) -- the part the ALPHA-8201/8302 is.
//
// State access: every HMCS40 member is protected in hmcs40.h, but device_start()
// calls save_item(NAME(...)) on all of them and the shim captures name -> address
// from that. So the oracle reads/writes the real members with no `#define private
// public` hack and no ODR violation.
#ifndef HMCS40_ORACLE_H
#define HMCS40_ORACLE_H

#include "emu.h"
#include "hmcs40.h"

struct hmcs40_state
{
	u16 pc, prev_pc, op, prev_op;
	u16 stack[4];
	u8  pc_upper, i;
	u8  a, b, x, spx, y, spy, s, c;
	u8  tc, cf, ie, iri, irt, tf, prescaler;
	u8  iflag[2], intp[2];
	u8  r[8];
	u16 d;
	int eint_line, halt;
	u8  block_int;
};

class hmcs40_oracle : public hd44801_device
{
public:
	hmcs40_oracle();
	void begin(bool do_reset = true);
	void reset_now() { select(); device_reset(); }

	shim_memory &memory() { return *shim_mem(); }
	static offs_t fold160(offs_t a)
	{
		a &= 0xff;
		if (a < 0x80) return a;                    // 0x00-0x7f direct (128)
		if (a < 0xc0) return 0x80 | (a & 0x0f);    // 0x80-0x8f mirror 0x30 (16)
		return 0xc0 | (a & 0x0f);                  // 0xc0-0xcf mirror 0x30 (16)
	}
	shim_ports  &ports()  { return m_ports; }
	void select() { shim_port_ctx() = &m_ports; }

	void set_state(const hmcs40_state &s);
	void get_state(hmcs40_state &s) const;

	int  step();                      // exactly one dispatch
	void set_int_line(int line, int state);
	std::string disasm(u16 pc);

	bool state_ok() const { return m_ok; }
	const char *missing() const { return m_missing; }

private:
	template <typename T> T *find(const char *n)
	{
		void *p = shim_find(n);
		if (!p && !m_missing) { m_missing = n; m_ok = false; }
		return static_cast<T *>(p);
	}

	shim_memory m_mem;
	shim_ports  m_ports;

	u16 *p_pc=nullptr,*p_prev_pc=nullptr,*p_op=nullptr,*p_prev_op=nullptr,*p_stack=nullptr,*p_d=nullptr;
	u8  *p_pc_upper=nullptr,*p_i=nullptr;
	u8  *p_a=nullptr,*p_b=nullptr,*p_x=nullptr,*p_spx=nullptr,*p_y=nullptr,*p_spy=nullptr,*p_s=nullptr,*p_c=nullptr;
	u8  *p_tc=nullptr,*p_cf=nullptr,*p_ie=nullptr,*p_iri=nullptr,*p_irt=nullptr,*p_tf=nullptr,*p_prescaler=nullptr;
	u8  *p_if=nullptr,*p_int=nullptr,*p_r=nullptr;
	int *p_eint_line=nullptr,*p_halt=nullptr;
	bool*p_block_int=nullptr;

	bool        m_ok = true;
	const char *m_missing = nullptr;
};
#endif
