// Three-float vectors with the engine's own order of steps, so that the results are the same bits: dot products and
// cross products as the compiler fused them, and FVector::SafeNormal.
//
// fma1 rounds twice, as the lifted code does: to double, then to float. fmaf and the vector forms round once, and on
// meshes whose corners lie on a grid the two differ more often than one would think (a product that is exactly half
// way between two floats, plus something tiny): 1 line hit in 300 in a test. So the vector forms here are for sorting
// out, with a margin, and what is stored comes from the scalar ones.
#pragma once
#include "cpu/decomp.h"
#include <math.h>
#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#endif

namespace d3v {

struct V3 { float x, y, z; };

inline float fma1(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
inline float dot(const V3& a, const V3& v) { return fma1(a.z, v.z, fma1(a.x, v.x, a.y * v.y)); }
inline V3 cross(const V3& a, const V3& b)
{
    return { fma1(a.y, b.z, -(a.z * b.y)), fma1(a.z, b.x, -(a.x * b.z)), fma1(a.x, b.y, -(a.y * b.x)) };
}
inline float pick(float test, float yes, float no) { return test >= 0.0f ? yes : no; }      // fsel

// FVector::SafeNormal: unchanged when its length is exactly 1, zero when shorter than 1e-4, else divided by its length
// (three Newton steps from the estimate). The constants come from the executable.
inline void safe_normal(float one, float tiny, float zero, float half, V3& v)
{
    const float m = fma1(v.z, v.z, fma1(v.x, v.x, v.y * v.y));
    if (m == one) return;
    const double e = 1.0 / sqrt((double)m);
    float a = (float)((double)m * e), b = (float)((double)half * e);
    a = (float)-fma((double)a, e, -(double)one);
    float g = (float)fma((double)a, (double)b, e);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    g = fma1(a, b, g);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    g = fma1(a, b, g);
    const double c = (double)m - (double)tiny;
    v.x = c >= 0.0 ? v.x * g : zero;
    v.y = c >= 0.0 ? v.y * g : zero;
    v.z = c >= 0.0 ? v.z * g : zero;
}

template <class M> inline V3 rd3(uint32_t ea) { return { d3_rf<M>(ea), d3_rf<M>(ea + 4), d3_rf<M>(ea + 8) }; }

#if defined(__AVX2__) && defined(__FMA__)
// Three floats of guest memory, the rest 0.
template <class M> inline __m128 load3(uint32_t ea)
{
    uint64_t a;
    uint32_t b;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 4);
    const __m128i v = _mm_insert_epi32(_mm_cvtsi64_si128((long long)a), (int)b, 2);
    return _mm_castsi128_ps(_mm_shuffle_epi8(v, _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)));
}

// Eight vectors at once.
struct Lanes { __m256 x, y, z; };
inline Lanes operator-(const Lanes& a, const Lanes& b) { return { _mm256_sub_ps(a.x, b.x), _mm256_sub_ps(a.y, b.y), _mm256_sub_ps(a.z, b.z) }; }
inline Lanes cross(const Lanes& a, const Lanes& b)
{
    return { _mm256_fmsub_ps(a.y, b.z, _mm256_mul_ps(a.z, b.y)), _mm256_fmsub_ps(a.z, b.x, _mm256_mul_ps(a.x, b.z)),
             _mm256_fmsub_ps(a.x, b.y, _mm256_mul_ps(a.y, b.x)) };
}
inline __m256 dot(const Lanes& a, const Lanes& v)
{
    return _mm256_fmadd_ps(a.z, v.z, _mm256_fmadd_ps(a.x, v.x, _mm256_mul_ps(a.y, v.y)));
}
inline Lanes same(const V3& v) { return { _mm256_set1_ps(v.x), _mm256_set1_ps(v.y), _mm256_set1_ps(v.z) }; }

// Five vertices, one a lane (lanes 5 to 7 are zeros).
template <class M> inline Lanes five(const uint32_t* ea)
{
    const __m256 r0 = _mm256_set_m128(load3<M>(ea[4]), load3<M>(ea[0])), r1 = _mm256_zextps128_ps256(load3<M>(ea[1])),
                 r2 = _mm256_zextps128_ps256(load3<M>(ea[2])), r3 = _mm256_zextps128_ps256(load3<M>(ea[3]));
    const __m256 a = _mm256_unpacklo_ps(r0, r1), b = _mm256_unpacklo_ps(r2, r3), c = _mm256_unpackhi_ps(r0, r1), d = _mm256_unpackhi_ps(r2, r3);
    return { _mm256_shuffle_ps(a, b, 0x44), _mm256_shuffle_ps(a, b, 0xEE), _mm256_shuffle_ps(c, d, 0x44) };
}
#endif

}  // namespace d3v
