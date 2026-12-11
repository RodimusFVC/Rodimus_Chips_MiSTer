#!/usr/bin/env python3
# gen_ref.py <mame dir> <out header> -- builds the reference model header from MAME's own namco.cpp / namco.h.
#
# Nothing of the device's behaviour is retyped. Cut out by pattern and pasted verbatim:
#   namco.cpp: INTERNAL_RATE, namco_audio_device<>::device_clock_changed / waveform_r / namco_update_one,
#              namco_cus30_device::cus30_w / cus30_r / sound_stream_update
#   namco.h:   MAX_VOICES / MAX_VOLUME / MIX_RES, struct sound_channel, waveform_position, the state members
# Hand-written is only the shim (SHIM_HEAD / SHIM_MID): MAME's types and macros, a one-sample sound_stream that sums
# add_int() values per output (all calls use MIX_RES, so the sum is in 1/MIX_RES steps of full scale), the waveform
# data space as the 256-byte wave RAM, and the class shells. device_start's effect (voices reset, regs zeroed, sound
# enabled) is the shell's constructor; set_clock() calls the verbatim device_clock_changed().
#
# usage: python3 -B -I gen_ref.py verify/mame verify/ref_cus30.h
import hashlib, os, re, sys

mame, out = sys.argv[1], sys.argv[2]
paths = {k: os.path.join(mame, k) for k in ('namco.cpp', 'namco.h')}
src = {k: open(p).read() for k, p in paths.items()}
md5 = {k: hashlib.md5(open(p, 'rb').read()).hexdigest() for k, p in paths.items()}

def func(text, qual, name):
    """the whole definition of qual::name (with a preceding template line if any), verbatim"""
    m = re.search(r'^(template <[^\n]*>\n)?[^\n]*\b' + re.escape(qual) + r'::' + name + r'\([^\n]*\)[^\n]*\n\{\n', text, re.M)
    assert m, (qual, name)
    i, depth = m.end(), 1
    while depth:
        c = text[i]
        depth += c == '{'
        depth -= c == '}'
        i += 1
    assert text[i] == '\n'
    return text[m.start():i + 1]

def line(text, pat):
    m = re.findall(r'^[^\n]*' + pat + r'[^\n]*$', text, re.M)
    assert len(m) == 1, (pat, m)
    return m[0].strip()

cpp, h = src['namco.cpp'], src['namco.h']
AUD = 'namco_audio_device<Voices, Packed>'
verb_cpp = [line(cpp, r'static constexpr uint32_t INTERNAL_RATE'),
            func(cpp, AUD, 'device_clock_changed'),
            func(cpp, AUD, 'waveform_r'),
            func(cpp, AUD, 'namco_update_one'),
            func(cpp, 'namco_cus30_device', 'cus30_w'),
            func(cpp, 'namco_cus30_device', 'cus30_r'),
            func(cpp, 'namco_cus30_device', 'sound_stream_update')]
m = re.search(r'^\tstruct sound_channel\n\t\{\n.*?^\t\};\n', h, re.S | re.M)
assert m
verb_h_struct = m.group(0)
verb_h_lines = [line(h, r'static inline constexpr unsigned MAX_VOICES'),
                line(h, r'static inline constexpr unsigned MAX_VOLUME'),
                line(h, r'static inline constexpr int32_t MIX_RES'),
                line(h, r'uint8_t waveform_position\(int n\) const'),
                line(h, r'sound_channel m_channel_list\[MAX_VOICES\];'),
                line(h, r'bool m_sound_enable;'),
                line(h, r'sound_stream \*m_stream;'),
                line(h, r'int32_t m_namco_clock;'),
                line(h, r'int32_t m_sample_rate;'),
                line(h, r'int32_t m_f_fracbits;'),
                line(h, r'std::unique_ptr<uint8_t\[\]> m_soundregs;'),
                line(h, r'bool m_stereo; // set to indicate stereo')]

SHIM_HEAD = r'''#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <cstdio>
#include <cstdlib>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32; typedef uint32_t offs_t;
#define logerror(...)   do { } while (0)
#define LOGSTREAM(...)  do { } while (0)
template <typename T> constexpr int BIT(T x, int n) { return (x >> n) & 1; }

struct sound_stream {                   // one output sample per update; add_int() values summed per output
	int32_t acc[2] = { 0, 0 };
	int samples() const { return 1; }
	void add_int(int output, int, int32_t v, int32_t range)
	{
		if (range != 1024) { fprintf(stderr, "ref: unexpected add_int range %d\n", range); exit(3); }
		acc[output] += v;
	}
	void update() { }
	void set_sample_rate(int) { }
};
struct machine_shim { const char *describe_context() const { return ""; } };
struct wave_cache {                     // memory_access<8,0,0,BIG>::cache on the wave RAM
	uint8_t *ram = nullptr;
	uint8_t read_byte(offs_t a) { return ram[a & 0xff]; }
};

template <unsigned Voices, bool Packed>
class namco_audio_device {
public:
'''

SHIM_MID = r'''
	wave_cache m_data;
	uint32_t m_clock = 0;
	uint32_t clock() const { return m_clock; }
	machine_shim machine() const { return machine_shim(); }
	void device_clock_changed();
	int waveform_r(uint16_t pos);
	uint32_t namco_update_one(sound_stream &stream, int output, uint16_t select, int volume, uint32_t counter, uint32_t freq);
};

class namco_cus30_device : public namco_audio_device<8, true> {
public:
'''

SHIM_TAIL = r'''	uint8_t m_waveram[256];
	sound_stream m_strm;
	namco_cus30_device(bool stereo, uint32_t clk)   // = constructor + device_start
	{
		m_stereo = stereo;
		m_stream = &m_strm;
		memset(m_waveram, 0, sizeof(m_waveram));
		m_data.ram = m_waveram;
		m_sound_enable = true;
		m_soundregs = std::make_unique<uint8_t[]>(0x40);
		memset(m_soundregs.get(), 0, 0x40);
		m_clock = clk;
		device_clock_changed();
	}
	void cus30_w(offs_t offset, uint8_t data);
	uint8_t cus30_r(offs_t offset);
	void sound_stream_update(sound_stream &stream);
	void step(int32_t &l, int32_t &r)    // one output sample
	{
		m_strm.acc[0] = m_strm.acc[1] = 0;
		sound_stream_update(m_strm);
		l = m_strm.acc[0];
		r = m_strm.acc[1];
	}
};
'''

with open(out, 'w') as f:
    f.write('// GENERATED by gen_ref.py from MAME\'s namco.cpp / namco.h -- do not edit; rerun gen_ref.py.\n')
    f.write('// MAME source: license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Aaron Giles.\n')
    f.write('// md5 namco.cpp %s namco.h %s\n' % (md5['namco.cpp'], md5['namco.h']))
    f.write('// Everything between the VERBATIM markers is MAME\'s text. Around it: the shim.\n')
    f.write(SHIM_HEAD)
    f.write('// ---- VERBATIM namco.h ----\n')
    for l in verb_h_lines[:3]: f.write('\t' + l + '\n')
    f.write(verb_h_struct)
    for l in verb_h_lines[3:11]: f.write('\t' + l + '\n')
    f.write('// ---- END VERBATIM ----\n')
    f.write(SHIM_MID)
    f.write('// ---- VERBATIM namco.h ----\n\t' + verb_h_lines[11] + '\n// ---- END VERBATIM ----\n')
    f.write(SHIM_TAIL)
    f.write('\n// ---- VERBATIM namco.cpp ----\n')
    f.write(verb_cpp[0] + '\n\n')
    for b in verb_cpp[1:]: f.write(b + '\n')
    f.write('// ---- END VERBATIM ----\n')
print('wrote', out)
