// msm_access.h -- forced include (g++ -include) for every translation unit of the reference build.
// Pulls in the standard headers first, then turns private / protected into public so the bench can read the
// internal state of MAME's msm5232_device. No MAME source is edited.
#ifndef MSM_ACCESS_H
#define MSM_ACCESS_H
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#define private public
#define protected public
#endif
