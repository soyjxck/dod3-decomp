// A distribution's table (particle.h's d3p_load), with the two entries around a time as the original finds them when the time
// is -0: cut to a whole number it is +0 there, so that what is left over is -0 (d3p_find of particle.h gives +0 then).
#pragma once
#include "d3/particle.h"

namespace w3at {
// A result that is no number, as the PPC makes it: the first operand that is none, else the positive default.
inline float no_number(float a, float b, float c)
{
    uint32_t u = 0x7FC00000;
    if (a != a) memcpy(&u, &a, 4);
    else if (b != b) memcpy(&u, &b, 4);
    else if (c != c) memcpy(&u, &c, 4);
    u |= 0x00400000;
    float r;
    memcpy(&r, &u, 4);
    return r;
}
inline float sub(float a, float b) { const float r = a - b; return __builtin_expect(r != r, 0) ? no_number(a, b, 0.0f) : r; }
inline float mul(float a, float b) { const float r = a * b; return __builtin_expect(r != r, 0) ? no_number(a, b, 0.0f) : r; }
inline float div(float a, float b) { const float r = a / b; return __builtin_expect(r != r, 0) ? no_number(a, b, 0.0f) : r; }
inline float madds(float a, float c, float b)         // a * c + b
{
    const float r = d3p_fmadds(a, c, b);
    return __builtin_expect(r != r, 0) ? no_number(a, b, c) : r;
}
inline d3p_spot find(const d3p_table& t, float time)
{
    float x = mul(sub(time, t.start), t.scale);
    x = x >= 0.0f ? x : 0.0f;
    const uint32_t at = (uint32_t)d3p_fctiwz(x) * t.chunk + 2, to = at + t.chunk;
    const float whole = x < 9223372036854775808.0f ? truncf(x) + 0.0f : 9223372036854775808.0f;
    return { t.data + (at > t.last ? t.last : at) * 4, t.data + (to > t.last ? t.last : to) * 4, sub(x, whole) };
}
// FRawDistribution's value, r being what is left over of the time
inline float between(float left, float a, float b) { return madds(left, sub(b, a), a); }
template <class M> inline float value(const d3p_table& t, float time)
{
    const d3p_spot s = find(t, time);
    return between(s.frac, d3_rf<M>(s.a), d3_rf<M>(s.b));
}
template <class M> inline d3p_v4 value3(const d3p_table& t, float time)
{
    const d3p_spot s = find(t, time);
    const d3p_v4 a = d3p_ld3<M>(s.a), b = d3p_ld3<M>(s.b);
    const d3p_v4 v = d3p_madds(d3p_set1(s.frac), d3p_sub(b, a), a);
    const float x = d3p_x(v), y = d3p_y(v), z = d3p_z(v);
    if (__builtin_expect(x != x || y != y || z != z, 0))
        return d3p_set(between(s.frac, d3p_x(a), d3p_x(b)), between(s.frac, d3p_y(a), d3p_y(b)), between(s.frac, d3p_z(a), d3p_z(b)), 0.0f);
    return v;
}
}  // namespace w3at
