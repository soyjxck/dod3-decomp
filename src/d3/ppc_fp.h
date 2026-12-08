/*
 * Single-precision steps as the lifted code computes them, in two sets with one interface, for a body written once as
 * a template over them:
 *   fp::Fast: the host's float steps (fused steps through d3v::fma1), for numbers.
 *   fp::Ppc:  the same, with the lifter's NaN rules (ppu_fp_bin_nan / ppu_fmadd_nan): the first operand that is a NaN
 *             (A then B for a binary step; A, B, then C for A*C +- B), made quiet and never negated; a NaN made from
 *             numbers (inf - inf, 0 * inf) is the positive default.
 * A body runs Fast and, when a result it keeps comes out NaN (rare: a NaN went in), runs again with Ppc so the bits
 * match the original's.
 */
#pragma once
#include "d3/vec3_exact.h"
#include <math.h>
#include <string.h>

namespace fp {
struct Fast {
    static float add(float a, float b) { return a + b; }
    static float sub(float a, float b) { return a - b; }
    static float mul(float a, float c) { return a * c; }
    static float div(float a, float b) { return a / b; }
    static float madd(float a, float c, float b) { return d3v::fma1(a, c, b); }
    static float msub(float a, float c, float b) { return d3v::fma1(a, c, -b); }
    static float nmsub(float a, float c, float b) { return -d3v::fma1(a, c, -b); }
    static float nmadd(float a, float c, float b) { return -d3v::fma1(a, c, b); }
    static float sqrt(float a) { return sqrtf(a); }
};

struct Ppc {
    static bool nan(float x) { return x != x; }
    static float quiet(float x)
    {
        uint32_t u;
        memcpy(&u, &x, 4);
        u |= 0x00400000;
        memcpy(&x, &u, 4);
        return x;
    }
    static float made()
    {
        const uint32_t u = 0x7FC00000;
        float x;
        memcpy(&x, &u, 4);
        return x;
    }
    static float bin(float a, float b, float r)
    {
        if (!nan(r)) return r;
        if (nan(a)) return quiet(a);
        if (nan(b)) return quiet(b);
        return made();
    }
    static float fused(float a, float c, float b, float r)
    {
        if (!nan(r)) return r;
        if (nan(a)) return quiet(a);
        if (nan(b)) return quiet(b);
        if (nan(c)) return quiet(c);
        return made();
    }
    static float add(float a, float b) { return bin(a, b, a + b); }
    static float sub(float a, float b) { return bin(a, b, a - b); }
    static float mul(float a, float c) { return bin(a, c, a * c); }
    static float div(float a, float b) { return bin(a, b, a / b); }
    static float madd(float a, float c, float b) { return fused(a, c, b, d3v::fma1(a, c, b)); }
    static float msub(float a, float c, float b) { return fused(a, c, b, d3v::fma1(a, c, -b)); }
    static float nmsub(float a, float c, float b)
    {
        const float r = d3v::fma1(a, c, -b);
        return nan(r) ? fused(a, c, b, r) : -r;
    }
    static float nmadd(float a, float c, float b)
    {
        const float r = d3v::fma1(a, c, b);
        return nan(r) ? fused(a, c, b, r) : -r;
    }
    static float sqrt(float a) { return sqrtf(a); }    // the lifted fsqrts is the host's sqrt, NaNs and all
};

// fsel: a when the test is not below 0 (-0 included), else b; a NaN test gives b.
inline float sel(float test, float a, float b) { return test >= 0.0f ? a : b; }
}  // namespace fp
