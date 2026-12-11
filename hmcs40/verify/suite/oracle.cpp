#include "oracle.h"
#include "hmcs40d.h"
#include <sstream>

static machine_config s_dummy_mconfig;

// 384 kHz -- champbas.cpp's ALPHA-8201 clock.
hmcs40_oracle::hmcs40_oracle()
	: hd44801_device(s_dummy_mconfig, "hmcs40_oracle", nullptr, 384000)
{
	m_mem.clear();
}

void hmcs40_oracle::begin(bool do_reset)
{
	shim_install_memory(&m_mem);
	space(AS_DATA).set_fold_160x4(true);
	select();
	device_start();
	device_reset();

	p_pc=find<u16>("m_pc"); p_prev_pc=find<u16>("m_prev_pc");
	p_op=find<u16>("m_op"); p_prev_op=find<u16>("m_prev_op");
	p_stack=find<u16>("m_stack"); p_d=find<u16>("m_d");
	p_pc_upper=find<u8>("m_pc_upper"); p_i=find<u8>("m_i");
	p_a=find<u8>("m_a"); p_b=find<u8>("m_b"); p_x=find<u8>("m_x"); p_spx=find<u8>("m_spx");
	p_y=find<u8>("m_y"); p_spy=find<u8>("m_spy"); p_s=find<u8>("m_s"); p_c=find<u8>("m_c");
	p_tc=find<u8>("m_tc"); p_cf=find<u8>("m_cf"); p_ie=find<u8>("m_ie");
	p_iri=find<u8>("m_iri"); p_irt=find<u8>("m_irt"); p_tf=find<u8>("m_tf");
	p_prescaler=find<u8>("m_prescaler");
	p_if=find<u8>("m_if"); p_int=find<u8>("m_int"); p_r=find<u8>("m_r");
	p_eint_line=find<int>("m_eint_line"); p_halt=find<int>("m_halt");
	p_block_int=find<bool>("m_block_int");
}

void hmcs40_oracle::set_state(const hmcs40_state &s)
{
	*p_pc=s.pc; *p_prev_pc=s.prev_pc; *p_op=s.op; *p_prev_op=s.prev_op;
	for (int i=0;i<4;i++) p_stack[i]=s.stack[i];
	*p_d=s.d; *p_pc_upper=s.pc_upper; *p_i=s.i;
	*p_a=s.a&0xf; *p_b=s.b&0xf; *p_x=s.x&0xf; *p_spx=s.spx&0xf;
	*p_y=s.y&0xf; *p_spy=s.spy&0xf; *p_s=s.s&1; *p_c=s.c&1;
	*p_tc=s.tc&0xf; *p_cf=s.cf&1; *p_ie=s.ie&1; *p_iri=s.iri&1; *p_irt=s.irt&1;
	*p_tf=s.tf&1; *p_prescaler=s.prescaler&0x3f;
	p_if[0]=s.iflag[0]&1; p_if[1]=s.iflag[1]&1;
	p_int[0]=s.intp[0]&1; p_int[1]=s.intp[1]&1;
	for (int i=0;i<8;i++) p_r[i]=s.r[i]&0xf;
	*p_eint_line=s.eint_line; *p_halt=s.halt; *p_block_int=s.block_int!=0;
}

void hmcs40_oracle::get_state(hmcs40_state &s) const
{
	s.pc=*p_pc; s.prev_pc=*p_prev_pc; s.op=*p_op; s.prev_op=*p_prev_op;
	for (int i=0;i<4;i++) s.stack[i]=p_stack[i];
	s.d=*p_d; s.pc_upper=*p_pc_upper; s.i=*p_i;
	s.a=*p_a; s.b=*p_b; s.x=*p_x; s.spx=*p_spx; s.y=*p_y; s.spy=*p_spy;
	s.s=*p_s; s.c=*p_c;
	s.tc=*p_tc; s.cf=*p_cf; s.ie=*p_ie; s.iri=*p_iri; s.irt=*p_irt;
	s.tf=*p_tf; s.prescaler=*p_prescaler;
	s.iflag[0]=p_if[0]; s.iflag[1]=p_if[1];
	s.intp[0]=p_int[0]; s.intp[1]=p_int[1];
	for (int i=0;i<8;i++) s.r[i]=p_r[i];
	s.eint_line=*p_eint_line; s.halt=*p_halt; s.block_int=*p_block_int?1:0;
}

int hmcs40_oracle::step()
{
	select();
	m_mem.clear_writes();
	m_ports.clear_writes();
	int *ic = shim_icount();
	*ic = 1;
	execute_run();          // while (m_icount > 0) => exactly one dispatch
	return 1 - *ic;
}

void hmcs40_oracle::set_int_line(int line, int state)
{
	select();
	execute_set_input(line, state);
}

namespace {
class oracle_buffer : public util::disasm_interface::data_buffer
{
public:
	explicit oracle_buffer(const shim_memory &m) : m_m(m) { }
	u8  r8 (offs_t pc) const override { return u8(m_m.wprog[pc & (shim_memory::PROG_SIZE-1)]); }
	u16 r16(offs_t pc) const override { return m_m.wprog[pc & (shim_memory::PROG_SIZE-1)]; }
	u32 r32(offs_t pc) const override { return r16(pc); }
	u64 r64(offs_t pc) const override { return r16(pc); }
private:
	const shim_memory &m_m;
};
}

std::string hmcs40_oracle::disasm(u16 pc)
{
	hmcs40_disassembler dasm;
	oracle_buffer buf(m_mem);
	std::ostringstream os;
	dasm.disassemble(os, pc, buf, buf);
	return os.str();
}
