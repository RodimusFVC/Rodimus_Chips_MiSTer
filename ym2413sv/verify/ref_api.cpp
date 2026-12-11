// ref_api.cpp -- reference wrapper. Compiled like the MAME / ymfm files (g++ -include shim/opll_access.h -I shim
// -I mame/src/devices/sound -I mame/3rdparty), so it sees MAME's ym2413_device and ymfm's classes exactly as they
// are, with access opened for reading the state.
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

struct ym_ref
{
	machine_config cfg;
	std::unique_ptr<ym2413_device> dev;
};

ym_ref *ym_ref_create(uint32_t clock, const uint8_t *instruments)
{
	ym_ref *r = new ym_ref;
	shim_set_region("internal", instruments);
	r->dev.reset(new ym2413_device(r->cfg, "ym2413", nullptr, clock));
	r->dev->device_start();
	r->dev->device_reset();
	return r;
}

void ym_ref_destroy(ym_ref *r) { delete r; }

void ym_ref_reset(ym_ref *r) { r->dev->device_reset(); }

void ym_ref_write(ym_ref *r, int offset, uint8_t data) { r->dev->write(offset, data); }

void ym_ref_sample(ym_ref *r, int32_t out[2], int32_t max[2], float f[2])
{
	sound_stream &st = *r->dev->m_stream;
	st.set_samples(1);
	r->dev->sound_stream_update(st);
	for (int o = 0; o < 2; o++)
	{
		out[o] = st.m_value[o][0];
		max[o] = st.m_max[o];
		f[o] = st.m_float[o][0];
	}
}

uint32_t ym_ref_stream_rate(ym_ref *r) { return r->dev->m_stream->m_rate; }
uint32_t ym_ref_outputs(ym_ref *r) { return r->dev->m_stream->m_outputs; }

const uint8_t *ym_ref_ymfm_default_instruments() { return ymfm::ym2413::s_default_instruments; }

void ym_ref_get_state(ym_ref *r, ym_ref_state *s)
{
	auto &chip = r->dev->m_chip;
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
		s->c_waveform[op] = (o.m_cache.waveform == &regs.m_waveform[1][0]) ? 1 : 0;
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
	s->clock_prescale = fm.m_clock_prescale;
	s->am_counter = regs.m_lfo_am_counter;
	s->pm_counter = regs.m_lfo_pm_counter;
	s->noise = regs.m_noise_lfsr;
	s->lfo_am = regs.m_lfo_am;
	for (int i = 0; i < 0x40; i++)
		s->regs[i] = regs.m_regdata[i];
	for (int i = 0; i < 0x90; i++)
		s->instdata[i] = regs.m_instdata[i];
	s->address = chip.m_address;
}
