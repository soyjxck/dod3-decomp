/*
 * 4x4 matrices (four rows) in the engine's vector code, the same bits: the product, the inverse by cofactors (00EDCF08,
 * and 00628F60 has it once more inside) and the determinant (00F34738, scalar). Nothing is stored here.
 *
 * NaNs: the lifted code makes every NaN 7FC00000. These results may hold other ones: v4_fix what is stored, or test
 * with any_nan and hand the call over.
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace matrix4 {
struct M4 { V4 r[4]; };

template <class M> inline M4 load(uint32_t ea) { return { { v4_ld<M>(ea), v4_ld<M>(ea + 16), v4_ld<M>(ea + 32), v4_ld<M>(ea + 48) } }; }
template <class M> inline void store(uint32_t ea, const M4& m)
{
    for (int i = 0; i < 4; i++) v4_st<M>(ea + (uint32_t)i * 16, m.r[i]);
}
inline V4u nan_lanes(const M4& m)
{
    return (V4u)(m.r[0] != m.r[0]) | (V4u)(m.r[1] != m.r[1]) | (V4u)(m.r[2] != m.r[2]) | (V4u)(m.r[3] != m.r[3]);
}

/* a * b; `minus_zero` is what the first product is added to (01A57100) */
inline M4 mul(const M4& a, const M4& b, V4 minus_zero)
{
    M4 d;
    for (int i = 0; i < 4; i++) {
        const V4 r = a.r[i];
        V4 t = v4_madd(V4_SPLAT(r, 0), b.r[0], minus_zero);
        t = v4_madd(V4_SPLAT(r, 1), b.r[1], t);
        t = v4_madd(V4_SPLAT(r, 2), b.r[2], t);
        d.r[i] = v4_madd(V4_SPLAT(r, 3), b.r[3], t);
    }
    return d;
}

/* The inverse. `one`: 1, from the executable where the check changes constants. */
inline M4 inverse(const M4& m, V4 one)
{
    const V4 zero = {};
    const auto pairs = [](V4 a) { return V4_SHUF(a, a, 1, 0, 3, 2); };
    const auto back = [](V4 a) { return V4_SHUF(a, a, 3, 2, 1, 0); };
    const auto half = [](V4 a) { return V4_SHUF(a, a, 2, 3, 0, 1); };
    const V4 p = V4_SHUF(m.r[0], m.r[1], 0, 4, 2, 6), q = V4_SHUF(m.r[2], m.r[3], 0, 4, 2, 6);
    const V4 s = V4_SHUF(m.r[0], m.r[1], 1, 5, 3, 7), t = V4_SHUF(m.r[2], m.r[3], 1, 5, 3, 7);
    const V4 c2 = V4_SHUF(p, q, 0, 1, 4, 5), c0 = V4_SHUF(p, q, 2, 3, 6, 7);        /* columns x and z */
    const V4 c3 = V4_SHUF(t, s, 0, 1, 4, 5), c1 = V4_SHUF(t, s, 2, 3, 6, 7);        /* y and w, rows 2 3 0 1 */
    const V4 c0r = half(c0);
    const V4 zw = v4_madd(c0, c1, zero), yz = v4_madd(c3, c0, zero), yw = v4_madd(half(c3), c1, zero);
    const V4 xz = v4_madd(c2, c0r, zero), xw = v4_madd(c2, c1, zero), xy = v4_madd(c2, c3, zero);

    V4 o0 = v4_nmsub(c3, pairs(zw), zero);
    o0 = v4_madd(c3, back(zw), o0);
    o0 = v4_madd(c1, pairs(yz), o0);
    o0 = v4_nmsub(c1, back(yz), o0);
    o0 = v4_madd(c0r, pairs(yw), o0);
    o0 = v4_nmsub(c0r, back(yw), o0);

    V4 o1 = v4_nmsub(c2, pairs(zw), zero);
    o1 = half(v4_madd(c2, back(zw), o1));
    o1 = v4_nmsub(c0r, pairs(xw), o1);
    o1 = v4_madd(c0r, back(xw), o1);
    o1 = v4_madd(c1, pairs(xz), o1);
    o1 = v4_nmsub(c1, back(xz), o1);

    V4 o2 = v4_madd(c2, pairs(yw), zero);
    o2 = half(v4_nmsub(c2, back(yw), o2));
    o2 = v4_nmsub(c1, pairs(xy), o2);
    o2 = v4_madd(c1, back(xy), o2);
    o2 = v4_madd(c3, pairs(xw), o2);
    o2 = v4_nmsub(c3, back(xw), o2);

    V4 o3 = v4_madd(c2, pairs(yz), zero);
    o3 = half(v4_nmsub(c2, back(yz), o3));
    o3 = v4_madd(c0r, pairs(xy), o3);
    o3 = v4_nmsub(c0r, back(xy), o3);
    o3 = v4_nmsub(c3, pairs(xz), o3);
    o3 = v4_madd(c3, back(xz), o3);

    const V4 d = v4_madd(c2, o0, zero);
    const V4 det = v4_splat((d[0] + d[1]) + (d[2] + d[3]));
    const V4 guess = v4_rcp(det);
    const V4 better = v4_madd(v4_nmsub(det, guess, one), guess, guess);
    const V4 rec = v4_sel(guess, better, (V4u)(better == better));
    return { { v4_madd(o0, rec, zero), v4_madd(o1, rec, zero), v4_madd(o2, rec, zero), v4_madd(o3, rec, zero) } };
}

/* 00EDCF08's: all nine of the upper 3x3 smaller than eps gives zeros with a 1 in the corner. */
inline M4 inverse_or_nothing(const M4& m, V4 one, V4 eps)
{
    const V4u sign = (V4u){} + 0x80000000u;
    const V4u big = (V4u)(v4_andc(m.r[0], sign) >= eps) | (V4u)(v4_andc(m.r[1], sign) >= eps) | (V4u)(v4_andc(m.r[2], sign) >= eps);
    if (!(v4_bits(big) & 7)) return { { V4{}, V4{}, V4{}, (V4){0, 0, 0, 1.0f} } };
    return inverse(m, one);
}

/* 00F34738: the determinant, in scalar steps that round twice. */
inline float determinant(const M4& a)
{
    const auto ms = [](float x, float y, float z) { return d3v::fma1(x, y, -z); };
    float m[16];
    for (int i = 0; i < 16; i++) m[i] = a.r[i >> 2][i & 3];
    const float f5 = ms(m[10], m[15], m[11] * m[14]), f7 = ms(m[2], m[15], m[3] * m[14]), f1 = ms(m[6], m[15], m[7] * m[14]);
    const float f12 = ms(m[2], m[11], m[3] * m[10]), f3 = ms(m[6], m[11], m[7] * m[10]), f4 = ms(m[2], m[7], m[3] * m[6]);
    const float g30 = ms(m[1], f5, m[9] * f7), g5 = ms(m[5], f5, m[9] * f1), g1 = ms(m[1], f1, m[5] * f7), g7 = ms(m[1], f3, m[5] * f12);
    const float h9 = d3v::fma1(m[13], f12, g30), h3 = d3v::fma1(m[13], f3, g5), h1 = d3v::fma1(m[13], f4, g1), h2 = d3v::fma1(m[9], f4, g7);
    return -ms(m[12], h2, d3v::fma1(m[8], h1, ms(m[0], h3, m[4] * h9)));
}
}  // namespace matrix4
