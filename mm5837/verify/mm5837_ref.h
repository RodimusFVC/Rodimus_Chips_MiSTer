// mm5837_ref.h — line-for-line C++ transcription of MAME mm5837_source (src/devices/sound/mm5837.h, copyright-holders:
// Dirk Best, BSD-3-Clause). Independent of rtl/mm5837.sv. Source md5: mm5837.h 68fc8833, mm5837.cpp 6efb0ab5.
// The device wrappers (timer / stream) are omitted: they only call clock() at the VDD-dependent rate.
// NOTE m_shift is a u32 that is never masked (as MAME): the lockstep bench compares its low 17 bits.
// frequency() is carried for the README table (the throw becomes a return of 0).
#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>

typedef uint8_t u8;
typedef uint32_t u32;
#define BIT(x, n) (((x) >> (n)) & 1)

class mm5837_source
{
public:
    mm5837_source() : m_shift(0x1ffff) {}

    void reset() { m_shift = 0x1ffff; }

    u8 clock()
    {
        int tap_14 = BIT(m_shift, 13);
        int tap_17 = BIT(m_shift, 16);
        int zero = (m_shift == 0) ? 1 : 0;

        m_shift <<= 1;
        m_shift |= tap_14 ^ tap_17 ^ zero;

        return BIT(m_shift, 16);
    }

    static u32 frequency(double vdd)
    {
        if (vdd > -6.2 || vdd < -15)
            return 0;   // MAME: emu_fatalerror
        double result = 191.98*vdd*vdd*vdd + 5448.4*vdd*vdd + 43388*vdd + 105347;
        result *= 2;
        result = std::max(result, 100.0);
        return u32(result);
    }

    u32 m_shift;
};
