/*
 * The precomputed light volume: FVolumeLightingSample (36 bytes) to spherical
 * harmonics, with what it is made of (the engine's sine and cosine, RGBE
 * colours, SHBasisFunction), as values in registers.
 *
 * FVolumeLightingSample: +00 position xyz, +0C radius, +10 two directions as
 * two bytes each, +14 +18 +1C three RGBE colours, +20 a flag.
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"
#include <stdint.h>

/* 00EDCC80 (sine) and 00EDCDA8 (cosine) of |x| with the sign put back: the
 * same polynomials, chosen by the octant. Angles below 2^31 * pi/4 only. */
template <class M> static inline float d3_trig_odd(uint32_t k, float r)
{
    float t = r * d3_rf<M>(k);
    t = d3v::fma1(t, r, d3_rf<M>(k + 4));
    t = t * r;
    t = d3v::fma1(t, r, d3_rf<M>(k + 8));
    t = t * r;
    t = d3v::fma1(t, r, d3_rf<M>(k + 12));
    return t * r;
}
template <class M> static inline float d3_trig_even(uint32_t k, float r)
{
    float t = r * d3_rf<M>(k);
    t = d3v::fma1(t, r, d3_rf<M>(k + 4));
    t = t * r;
    t = d3v::fma1(t, r, d3_rf<M>(k + 8));
    t = t * r;
    return d3v::fma1(t, r, d3_rf<M>(k + 12));
}
static inline bool d3_negative(float x)
{
    uint32_t u;
    memcpy(&u, &x, 4);
    return (int32_t)u < 0;
}
template <class M> static inline float d3_sin(float x)
{
    const bool neg = d3_negative(x);
    const float y = (neg ? -x : x) * d3_rf<M>(0x00EDCC58);
    const int32_t n = (int32_t)y;
    float r = y - (float)n;
    if (n & 1) r = d3_rf<M>(0x00EDCC5C) - r;
    float s = (n + 1) & 2 ? d3_trig_even<M>(0x00EDCC60, r) : d3_trig_odd<M>(0x00EDCC70, r);
    if ((n & 7) > 3) s = -s;
    return neg ? -s : s;
}
template <class M> static inline float d3_cos(float x)
{
    const float y = (d3_negative(x) ? -x : x) * d3_rf<M>(0x00EDCD80);
    const int32_t n = (int32_t)y;
    float r = y - (float)n;
    if (n & 1) r = d3_rf<M>(0x00EDCD84) - r;
    const float c = (n + 1) & 2 ? d3_trig_odd<M>(0x00EDCD88, r) : d3_trig_even<M>(0x00EDCD98, r);
    return ((n + 2) & 7) > 3 ? -c : c;
}

/* 00103018, FColor::FromRGBE: exponent, r, g, b. */
template <class M> static inline V4 d3_from_rgbe(uint32_t ea)
{
    const uint32_t c = M::r32(ea);
    const uint32_t e = c >> 24;
    if (!e) return (V4){d3_rf<M>(0x01A0C2F8), d3_rf<M>(0x01A0C2FC), d3_rf<M>(0x01A0C300), d3_rf<M>(0x01A0C304)};
    double base, pow2;
    const uint64_t b = M::r64(0x00103010), p = (uint64_t)(e - 128 + 1023) << 52;
    memcpy(&base, &b, 8);
    memcpy(&pow2, &p, 8);
    const float s = (float)(base * pow2);
    return (V4){(float)(c >> 16 & 255) * s, (float)(c >> 8 & 255) * s, (float)(c & 255) * s, 1.0f};
}

/* 0001B490, SHBasisFunction for three bands. ctx is for the two calls: the C library's atan2f, and the original when the
 * tables of bands and orders are not the known ones. */
template <class M> static inline void d3_sh_basis(ppu_context* ctx, float x, float y, float z, V4 out[3])
{
    static const uint8_t kTables[64] = {                            /* L and M of the elements 1 to 8 */
        0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2,
        255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 255, 255, 255, 254, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2};
    uint8_t tables[64];
    M::rd(0x019BD90C, tables, 32);
    M::rd(0x019BD930, tables + 32, 32);
    if (memcmp(tables, kTables, 64)) {
        const uint64_t sp = ctx->gpr[1];
        const uint32_t a = (uint32_t)sp - 0x100;
        d3_wf<M>(a + 0x80, x);
        d3_wf<M>(a + 0x84, y);
        d3_wf<M>(a + 0x88, z);
        ctx->gpr[1] = sp - 0x100;
        ctx->gpr[3] = a + 0x90;
        ctx->gpr[4] = a + 0x80;
        D3_CALL(M, ctx, 0001B490);
        ctx->gpr[1] = sp;
        for (int i = 0; i < 3; i++) out[i] = v4_ld<M>(a + 0x90 + i * 16);
        return;
    }
    float b[9];
    for (int i = 0; i < 9; i++) b[i] = d3_rf<M>(0x019BD8E4 + i * 4);
    double eps, turn;
    uint64_t u = M::r64(0x0001B3F8);
    memcpy(&eps, &u, 8);
    if ((double)__builtin_fabsf(x) > eps || !((double)__builtin_fabsf(y) <= eps)) {
        ctx->fpr[1] = y;
        ctx->fpr[2] = x;
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        D3_CALL(M, ctx, 00A8C07C);
        ctx->gpr[1] = sp;
        const float phi = (float)(ctx->fpr[1] * (double)d3_rf<M>(0x0001B400));
        u = M::r64(0x0001B408);
        memcpy(&turn, &u, 8);
        float s[2], c[2];
        for (int m = 0; m < 2; m++) {
            const float at = (float)((double)((float)(m + 1) * phi) * turn);
            const int32_t n = at >= 2147483648.0f ? 0x7FFFFFFF : at >= -2147483648.0f ? (int32_t)at : INT32_MIN;
            s[m] = d3_rf<M>(0x019AD65C + ((uint32_t)(n >> 2) & 0x3FFF) * 4);
            c[m] = d3_rf<M>(0x019AD65C + ((uint32_t)((int32_t)((uint32_t)n + 16384u) >> 2) & 0x3FFF) * 4);
        }
        b[1] *= s[0];
        b[3] *= c[0];
        b[5] *= s[0];
        b[7] *= c[0];
        b[4] *= s[1];
        b[8] *= c[1];
    }
    const float one = d3_rf<M>(0x0001B410), m3 = d3_rf<M>(0x0001B420);
    const float ss = -d3v::fma1(z, z, -one);
    float sine = d3_rf<M>(0x0001B404);
    if (!((double)__builtin_fabsf(ss) <= eps)) sine = __builtin_sqrtf(ss);
    const float p20 = d3v::fma1(z * d3_rf<M>(0x0001B414) * z, d3_rf<M>(0x0001B418), d3_rf<M>(0x0001B41C));
    const float p21 = z * m3 * sine;
    const float p22 = d3v::fma1(z, z, d3_rf<M>(0x0001B424)) * m3;
    out[0] = (V4){b[0], b[1] * -sine, b[2] * z, b[3] * -sine};
    out[1] = (V4){b[4] * p22, b[5] * p21, b[6] * p20, b[7] * p21};
    out[2] = (V4){b[8] * p22, 0, 0, 0};
}

/* 00170340: the sample's light added to out (red, green, blue: three vectors each). flag: use the world's environment
 * settings (info is the AWorldInfo). */
template <class M> static inline void d3_light_sample(ppu_context* ctx, uint32_t sample, uint32_t flag, uint32_t info, V4 out[9])
{
    const uint32_t dirs = M::r32(sample + 0x10);
    const float k = d3_rf<M>(0x00170300), pi = d3_rf<M>(0x00170304), two = d3_rf<M>(0x00170308);
    const float t1 = (float)(dirs >> 24) * k * pi, p1 = d3v::fma1((float)(dirs >> 16 & 255) * k * two, pi, -pi);
    const float t2 = (float)(dirs >> 8 & 255) * k * pi, p2 = d3v::fma1((float)(dirs & 255) * k * two, pi, -pi);
    const float s1 = d3_sin<M>(t1), s2 = d3_sin<M>(t2);
    const float x1 = d3_cos<M>(p1) * s1, y1 = d3_sin<M>(p1) * s1, z1 = d3_cos<M>(t1);
    const float x2 = d3_cos<M>(p2) * s2, y2 = d3_sin<M>(p2) * s2, z2 = d3_cos<M>(t2);
    const V4 c1 = d3_from_rgbe<M>(sample + 0x14), c2 = d3_from_rgbe<M>(sample + 0x18), c3 = d3_from_rgbe<M>(sample + 0x1C);
    float a, b;
    if (flag) {
        const uint32_t which = M::r8(sample + 0x20) ? 8 : 0;
        a = d3_rf<M>(info + 1580 + which);
        b = d3_rf<M>(info + 1584 + which);
    } else a = b = d3_rf<M>(0x0017030C);
    V4 sh[3];
    const V4 ab = v4_splat(a * b);
    d3_sh_basis<M>(ctx, x1, y1, z1, sh);
    const V4 d1 = c1 * ab;
    for (int i = 0; i < 3; i++) {
        out[i] = out[i] + sh[i] * V4_SPLAT(d1, 0);
        out[3 + i] = out[3 + i] + sh[i] * V4_SPLAT(d1, 1);
        out[6 + i] = out[6 + i] + sh[i] * V4_SPLAT(d1, 2);
    }
    d3_sh_basis<M>(ctx, x2, y2, z2, sh);
    const V4 d2 = c2 * ab;
    for (int i = 0; i < 3; i++) {
        out[i] = out[i] + sh[i] * V4_SPLAT(d2, 0);
        out[3 + i] = out[3 + i] + sh[i] * V4_SPLAT(d2, 1);
        out[6 + i] = out[6 + i] + sh[i] * V4_SPLAT(d2, 2);
    }
    float inv = 1.0f / b;                       /* vrefp, then three steps of vnmsubfp: one rounding */
    for (int i = 0; i < 3; i++) inv = inv * -__builtin_fmaf(inv, b, -two);
    const V4 d3 = v4_splat(inv) * (c3 * v4_splat(a));
    if (M::r8(0x01A0FD40) == 0) {               /* FSHVector::AmbientFunction's static, not made yet */
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x100;
        ctx->gpr[3] = (uint32_t)ctx->gpr[1] + 0x80;
        D3_CALL(M, ctx, 00106288);
        ctx->gpr[1] = sp;
    }
    for (int i = 0; i < 3; i++) {
        const V4 am = v4_ld<M>(0x01A0FD50 + i * 16);
        out[i] = v4_fix(out[i] + am * V4_SPLAT(d3, 0));
        out[3 + i] = v4_fix(out[3 + i] + am * V4_SPLAT(d3, 1));
        out[6 + i] = v4_fix(out[6 + i] + am * V4_SPLAT(d3, 2));
    }
}
