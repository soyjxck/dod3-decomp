// powf as the game has it (00A8BE80): exp2(log2(x) * y), each by a short polynomial, all in single precision (00A8C3BC,
// 00A8C448). The constants are loaded from where the game keeps them.
#pragma once
#include "d3/vec3_exact.h"

namespace game_powf {
using d3v::fma1;

inline uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
inline float real(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
inline int32_t whole(float v)           // fctiwz
{
    if (!(v > -2147483648.0f)) return (int32_t)0x80000000u;
    if (v >= 2147483648.0f) return 0x7FFFFFFF;
    return (int32_t)v;
}

template <class M> inline float log2(float x)
{
    enum : uint32_t { k = 0x019791F0 };
    const uint32_t b = bits(x);
    const int32_t e = (int32_t)(b >> 23 & 0xFF) - 127;
    const float m = real(b - ((uint32_t)e << 23)) - d3_rf<M>(k);
    const float lo = fma1(m, fma1(m, d3_rf<M>(k + 4), -d3_rf<M>(k + 8)), d3_rf<M>(k + 12));
    float hi = fma1(m, d3_rf<M>(k + 16), d3_rf<M>(k + 20));
    hi = fma1(m, hi, -d3_rf<M>(k + 24));
    hi = fma1(m, hi, d3_rf<M>(k + 28));
    hi = fma1(m, hi, -d3_rf<M>(k + 32));
    const float m2 = m * m;
    return fma1(m, lo, m2 * m2 * hi) + (float)e;
}

template <class M> inline float exp2(float x)
{
    enum : uint32_t { k = 0x01979214 };
    const int32_t i = whole(x + real(0x3F7FFFFFu & ~(uint32_t)((int32_t)bits(x) >> 31)));
    const float f = ((float)i - x) * d3_rf<M>(k), c = d3_rf<M>(k + 12);
    const float lo = fma1(f, fma1(f, fma1(f, d3_rf<M>(k + 4), d3_rf<M>(k + 8)), -c), c);
    const float hi = fma1(f, fma1(f, fma1(f, d3_rf<M>(k + 16), d3_rf<M>(k + 20)), -d3_rf<M>(k + 24)), d3_rf<M>(k + 28));
    const float f2 = f * f, r = fma1(f2 * f2, hi, lo);
    const uint32_t e = (bits(r) >> 23) + (uint32_t)i;
    if (e > 0xFF) return real((uint32_t)((int32_t)~e >> 31) & 0x7F800000u);      // too small or too large
    return r * real(((uint32_t)i + 127u) << 23);
}

template <class M> inline float powf(float x, double y) { return exp2<M>((float)((double)log2<M>(x) * y)); }
}  // namespace game_powf
