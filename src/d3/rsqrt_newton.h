/*
 * 1/sqrt(x) as the game's code refines it: frsqrte (the lifter's exact 1/sqrt in double) and three Newton steps,
 * y = (one - x*y*y) * (h*y) + y with fnmsubs / fmadds, the constants h (0.5) and one (1.0) loaded from the function's
 * literal pool. Every step as the lifted code computes it (d3/ppu_double.h).
 */
#pragma once
#include "d3/ppu_double.h"
#include <math.h>

namespace rsqrt_newton {
inline double three(double x, double h, double one)
{
    using namespace ppud;
    double y = 1.0 / sqrt(x);
    for (int k = 0; k < 3; k++) y = madds(fused(muls(x, y), y, one, true, true), muls(h, y), y);
    return y;
}
}  // namespace rsqrt_newton
