// SPDX-License-Identifier: LGPL-2.1-or-later
// SPDX-FileCopyrightText: 2026 Jinyu Yang
//
// onze::dmath: our own transcendental functions.
//
// The system libm is not stable, even for one executable: C runtimes pick FMA or
// non-FMA code by CPU at run time, and an OS update can replace the library. All
// simulation code calls these functions instead; they use plain IEEE-754 double
// operations.
//
// Two kinds of function, with different guarantees (core/fp.h):
//
//   - Declared without a body (sin ... erf, ticks_ceil): defined in dmath.cpp and
//     compiled with the core's flags. Every caller gets the same bits on every run
//     of one build of the core, whatever flags the caller's own file has.
//   - ONZE_FP_INLINE (sqrt, hypot, wrap, radians, degrees): they are in the inner
//     loops of the core, so they stay in the header. They give the core's bits only
//     in a file that is compiled with the core's flags: the core, and the CMake
//     targets that link onze_core. A host file with other flags (/fp:fast,
//     -ffp-contract=fast) runs them with its own arithmetic: there x * x + y * y
//     may become one fused operation, and hypot may differ in the last bit. The
//     core does not read a host's result, so a match does not change. A host must
//     not expect its own call to equal the engine's value. If a host ever needs
//     that, the function moves into dmath.cpp.
//
// sin, cos, atan, atan2, exp and log come from fdlibm (Sun Microsystems), through
// musl libc. asin, acos, pow and erf are our own code and do not have fdlibm's
// error bounds. See dmath.cpp for the license notices and the changes.
//
// sqrt, fabs, floor, ceil, remainder, ldexp and frexp are exact under IEEE 754, so
// the std versions may stay.

#pragma once

#include <cmath>

#include "onze/core/fp.h"

namespace onze::dmath {

double sin(double x);
double cos(double x);
double atan(double x);
double atan2(double y, double x);
double asin(double x);
double acos(double x);
double exp(double x);
double log(double x);
double pow(double x, double y);  // x > 0, or x == 0 with y > 0
double erf(double x);

ONZE_FP_INLINE double sqrt(double x) { return std::sqrt(x); }
ONZE_FP_INLINE double hypot(double x, double y) { return std::sqrt(x * x + y * y); }
ONZE_FP_INLINE double hypot(double x, double y, double z) {
  return std::sqrt(x * x + y * y + z * z);
}

// Angle to [-pi, pi] (IEEE remainder, exact).
ONZE_FP_INLINE double wrap(double a) { return std::remainder(a, 6.283185307179586476925286766559); }
ONZE_FP_INLINE double radians(double deg) { return deg * (3.14159265358979323846 / 180.0); }
ONZE_FP_INLINE double degrees(double rad) { return rad * (180.0 / 3.14159265358979323846); }

// Guarded tick form: ceil(60*x - 1e-9), in double.
int ticks_ceil(double seconds);

}  // namespace onze::dmath
