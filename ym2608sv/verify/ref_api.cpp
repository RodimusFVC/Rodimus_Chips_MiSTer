// Copyright (C) 2026 Rodimus
// ref_api.cpp -- reference wrapper. Compiled like the MAME / ymfm files (g++ -include shim/opn_access.h -I shim
// -I mame/src/devices/sound -I mame/3rdparty), so it sees MAME's ym2608_device and ymfm's classes exactly as they are,
// with access opened for reading the state. Adapted from ym2203sv/verify/ref_api.cpp (ours).
#include "emu.h"
#include "ymopn.h"
#include "ref_api.h"

running_machine &shim_machine() { static running_machine machine; return machine; }
u32 &shim_clock() { static u32 clock = 0; return clock; }
std::map<std::string, const u8 *> &shim_regions() { static std::map<std::string, const u8 *> m; return m; }
std::map<std::string, u32> &shim_region_sizes() { static std::map<std::string, u32> m; return m; }

static uint8_t g_port[2] = { 0, 0 }, g_port_in[2] = { 0xff, 0xff };
static uint64_t g_port_calls[2] = { 0, 0 };
static std::function<uint8_t(uint32_t)> g_mem_rd;
static std::function<void(uint32_t, uint8_t)> g_mem_wr;

std::function<u8(int)> &shim_io_read() { static std::function<u8(int)> f = [](int i) { return g_port_in[i & 1]; }; return f; }
std::function<void(int, u8)> &shim_io_write()
{
	static std::function<void(int, u8)> f = [](int i, u8 d) { g_port[i & 1] = d; g_port_calls[i & 1]++; };
	return f;
}
std::function<u8(offs_t)> &shim_rom_read()
{
	static std::function<u8(offs_t)> f = [](offs_t a) { return g_mem_rd ? g_mem_rd(a) : u8(0); };
	return f;
}
std::function<void(offs_t, u8)> &shim_rom_write()
{
	static std::function<void(offs_t, u8)> f = [](offs_t a, u8 d) { if (g_mem_wr) g_mem_wr(a, d); };
	return f;
}

struct ym_ref
{
	machine_config cfg;
	std::unique_ptr<ym2608_device> d;
	sound_stream *stream = nullptr;
};

void ym_ref_set_port_in(int port, uint8_t v) { g_port_in[port & 1] = v; }
void ym_ref_set_mem(std::function<uint8_t(uint32_t)> rd, std::function<void(uint32_t, uint8_t)> wr) { g_mem_rd = rd; g_mem_wr = wr; }

ym_ref *ym_ref_create(uint32_t clock, const uint8_t *rhythm_rom)
{
	ym_ref *r = new ym_ref;
	shim_clock() = clock;
	shim_machine().m_time = attotime(0);
	g_port[0] = g_port[1] = 0;
	g_port_calls[0] = g_port_calls[1] = 0;
	shim_set_region("internal", rhythm_rom, 0x2000);
	r->d.reset(new ym2608_device(r->cfg, "ym2608", nullptr, clock));
	r->d->device_start();
	r->d->device_reset();
	r->stream = r->d->m_stream;
	return r;
}

void ym_ref_destroy(ym_ref *r) { delete r; }

void ym_ref_advance(ym_ref *r, int64_t t)
{
	for (;;)
	{
		emu_timer *next = nullptr;
		for (auto &tm : r->d->m_timers)
			if (tm->m_enabled && tm->m_expire.m_t2 <= t && (next == nullptr || tm->m_expire.m_t2 < next->m_expire.m_t2))
				next = tm.get();
		if (next == nullptr)
			break;
		shim_machine().m_time = next->m_expire;
		next->m_enabled = false;
		next->m_cb(next->m_param);
	}
	shim_machine().m_time = attotime(t);
}

void ym_ref_reset(ym_ref *r) { r->d->device_reset(); }
void ym_ref_write(ym_ref *r, int offset, uint8_t data) { r->d->write(offset, data); }
uint8_t ym_ref_read(ym_ref *r, int offset) { return r->d->read(offset); }

// the value read(offset) would return now, without its side effects: ports 0 / 1 have none (MAME's own read); port 2
// = ym2608::read_status_hi before its set_reset_status, port 3 = adpcm_b_channel::read / read_ram before they consume
uint8_t ym_ref_peek(ym_ref *r, int offset)
{
	auto &chip = r->d->m_chip;
	auto &fm = chip.m_fm;
	if ((offset & 3) < 2)
		return r->d->read(offset);
	if ((offset & 3) == 2)
	{
		uint8_t status = (fm.m_status & ~0x80 & ~fm.m_regs.status_mask()) & ~(0x04 | 0x08 | 0x20);   // = fm.status()
		uint8_t bs = chip.m_adpcm_b.status();
		if (bs & 0x01) status |= 0x04;
		if (bs & 0x02) status |= 0x08;
		if (bs & 0x04) status |= 0x20;
		status &= ~(chip.m_flag_control & 0x1f);
		if (fm.intf().ymfm_is_busy())
			status |= 0x80;
		return status;
	}
	if ((chip.m_address & 0xff) >= 0x10)
		return 0;
	auto &ch = *chip.m_adpcm_b.m_channel;
	auto &br = chip.m_adpcm_b.m_regs;
	if ((chip.m_address & 0x0f) != 0x08 || br.execute() || br.record() || !br.external())
		return 0;
	uint32_t buf = ch.m_buffer, nib = ch.m_nibbles;
	if (ch.m_curaddress == 0xffffffff)
		while (nib < 4) { buf |= uint32_t(br.cpudata()) << (24 - 4 * nib); nib += 2; }
	return uint8_t(buf >> 24);
}

void ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max)
{
	sound_stream &st = *r->stream;
	st.set_samples(1);
	r->d->sound_stream_update(st);
	for (int o = 0; o < 3; o++)
		out[o] = st.m_value[o][0];
	*max = st.m_max[0];
}

uint32_t ym_ref_stream_rate(ym_ref *r) { return r->stream->m_rate; }
uint32_t ym_ref_outputs(ym_ref *r) { return r->stream->m_outputs; }

void ym_ref_get_state(ym_ref *r, ym_ref_state *s)
{
	memset(s, 0, sizeof(*s));
	auto &chip = r->d->m_chip;
	auto &fm = chip.m_fm;
	auto &regs = fm.m_regs;
	for (int op = 0; op < 24; op++)
	{
		auto &o = *fm.m_operator[op];
		s->phase[op] = o.m_phase;
		s->att[op] = o.m_env_attenuation;
		s->egst[op] = uint8_t(o.m_env_state);
		s->inv[op] = o.m_ssg_inverted;
		s->key[op] = o.m_key_state;
		s->live[op] = o.m_keyon_live;
	}
	for (int ch = 0; ch < 6; ch++)
	{
		auto &c = *fm.m_channel[ch];
		s->fb0[ch] = c.m_feedback[0];
		s->fb1[ch] = c.m_feedback[1];
		s->fbin[ch] = c.m_feedback_in;
	}
	s->env_counter = fm.m_env_counter;
	s->prepare_count = fm.m_prepare_count;
	s->active = fm.m_active_channels;
	s->modified = fm.m_modified_channels;
	s->lfo_counter = regs.m_lfo_counter;
	s->lfo_am = regs.m_lfo_am;
	s->total_clocks = fm.m_total_clocks;
	s->status = fm.m_status;
	s->irq_mask = fm.m_irq_mask;
	s->irq_state = fm.m_irq_state;
	s->timer_running[0] = fm.m_timer_running[0];
	s->timer_running[1] = fm.m_timer_running[1];
	s->clock_prescale = fm.m_clock_prescale;
	for (int i = 0; i < 0x200; i++)
		s->regs[i] = regs.m_regdata[i];
	s->address = chip.m_address;
	s->fm_spo = chip.m_fm_samples_per_output;
	s->fidelity = uint8_t(chip.m_fidelity);
	s->irq_enable = chip.m_irq_enable;
	s->flag_control = chip.m_flag_control;
	s->last_fm[0] = chip.m_last_fm.data[0];
	s->last_fm[1] = chip.m_last_fm.data[1];
	auto &ssg = chip.m_ssg;
	for (int i = 0; i < 16; i++)
		s->sregs[i] = ssg.m_regs.m_regdata[i];
	for (int c = 0; c < 3; c++)
	{
		s->tone_count[c] = ssg.m_tone_count[c];
		s->tone_state[c] = ssg.m_tone_state[c];
	}
	s->env_count = ssg.m_envelope_count;
	s->env_state = ssg.m_envelope_state;
	s->noise_count = ssg.m_noise_count;
	s->noise_state = ssg.m_noise_state;
	s->sampindex = chip.m_ssg_resampler.m_sampindex;
	for (int c = 0; c < 3; c++)
		s->rs_last[c] = chip.m_ssg_resampler.m_last.data[c];
	auto &aa = chip.m_adpcm_a;
	for (int i = 0; i < 0x30; i++)
		s->aregs[i] = aa.m_regs.m_regdata[i];
	for (int c = 0; c < 6; c++)
	{
		auto &ac = *aa.m_channel[c];
		s->a_playing[c] = ac.m_playing;
		s->a_curnibble[c] = ac.m_curnibble;
		s->a_curbyte[c] = ac.m_curbyte;
		s->a_curaddress[c] = ac.m_curaddress;
		s->a_accumulator[c] = ac.m_accumulator;
		s->a_step_index[c] = ac.m_step_index;
	}
	auto &bb = chip.m_adpcm_b;
	for (int i = 0; i < 0x11; i++)
		s->bregs[i] = bb.m_regs.m_regdata[i];
	auto &bc = *bb.m_channel;
	s->b_status = bc.m_status;
	s->b_buffer = bc.m_buffer;
	s->b_nibbles = bc.m_nibbles;
	s->b_position = bc.m_position;
	s->b_curaddress = bc.m_curaddress;
	s->b_accumulator = bc.m_accumulator;
	s->b_output = bc.m_output;
	s->b_prev_output = bc.m_prev_output;
	s->b_adpcm_step = bc.m_adpcm_step;
	ym2608_device *d = r->d.get();
	s->busy_end = d->m_busy_end.m_t2;
	for (int t = 0; t < 2; t++)
	{
		s->tmr_en[t] = d->m_timer[t]->m_enabled ? 1 : 0;
		s->tmr_exp[t] = d->m_timer[t]->m_expire.m_t2;
	}
	s->irq_line = d->m_update_irq.m_state;
	s->irq_calls = d->m_update_irq.m_calls;
}

void ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b)
{
	auto &chip = r->d->m_chip;
	auto &fm = chip.m_fm;
	ym2608_device *d = r->d.get();
	b->status = fm.m_status;
	b->irq_state = fm.m_irq_state;
	b->irq_mask = fm.m_irq_mask;
	b->irq_line = uint8_t(d->m_update_irq.m_state);
	for (int t = 0; t < 2; t++)
	{
		b->timer_running[t] = fm.m_timer_running[t];
		b->tmr_en[t] = d->m_timer[t]->m_enabled ? 1 : 0;
		b->tmr_exp[t] = d->m_timer[t]->m_expire.m_t2;
		b->port[t] = g_port[t];
		b->port_calls[t] = g_port_calls[t];
	}
	b->busy_end = d->m_busy_end.m_t2;
	b->prescale = fm.m_clock_prescale;
	b->address = chip.m_address;
	b->r24 = fm.m_regs.m_regdata[0x24];
	b->r25 = fm.m_regs.m_regdata[0x25];
	b->r26 = fm.m_regs.m_regdata[0x26];
	b->r27 = fm.m_regs.m_regdata[0x27];
	b->total_clocks = fm.m_total_clocks;
	b->irq_enable = chip.m_irq_enable;
	b->flag_control = chip.m_flag_control;
	b->b_status = uint8_t(chip.m_adpcm_b.m_channel->m_status);
	b->sampindex = chip.m_ssg_resampler.m_sampindex;
	b->sreg7 = chip.m_ssg.m_regs.m_regdata[7];
	b->sreg14 = chip.m_ssg.m_regs.m_regdata[14];
	b->sreg15 = chip.m_ssg.m_regs.m_regdata[15];
}
