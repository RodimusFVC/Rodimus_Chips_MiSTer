// stand-in for MAME's corefloat.h: only DEGREE_TO_RADIAN is used by ppu2c0x.cpp
#pragma once
#include <cmath>
template <typename T> constexpr T DEGREE_TO_RADIAN(T d) { return d * T(3.14159265358979323846) / T(180); }
