/*
 * GetViewFrustumBounds and FConvexVolume::Init (0016B3B8 and 0016AE18 in one): five or six planes out of a
 * view-projection matrix, each made unit length (those with a tiny normal are left out), first one after the other,
 * then four by four with each component together, as the box tests want them.
 *
 * The volume: +0 room for 6 planes, +0x60 heap pointer, +0x70 count, +0x74 room; +0x80 room for 8 permuted vectors,
 * +0x100 heap pointer, +0x110 count, +0x114 room. Arrays on the heap, and NaNs, go to the lifted body.
 */
#pragma once
#include "d3/v4.h"
#include <math.h>

namespace frustum {
enum : uint32_t { kFloats = 0x0016B3A8 };       // the shortest squared normal, 0.5, 1: in the code

#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
inline __m128 madd2(__m128 a, __m128 c, __m128 b)
{
    return _mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd(a), _mm256_cvtps_pd(c), _mm256_cvtps_pd(b)));
}
inline __m128 neg(__m128 v) { return _mm_xor_ps(v, _mm_set1_ps(-0.0f)); }
inline __m128 near_far(__m128 row)              // (z, w - z)
{
    const __m128 z = _mm_shuffle_ps(row, row, 0xAA), w = _mm_shuffle_ps(row, row, 0xFF);
    return _mm_unpacklo_ps(z, _mm_sub_ps(w, z));
}
// The plane vector's four components, four planes at a time: 1 / length in three Newton steps from the estimate.
inline __m128 scale(__m128 x, __m128 y, __m128 z, __m128 half, __m128 one, __m128& m)
{
    m = madd2(z, z, madd2(x, x, _mm_mul_ps(y, y)));
    const __m256d md = _mm256_cvtps_pd(m);
    const __m256d e = _mm256_div_pd(_mm256_set1_pd(1.0), _mm256_sqrt_pd(md));
    const __m128 minus = neg(one);
    __m128 a = _mm256_cvtpd_ps(_mm256_mul_pd(md, e)), b = _mm256_cvtpd_ps(_mm256_mul_pd(_mm256_cvtps_pd(half), e));
    a = neg(_mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd(a), e, _mm256_cvtps_pd(minus))));
    __m128 g = _mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd(a), _mm256_cvtps_pd(b), e));
    for (int i = 0; i < 2; i++) {
        a = neg(madd2(_mm_mul_ps(m, g), g, minus));
        g = madd2(a, _mm_mul_ps(half, g), g);
    }
    return g;
}
#else
inline float fma1(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
// One plane; false: too short.
inline bool plane(const float* in, const float* k, float* out)
{
    const float x = in[0], y = in[1], z = in[2];
    const float m = fma1(z, z, fma1(x, x, y * y));
    if (m <= k[0]) return false;
    const double e = 1.0 / sqrt((double)m);
    float a = (float)((double)m * e), b = (float)((double)k[1] * e);
    a = -(float)__builtin_fma((double)a, e, -(double)k[2]);
    float g = (float)__builtin_fma((double)a, (double)b, e);
    for (int i = 0; i < 2; i++) {
        a = -fma1(m * g, g, -k[2]);
        g = fma1(a, k[1] * g, g);
    }
    out[0] = -(x * g);
    out[1] = -(y * g);
    out[2] = -(z * g);
    out[3] = in[3] * g;
    return true;
}
#endif

/* False: let the lifted body do it; nothing is written. */
template <class M> bool planes(uint32_t vol, uint32_t mat, bool with_near)
{
    float k[3];
    for (int i = 0; i < 3; i++) k[i] = d3_rf<M>(kFloats + i * 4);

    // the planes: near, then the four sides, then far
    V4 p[6];
    int n = 0;
#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
    {
        __m128 side[4], ends[4];
        for (int i = 0; i < 4; i++) {
            const __m128 row = (__m128)v4_ld<M>(mat + i * 16);
            const __m128 w = _mm_shuffle_ps(row, row, 0xFF), xy = _mm_shuffle_ps(row, row, 0x50);     // x x y y
            side[i] = _mm_add_ps(w, _mm_xor_ps(xy, _mm_setr_ps(0.0f, -0.0f, -0.0f, 0.0f)));
            ends[i] = near_far(row);
        }
        const __m128 half = _mm_set1_ps(k[1]), one = _mm_set1_ps(k[2]);
        __m128 ms, me;
        const __m128 gs = scale(side[0], side[1], side[2], half, one, ms);
        const __m128 ge = scale(_mm_movelh_ps(ends[0], ends[0]), _mm_movelh_ps(ends[1], ends[1]), _mm_movelh_ps(ends[2], ends[2]), half, one, me);
        __m128 a[4], b[4];
        for (int i = 0; i < 4; i++) {
            a[i] = _mm_mul_ps(side[i], gs);
            b[i] = _mm_mul_ps(ends[i], ge);
            if (i < 3) a[i] = neg(a[i]), b[i] = neg(b[i]);
        }
        _MM_TRANSPOSE4_PS(a[0], a[1], a[2], a[3]);
        _MM_TRANSPOSE4_PS(b[0], b[1], b[2], b[3]);
        const int short_s = _mm_movemask_ps(_mm_cmple_ps(ms, _mm_set1_ps(k[0])));
        const int short_e = _mm_movemask_ps(_mm_cmple_ps(me, _mm_set1_ps(k[0])));
        if (with_near && !(short_e & 1)) p[n++] = (V4)b[0];
        for (int i = 0; i < 4; i++)
            if (!(short_s >> i & 1)) p[n++] = (V4)a[i];
        if (!(short_e & 2)) p[n++] = (V4)b[1];
    }
#else
    {
        float r[4][4], in[4], out[4];
        for (int i = 0; i < 16; i++) r[i >> 2][i & 3] = d3_rf<M>(mat + i * 4);
        for (int j = with_near ? 0 : 1; j < 6; j++) {
            for (int i = 0; i < 4; i++) {
                const float x = r[i][0], y = r[i][1], z = r[i][2], w = r[i][3];
                in[i] = j == 0 ? z : j == 1 ? w + x : j == 2 ? w - x : j == 3 ? w - y : j == 4 ? w + y : w - z;
            }
            if (plane(in, k, out)) p[n++] = (V4){out[0], out[1], out[2], out[3]};
        }
    }
#endif
    for (int i = 0; i < n; i++)
        if (v4_bits((V4u)(p[i] != p[i]))) return false;

    const uint32_t room = M::r32(vol + 0x74);
    if (!n || M::r32(vol + 0x60)) return false;
    const uint32_t permuted = M::r32(vol + 0x100), groups = (uint32_t)n >> 2, rest = (uint32_t)n & 3;
    const uint32_t vectors = groups * 4 + (rest ? 4 : 0);
    if (permuted) return false;
    if (room != 6) M::w32(vol + 0x74, 6);
    M::w32(vol + 0x70, (uint32_t)n);
    for (int i = 0; i < n; i++) {
        const V4b s = v4_swap((V4b)p[i]);
        M::wr(vol + (uint32_t)i * 16, &s, 16);
    }

    if (M::r32(vol + 0x114) != vectors) M::w32(vol + 0x114, vectors);
    M::w32(vol + 0x110, vectors);
    uint32_t to = vol + 0x80;
    for (uint32_t at = 0; at < (uint32_t)n; at += 4, to += 64) {
        V4 q0 = p[at], q1, q2, q3;
        if ((uint32_t)n - at >= 4) q1 = p[at + 1], q2 = p[at + 2], q3 = p[at + 3];
        else {                                          // the last one to three, filled up with the first of them
            const uint32_t left = (uint32_t)n - at;
            q1 = left > 1 ? p[at + 1] : q0;
            q2 = left > 2 ? p[at + 2] : q0;
            q3 = q0;
        }
        const V4 a = V4_SHUF(q0, q1, 0, 4, 1, 5), b = V4_SHUF(q2, q3, 0, 4, 1, 5);
        const V4 c = V4_SHUF(q0, q1, 2, 6, 3, 7), d = V4_SHUF(q2, q3, 2, 6, 3, 7);
        const V4 t[4] = { V4_SHUF(a, b, 0, 1, 4, 5), V4_SHUF(a, b, 2, 3, 6, 7), V4_SHUF(c, d, 0, 1, 4, 5), V4_SHUF(c, d, 2, 3, 6, 7) };
        for (int i = 0; i < 4; i++) {
            const V4b s = v4_swap((V4b)t[i]);
            M::wr(to + i * 16, &s, 16);
        }
    }
    return true;
}
}  // namespace frustum
