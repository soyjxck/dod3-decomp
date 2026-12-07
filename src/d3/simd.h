#pragma once
/* The vector instructions the AVX2 forms of the native bodies are written in.
 * x86 with AVX2 and FMA: the processor's own. arm64 (macOS, Android): the same
 * intrinsics through SIMDe (src/simde, MIT), which implements them on NEON with
 * the x86 results -- one rounding for an FMA, IEEE division and square root --
 * so those bodies run there too instead of falling back to the lifted code.
 * D3_NO_SIMDE leaves arm64 on the lifted fallback, as before. Anything else
 * (an x86 build below AVX2, the NoAVX2 downloads) has D3_AVX2 0, as before.
 * Only D3_AVX2 is decided here: the FMA-only and SSE2 forms (v4.h and the
 * headers that test __FMA__) keep their own tests, their plain forms being
 * the same arithmetic. */
#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#define D3_AVX2 1
#elif (defined(__aarch64__) || defined(_M_ARM64)) && !defined(D3_NO_SIMDE)
#define SIMDE_ENABLE_NATIVE_ALIASES
#include "simde/x86/avx2.h"
#include "simde/x86/fma.h"
#define D3_AVX2 1
#define D3_SIMDE 1
/* SIMDe 0.8.2 does the subtracting and negated FMA forms as a multiply and
 * then a subtract: two roundings, where x86's FMA3 rounds once. ShadowFit
 * (_mm256_fmsub_ps) came out 2 ulps off in 890 of 12,006 checked calls. Each
 * is a fused multiply-add of operands with their sign flipped, which is
 * exact: one rounding, as on x86. */
/* simde_mm256_fmadd_pd is a multiply and then an add, too (its 128-bit form,
 * and both float forms, are fused): two fused halves. */
static inline simde__m256d d3_mm256_fmadd_pd(simde__m256d a, simde__m256d b, simde__m256d c)
{
    return simde_mm256_set_m128d(simde_mm_fmadd_pd(simde_mm256_extractf128_pd(a, 1), simde_mm256_extractf128_pd(b, 1),
                                                   simde_mm256_extractf128_pd(c, 1)),
                                 simde_mm_fmadd_pd(simde_mm256_castpd256_pd128(a), simde_mm256_castpd256_pd128(b),
                                                   simde_mm256_castpd256_pd128(c)));
}
#undef _mm256_fmadd_pd
#define _mm256_fmadd_pd(a, b, c) d3_mm256_fmadd_pd((a), (b), (c))
#define D3_NEG_PS(x) simde_mm_xor_ps((x), simde_mm_set1_ps(-0.0f))
#define D3_NEG_PD(x) simde_mm_xor_pd((x), simde_mm_set1_pd(-0.0))
#define D3_NEG256_PS(x) simde_mm256_xor_ps((x), simde_mm256_set1_ps(-0.0f))
#define D3_NEG256_PD(x) simde_mm256_xor_pd((x), simde_mm256_set1_pd(-0.0))
#undef _mm_fmsub_ps
#undef _mm_fmsub_pd
#undef _mm256_fmsub_ps
#undef _mm256_fmsub_pd
#undef _mm_fnmadd_ps
#undef _mm_fnmadd_pd
#undef _mm256_fnmadd_ps
#undef _mm256_fnmadd_pd
#undef _mm_fnmsub_ps
#undef _mm_fnmsub_pd
#undef _mm256_fnmsub_ps
#undef _mm256_fnmsub_pd
#define _mm_fmsub_ps(a, b, c) simde_mm_fmadd_ps((a), (b), D3_NEG_PS(c))
#define _mm_fmsub_pd(a, b, c) simde_mm_fmadd_pd((a), (b), D3_NEG_PD(c))
#define _mm256_fmsub_ps(a, b, c) simde_mm256_fmadd_ps((a), (b), D3_NEG256_PS(c))
#define _mm256_fmsub_pd(a, b, c) d3_mm256_fmadd_pd((a), (b), D3_NEG256_PD(c))
#define _mm_fnmadd_ps(a, b, c) simde_mm_fmadd_ps(D3_NEG_PS(a), (b), (c))
#define _mm_fnmadd_pd(a, b, c) simde_mm_fmadd_pd(D3_NEG_PD(a), (b), (c))
#define _mm256_fnmadd_ps(a, b, c) simde_mm256_fmadd_ps(D3_NEG256_PS(a), (b), (c))
#define _mm256_fnmadd_pd(a, b, c) d3_mm256_fmadd_pd(D3_NEG256_PD(a), (b), (c))
#define _mm_fnmsub_ps(a, b, c) simde_mm_fmadd_ps(D3_NEG_PS(a), (b), D3_NEG_PS(c))
#define _mm_fnmsub_pd(a, b, c) simde_mm_fmadd_pd(D3_NEG_PD(a), (b), D3_NEG_PD(c))
#define _mm256_fnmsub_ps(a, b, c) simde_mm256_fmadd_ps(D3_NEG256_PS(a), (b), D3_NEG256_PS(c))
#define _mm256_fnmsub_pd(a, b, c) d3_mm256_fmadd_pd(D3_NEG256_PD(a), (b), D3_NEG256_PD(c))
#else
#define D3_AVX2 0
#endif
