// ref_api.cpp -- reference wrapper. Compiled like the MAME / ymfm files (g++ -include shim/opl_access.h -I shim
// -I mame/src/devices/sound -I mame/3rdparty), so it sees MAME's ym3526_device / ym3812_device / y8950_device and
// ymfm's classes exactly as they are, with access opened for reading the state.
#include "emu.h"
#include "ymopl.h"
#include "ref_api.h"

std::map<std::string, const u8 *> &shim_regions()
{
	static std::map<std::string, const u8 *> regions;
	return regions;
}

running_machine &shim_machine()
{
	static running_machine machine;
	return machine;
}

u32 &shim_clock()
{
	static u32 clock = 0;
	return clock;
}

std::function<u8(int)> &shim_io_read() { static std::function<u8(int)> f; return f; }
std::function<void(int, u8)> &shim_io_write() { static std::function<void(int, u8)> f; return f; }
std::function<u8(offs_t)> &shim_rom_read() { static std::function<u8(offs_t)> f; return f; }
std::function<void(offs_t, u8)> &shim_rom_write() { static std::function<void(offs_t, u8)> f; return f; }

struct ym_ref
{
	machine_config cfg;
	int type = 0;
	std::unique_ptr<ym3526_device> d0;
	std::unique_ptr<ym3812_device> d1;
	std::unique_ptr<y8950_device> d2;
	device_t *dev = nullptr;
	ym_generic_device *gen = nullptr;
	sound_stream *stream = nullptr;
};

ym_ref *ym_ref_create(int type, uint32_t clock)
{
	ym_ref *r = new ym_ref;
	r->type = type;
	shim_clock() = clock;
	shim_machine().m_time = attotime(0);
	if (type == 0)
	{
		r->d0.reset(new ym3526_device(r->cfg, "ym3526", nullptr, clock));
		r->dev = r->d0.get(); r->gen = r->d0.get();
		r->d0->device_start(); r->d0->device_reset();
		r->stream = r->d0->m_stream;
	}
	else if (type == 1)
	{
		r->d1.reset(new ym3812_device(r->cfg, "ym3812", nullptr, clock));
		r->dev = r->d1.get(); r->gen = r->d1.get();
		r->d1->device_start(); r->d1->device_reset();
		r->stream = r->d1->m_stream;
	}
	else
	{
		r->d2.reset(new y8950_device(r->cfg, "y8950", nullptr, clock));
		r->dev = r->d2.get(); r->gen = r->d2.get();
		r->d2->device_start(); r->d2->device_reset();
		r->stream = r->d2->m_stream;
	}
	return r;
}

void ym_ref_destroy(ym_ref *r) { delete r; }

void ym_ref_set_hooks(std::function<uint8_t(int)> io_rd, std::function<void(int, uint8_t)> io_wr,
                      std::function<uint8_t(uint32_t)> mem_rd, std::function<void(uint32_t, uint8_t)> mem_wr)
{
	shim_io_read() = io_rd;
	shim_io_write() = io_wr;
	shim_rom_read() = mem_rd;
	shim_rom_write() = mem_wr;
}

void ym_ref_advance(ym_ref *r, int64_t t)
{
	for (;;)
	{
		emu_timer *next = nullptr;
		for (auto &tm : r->dev->m_timers)
			if (tm->m_enabled && tm->m_expire.m_t2 <= t && (next == nullptr || tm->m_expire.m_t2 < next->m_expire.m_t2))
				next = tm.get();
		if (next == nullptr)
			break;
		// MAME: a one-shot timer is disabled when it fires; the callback may arm it again
		shim_machine().m_time = next->m_expire;
		next->m_enabled = false;
		next->m_cb(next->m_param);
	}
	shim_machine().m_time = attotime(t);
}

void ym_ref_reset(ym_ref *r) { r->dev->device_reset(); }

void ym_ref_write(ym_ref *r, int offset, uint8_t data) { r->gen->write(offset, data); }

uint8_t ym_ref_read(ym_ref *r, int offset) { return r->gen->read(offset); }

void ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max, float *f)
{
	sound_stream &st = *r->stream;
	st.set_samples(1);
	if (r->type == 0) r->d0->sound_stream_update(st);
	else if (r->type == 1) r->d1->sound_stream_update(st);
	else r->d2->sound_stream_update(st);
	*out = st.m_value[0][0];
	*max = st.m_max[0];
	*f = st.m_float[0][0];
}

uint32_t ym_ref_stream_rate(ym_ref *r) { return r->stream->m_rate; }
uint32_t ym_ref_outputs(ym_ref *r) { return r->stream->m_outputs; }

template <class Chip> static void get_fm(Chip &chip, ym_ref_state *s)
{
	auto &fm = chip.m_fm;
	auto &regs = fm.m_regs;
	for (int op = 0; op < 18; op++)
	{
		auto &o = *fm.m_operator[op];
		s->phase[op] = o.m_phase;
		s->att[op] = o.m_env_attenuation;
		s->egst[op] = uint8_t(o.m_env_state);
		s->key[op] = o.m_key_state;
		s->live[op] = o.m_keyon_live;
		s->ssginv[op] = o.m_ssg_inverted;
		s->c_phase_step[op] = o.m_cache.phase_step;
		s->c_total_level[op] = o.m_cache.total_level;
		s->c_block_freq[op] = o.m_cache.block_freq;
		s->c_multiple[op] = o.m_cache.multiple;
		s->c_eg_sustain[op] = o.m_cache.eg_sustain;
		for (int k = 0; k < 6; k++)
			s->c_eg_rate[op][k] = o.m_cache.eg_rate[k];
		s->c_waveform[op] = 0;
		for (int w = 0; w < int(sizeof(regs.m_waveform) / sizeof(regs.m_waveform[0])); w++)
			if (o.m_cache.waveform == &regs.m_waveform[w][0])
				s->c_waveform[op] = w;
	}
	for (int ch = 0; ch < 9; ch++)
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
	s->total_clocks = fm.m_total_clocks;
	s->status = fm.m_status;
	s->irq_mask = fm.m_irq_mask;
	s->irq_state = fm.m_irq_state;
	s->timer_running[0] = fm.m_timer_running[0];
	s->timer_running[1] = fm.m_timer_running[1];
	s->clock_prescale = fm.m_clock_prescale;
	s->am_counter = regs.m_lfo_am_counter;
	s->pm_counter = regs.m_lfo_pm_counter;
	s->noise = regs.m_noise_lfsr;
	s->lfo_am = regs.m_lfo_am;
	for (int i = 0; i < 0x100; i++)
		s->regs[i] = regs.m_regdata[i];
	s->address = chip.m_address;
}

void ym_ref_get_state(ym_ref *r, ym_ref_state *s)
{
	memset(s, 0, sizeof(*s));
	if (r->type == 0) get_fm(r->d0->m_chip, s);
	else if (r->type == 1) get_fm(r->d1->m_chip, s);
	else
	{
		auto &chip = r->d2->m_chip;
		get_fm(chip, s);
		s->io_ddr = chip.m_io_ddr;
		auto &ch = *chip.m_adpcm_b.m_channel;
		s->ab_status = ch.m_status;
		s->ab_buffer = ch.m_buffer;
		s->ab_nibbles = ch.m_nibbles;
		s->ab_position = ch.m_position;
		s->ab_curaddress = ch.m_curaddress;
		s->ab_accumulator = ch.m_accumulator;
		s->ab_output = ch.m_output;
		s->ab_prev_output = ch.m_prev_output;
		s->ab_adpcm_step = ch.m_adpcm_step;
		for (int i = 0; i < 0x11; i++)
			s->ab_regs[i] = chip.m_adpcm_b.m_regs.m_regdata[i];
	}
	ym_generic_device *g = r->gen;
	for (int t = 0; t < 2; t++)
	{
		s->tmr_en[t] = g->m_timer[t]->m_enabled ? 1 : 0;
		s->tmr_exp[t] = g->m_timer[t]->m_expire.m_t2;
	}
	s->irq_line = g->m_update_irq.m_state;
	s->irq_calls = g->m_update_irq.m_calls;
}

template <class Chip> static void get_bus(Chip &chip, ym_generic_device *g, ym_ref_bus_state *b)
{
	auto &fm = chip.m_fm;
	b->status = fm.m_status;
	b->irq_state = fm.m_irq_state;
	b->irq_line = uint8_t(g->m_update_irq.m_state);
	for (int t = 0; t < 2; t++)
	{
		b->timer_running[t] = fm.m_timer_running[t];
		b->tmr_en[t] = g->m_timer[t]->m_enabled ? 1 : 0;
		b->tmr_exp[t] = g->m_timer[t]->m_expire.m_t2;
	}
	b->r02 = fm.m_regs.m_regdata[2];
	b->r03 = fm.m_regs.m_regdata[3];
	b->r04 = fm.m_regs.m_regdata[4];
	b->total_clocks = fm.m_total_clocks;
	b->address = chip.m_address;
}

void ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b)
{
	if (r->type == 0) get_bus(r->d0->m_chip, r->gen, b);
	else if (r->type == 1) get_bus(r->d1->m_chip, r->gen, b);
	else get_bus(r->d2->m_chip, r->gen, b);
}

// ---------------------------------------------------------------- Y8950 (type 2) only
void ym_ref_get_ab(ym_ref *r, ym_ref_ab_state *a)
{
	auto &chip = r->d2->m_chip;
	auto &ch = *chip.m_adpcm_b.m_channel;
	a->status = ch.m_status;
	a->buffer = ch.m_buffer;
	a->nibbles = ch.m_nibbles;
	a->position = ch.m_position;
	a->curaddress = ch.m_curaddress;
	a->accumulator = ch.m_accumulator;
	a->output = ch.m_output;
	a->prev_output = ch.m_prev_output;
	a->step = ch.m_adpcm_step;
	for (int i = 0; i < 0x11; i++)
		a->regs[i] = chip.m_adpcm_b.m_regs.m_regdata[i];
	a->io_ddr = chip.m_io_ddr;
	a->fm_status = chip.m_fm.m_status;
}

static bool g_peeking = false;
bool ym_ref_peeking() { return g_peeking; }

uint8_t ym_ref_read_y(ym_ref *r, int offset, int mamemap)
{
	if ((offset & 1) == 0 || mamemap)
		return r->gen->read(offset);
	auto &chip = r->d2->update_streams();
	if (chip.m_address == 0x0f)
		return uint8_t(chip.m_adpcm_b.read(0x08));
	if (chip.m_address == 0x09)
		return 0xff;
	return chip.read_data();
}

uint8_t ym_ref_peek_y(ym_ref *r, int offset, int mamemap)
{
	auto &chip = r->d2->m_chip;
	auto &ch = *chip.m_adpcm_b.m_channel;
	auto &fm = chip.m_fm;
	ym_generic_device *g = r->gen;
	// save
	uint32_t c_status = ch.m_status, c_buffer = ch.m_buffer, c_nibbles = ch.m_nibbles, c_position = ch.m_position;
	uint32_t c_cur = ch.m_curaddress;
	int32_t c_acc = ch.m_accumulator, c_out = ch.m_output, c_prev = ch.m_prev_output, c_step = ch.m_adpcm_step;
	uint8_t regs[0x11];
	for (int i = 0; i < 0x11; i++) regs[i] = chip.m_adpcm_b.m_regs.m_regdata[i];
	uint8_t f_status = fm.m_status, f_irq = fm.m_irq_state;
	int irq_line = g->m_update_irq.m_state;
	uint64_t irq_calls = g->m_update_irq.m_calls;
	g_peeking = true;
	uint8_t v = ym_ref_read_y(r, offset, mamemap);
	g_peeking = false;
	// restore
	ch.m_status = c_status; ch.m_buffer = c_buffer; ch.m_nibbles = c_nibbles; ch.m_position = c_position;
	ch.m_curaddress = c_cur;
	ch.m_accumulator = c_acc; ch.m_output = c_out; ch.m_prev_output = c_prev; ch.m_adpcm_step = c_step;
	for (int i = 0; i < 0x11; i++) chip.m_adpcm_b.m_regs.m_regdata[i] = regs[i];
	fm.m_status = f_status; fm.m_irq_state = f_irq;
	g->m_update_irq.m_state = irq_line;
	g->m_update_irq.m_calls = irq_calls;
	return v;
}
