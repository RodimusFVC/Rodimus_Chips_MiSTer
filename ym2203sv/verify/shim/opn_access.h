// opn_access.h -- forced include (g++ -include) for every translation unit of the reference build.
// Pulls in the standard headers first, then turns private / protected into public so the bench can read the
// internal state of MAME's / ymfm's objects. Every reference TU is compiled with this same header, so all of them
// see the same class definitions. No MAME or ymfm source is edited. (Same as ym2413sv/verify/shim/opll_access.h.)
#ifndef OPN_ACCESS_H
#define OPN_ACCESS_H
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
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#define private public
#define protected public
#endif
