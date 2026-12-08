/*
 * The lifted code's floating-point steps on double registers (tools/ppu_lifter.py's ppu_fmuls, ppu_fmadds_core,
 * ppu_f2i32 ...), for a body whose inputs are double registers rather than loaded floats: the arithmetic in double,
 * single forms rounded once to float, and NaNs by the PPC's rules (the first NaN operand made quiet, A then B for a
 * binary step and A, B, C for a fused one; a NaN made from numbers is the positive default).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace ppud {
inline double quiet(double x)
{
    uint64_t u;
    memcpy(&u, &x, 8);
    u |= 0x0008000000000000ull;
    memcpy(&x, &u, 8);
    return x;
}
inline double default_nan()
{
    const uint64_t u = 0x7FF8000000000000ull;
    double x;
    memcpy(&x, &u, 8);
    return x;
}
inline double single(double r) { return (double)(float)r; }
inline double bin_nan(double a, double b) { return a != a ? quiet(a) : b != b ? quiet(b) : default_nan(); }
inline double muls(double a, double b) { const double r = a * b; return single(r != r ? bin_nan(a, b) : r); }
inline double adds(double a, double b) { const double r = a + b; return single(r != r ? bin_nan(a, b) : r); }
inline double subs(double a, double b) { const double r = a - b; return single(r != r ? bin_nan(a, b) : r); }
inline double divs(double a, double b) { const double r = a / b; return single(r != r ? bin_nan(a, b) : r); }
// The single fused forms: (neg_res ? -1 : 1) * (a*c + (neg_b ? -b : b)), rounded once.
inline double fused(double a, double c, double b, bool neg_b, bool neg_res)
{
    const double r = fma(a, c, neg_b ? -b : b);
    if (r != r) return single(a != a ? quiet(a) : b != b ? quiet(b) : c != c ? quiet(c) : default_nan());
    return single(neg_res ? -r : r);
}
inline double madds(double a, double c, double b) { return fused(a, c, b, false, false); }
inline double msubs(double a, double c, double b) { return fused(a, c, b, true, false); }
// fctiwz: truncate, saturate, NaN to INT_MIN.
inline int32_t f2i32(double v)
{
    if (v != v) return INT32_MIN;
    const double t = trunc(v);
    return t >= 2147483647.0 ? INT32_MAX : t <= -2147483648.0 ? INT32_MIN : (int32_t)t;
}
// fctidz: truncate, saturate, NaN to INT64_MIN.
inline int64_t f2i64(double v)
{
    if (v != v) return INT64_MIN;
    const double t = trunc(v);
    return t >= 9223372036854775807.0 ? INT64_MAX : t <= -9223372036854775808.0 ? INT64_MIN : (int64_t)t;
}
}  // namespace ppud
