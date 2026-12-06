/*
 * Four floats at once over guest memory, with the lifted code's results
 * (ps3recomp's ppu_vmx.h): element i of the register is lane i.
 *
 * vmaddfp d,a,c,b       v4_madd(a, c, b)   a*c + b, one rounding
 * vnmsubfp d,a,c,b      v4_nmsub(a, c, b)  -(a*c - b)
 * vmaddfp with b = -0   a * c (the compiler's vmulfp; 01A57100 holds the -0)
 *
 * NaNs: the lifted code makes every NaN of vmaddfp/vnmsubfp 7FC00000; x86
 * keeps a payload. v4_fix makes a NaN lane 7FC00000: use it on what is stored.
 * vaddfp/vsubfp keep the first operand's payload, made quiet; after a chain
 * of vmaddfp that is 7FC00000 too, and v4_fix is right for both unless a NaN
 * came straight from memory.
 *
 * V4_PLAIN defined: the form for processors without FMA3 instructions.
 *
 * Also here: D3_LIFTED, the lifted body of the function being written, for a
 * path too rare to be worth writing. Call it before anything was changed.
 */
#pragma once
#include "cpu/decomp.h"
/* The SSE2 forms in the headers that include this one need the intrinsics
 * without FMA too (an x86-64-v2 build). */
#if (defined(__FMA__) || defined(__SSE2__)) && !defined(V4_PLAIN)
#include <immintrin.h>
#endif
#include <math.h>

typedef float V4 __attribute__((vector_size(16)));
typedef uint32_t V4u __attribute__((vector_size(16)));
typedef int32_t V4i __attribute__((vector_size(16)));
typedef uint8_t V4b __attribute__((vector_size(16)));

static inline V4b v4_swap(V4b b) { return __builtin_shufflevector(b, b, 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12); }
/* lvx: the low four bits of the address do not count */
template <class M> static inline V4 v4_ld(uint32_t ea)
{
    V4b b;
    M::rd(ea & ~15u, &b, 16);
    return (V4)v4_swap(b);
}
template <class M> static inline void v4_st(uint32_t ea, V4 v)
{
    const V4b b = v4_swap((V4b)v);
    M::wr(ea & ~15u, &b, 16);
}
/* a word not aligned to 16 (lvlx + vspltw) */
template <class M> static inline V4 v4_ldsplat(uint32_t ea)
{
    const float f = d3_rf<M>(ea);
    return (V4){f, f, f, f};
}
static inline V4 v4_splat(float f) { return (V4){f, f, f, f}; }
#define V4_SPLAT(v, i) __builtin_shufflevector((v), (v), i, i, i, i)
#define V4_SHUF(a, b, i, j, k, l) __builtin_shufflevector((a), (b), i, j, k, l)

static inline V4 v4_madd(V4 a, V4 c, V4 b)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    return (V4)_mm_fmadd_ps((__m128)a, (__m128)c, (__m128)b);
#else
    return (V4){fmaf(a[0], c[0], b[0]), fmaf(a[1], c[1], b[1]), fmaf(a[2], c[2], b[2]), fmaf(a[3], c[3], b[3])};
#endif
}
/* Four scalar fmadds side by side: rounded to double, then to float, as the lifted code does. (v4_madd, like vmaddfp
 * there, rounds once: the two differ when the sum lies near the middle between two floats.) */
static inline V4 v4_madd2(V4 a, V4 c, V4 b)
{
#if defined(__FMA__) && defined(__AVX2__) && !defined(V4_PLAIN)
    return (V4)_mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd((__m128)a), _mm256_cvtps_pd((__m128)c), _mm256_cvtps_pd((__m128)b)));
#else
    V4 r;
    for (int i = 0; i < 4; i++) r[i] = (float)__builtin_fma((double)a[i], (double)c[i], (double)b[i]);
    return r;
#endif
}
static inline V4 v4_neg(V4 a) { return (V4)((V4u)a ^ 0x80000000u); }
static inline V4 v4_nmsub(V4 a, V4 c, V4 b)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    return v4_neg((V4)_mm_fmsub_ps((__m128)a, (__m128)c, (__m128)b));
#else
    return v4_neg(v4_madd(a, c, v4_neg(b)));
#endif
}
static inline V4 v4_andc(V4 a, V4u m) { return (V4)((V4u)a & ~m); }
/* vsel: b's bits where m has ones */
static inline V4 v4_sel(V4 a, V4 b, V4u m) { return (V4)(((V4u)a & ~m) | ((V4u)b & m)); }
static inline V4 v4_fix(V4 a)
{
    const V4u nan = (V4u)(a != a);
    return (V4)(((V4u)a & ~nan) | (0x7FC00000u & nan));
}
#if defined(__FMA__) && !defined(V4_PLAIN)
static inline V4 v4_sqrt(V4 a) { return (V4)_mm_sqrt_ps((__m128)a); }
static inline int v4_bits(V4u m) { return _mm_movemask_ps((__m128)m); }
#else
static inline V4 v4_sqrt(V4 a) { return (V4){sqrtf(a[0]), sqrtf(a[1]), sqrtf(a[2]), sqrtf(a[3])}; }
static inline int v4_bits(V4u m) { return (m[0] >> 31) | (m[1] >> 31) << 1 | (m[2] >> 31) << 2 | (m[3] >> 31) << 3; }
#endif
/* vrefp, vrsqrtefp: exact here */
static inline V4 v4_rcp(V4 a) { return (V4){1, 1, 1, 1} / a; }
static inline V4 v4_rsqrt(V4 a) { return (V4){1, 1, 1, 1} / v4_sqrt(a); }

/* The lifted body of function ADDR (the hooked one itself, not through its hook). */
#ifndef D3_LIFTED_DECL
#define D3_LIFTED_DECL(ADDR) void func_##ADDR##_lifted(ppu_context*)
#define D3_LIFTED(M, ctx, ADDR)                                      \
    do {                                                             \
        if constexpr (M::overlay) dod3_ovl_call((ctx), 0x##ADDR##u); \
        else {                                                       \
            func_##ADDR##_lifted(ctx);                               \
            dod3_drain(ctx);                                         \
        }                                                            \
    } while (0)
#endif
