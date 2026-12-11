// ref_api.cpp -- reference wrapper. Compiled like the MAME / ymfm files (g++ -include shim/opm_access.h -I shim
// -I mame/src/devices/sound -I mame/3rdparty), so it sees MAME's ym2151_device and ymfm's classes exactly as they are,
// with access opened for reading the state. Adapted from ym3526sv/verify/ref_api.cpp (ours).
#include "emu.h"
#include "ymopm.h"
#include "ref_api.h"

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

static uint8_t g_port = 0;
static uint64_t g_port_calls = 0;

std::function<u8(int)> &shim_io_read() { static std::function<u8(int)> f; return f; }
std::function<void(int, u8)> &shim_io_write()
{
	static std::function<void(int, u8)> f = [](int, u8 d) { g_port = d; g_port_calls++; };
	return f;
}

struct ym_ref
{
	machine_config cfg;
	std::unique_ptr<ym2151_device> d;
	sound_stream *stream = nullptr;
};

ym_ref *ym_ref_create(uint32_t clock)
{
	ym_ref *r = new ym_ref;
	shim_clock() = clock;
	shim_machine().m_time = attotime(0);
	g_port = 0;
	g_port_calls = 0;
	r->d.reset(new ym2151_device(r->cfg, "ym2151", nullptr, clock));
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
		// MAME: a one-shot timer is disabled when it fires; the callback may arm it again
		shim_machine().m_time = next->m_expire;
		next->m_enabled = false;
		next->m_cb(next->m_param);
	}
	shim_machine().m_time = attotime(t);
}

void ym_ref_reset(ym_ref *r) { r->d->device_reset(); }

void ym_ref_ic(ym_ref *r, int state) { r->d->reset_w(state); }

void ym_ref_write(ym_ref *r, int offset, uint8_t data) { r->d->write(offset, data); }

uint8_t ym_ref_read(ym_ref *r, int offset) { return r->d->read(offset); }

void ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max, float *f)
{
	sound_stream &st = *r->stream;
	st.set_samples(1);
	r->d->sound_stream_update(st);
	for (int o = 0; o < 2; o++)
	{
		out[o] = st.m_value[o][0];
		f[o] = st.m_float[o][0];
	}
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
	for (int op = 0; op < 32; op++)
	{
		auto &o = *fm.m_operator[op];
		s->phase[op] = o.m_phase;
		s->att[op] = o.m_env_attenuation;
		s->egst[op] = uint8_t(o.m_env_state);
		s->key[op] = o.m_key_state;
		s->live[op] = o.m_keyon_live;
		s->c_phase_step[op] = o.m_cache.phase_step;
		s->c_total_level[op] = o.m_cache.total_level;
		s->c_block_freq[op] = o.m_cache.block_freq;
		s->c_multiple[op] = o.m_cache.multiple;
		s->c_eg_sustain[op] = o.m_cache.eg_sustain;
		s->c_detune[op] = o.m_cache.detune;
		for (int k = 0; k < 6; k++)
			s->c_eg_rate[op][k] = o.m_cache.eg_rate[k];
	}
	for (int ch = 0; ch < 8; ch++)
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
	s->lfo_counter = regs.m_lfo_counter;
	s->noise_lfsr = regs.m_noise_lfsr;
	s->noise_counter = regs.m_noise_counter;
	s->noise_state = regs.m_noise_state;
	s->noise_lfo = regs.m_noise_lfo;
	s->lfo_am = regs.m_lfo_am;
	for (int i = 0; i < 0x100; i++)
		s->regs[i] = regs.m_regdata[i];
	for (int i = 0; i < 256; i++)
	{
		s->nwave_full[i] = uint16_t(regs.m_lfo_waveform[3][i]);
		s->nwave[i] = uint8_t(regs.m_lfo_waveform[3][i] & 0xff);
	}
	s->address = chip.m_address;
	ym2151_device *d = r->d.get();
	s->reset_state = d->m_reset_state;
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
	ym2151_device *d = r->d.get();
	b->status = fm.m_status;
	b->irq_state = fm.m_irq_state;
	b->irq_line = uint8_t(d->m_update_irq.m_state);
	for (int t = 0; t < 2; t++)
	{
		b->timer_running[t] = fm.m_timer_running[t];
		b->tmr_en[t] = d->m_timer[t]->m_enabled ? 1 : 0;
		b->tmr_exp[t] = d->m_timer[t]->m_expire.m_t2;
	}
	b->busy_end = d->m_busy_end.m_t2;
	b->r10 = fm.m_regs.m_regdata[0x10];
	b->r11 = fm.m_regs.m_regdata[0x11];
	b->r12 = fm.m_regs.m_regdata[0x12];
	b->r14 = fm.m_regs.m_regdata[0x14];
	b->total_clocks = fm.m_total_clocks;
	b->address = chip.m_address;
	b->reset_state = d->m_reset_state;
	b->port = g_port;
	b->port_calls = g_port_calls;
}
