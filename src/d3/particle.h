// Particle system (Unreal Engine 3's Cascade): layouts worked out from the executable, the per-instance map from a
// module to its payload's offset, and four floats at once in host order.
//
// The vector helpers: SSE/AVX2/FMA on x86-64, plain loops elsewhere (or with D3P_PLAIN, to test the plain form here).
// Every operation is the IEEE one, a lane at a time. There are two fused multiply-adds, and they are not the same:
//   d3p_madd, d3p_maddf     one rounding, as vmaddfp
//   d3p_madds, d3p_fmadds   to double, then to float, as the lifted code does fmadds (the same as d3v::fma1)
// On numbers with many zeros at the end (exact ties) they differ often, so take the one the original instruction needs.
#pragma once
#include "cpu/decomp.h"
#include <math.h>

// ---- layouts -------------------------------------------------------------------------------------------------------
enum : uint32_t {
    // FParticleEmitterInstance
    kInstTemplate = 0x04,       // UParticleEmitter*
    kInstComponent = 0x08,      // UParticleSystemComponent*
    kInstLod = 0x10,            // UParticleLODLevel*, the current one
    kInstDynParamOff = 0x28,    // payload offset, or <= 0 (used as SubUV's by some emitters)
    kInstData = 0x40,           // the particles
    kInstIndices = 0x44,        // u16 each: which slot is the i-th active particle
    kInstMap = 0x48,            // TMap<UParticleModule*, UINT offset>: elements { key, value, next, bucket }
    kInstMapInline = 0x78,
    kInstMapHash = 0x7C,
    kInstMapSize = 0x80,
    kInstStride = 0xD0,
    kInstCount = 0xD4,          // active particles
    kInstBox = 0xF4,            // FBox: min, max, valid (25 bytes)

    // FBaseParticle
    kPOldLocation = 0x00,
    kPRelativeTime = 0x0C,
    kPLocation = 0x10,
    kPOneOverMaxLife = 0x1C,
    kPBaseVelocity = 0x20,
    kPRotation = 0x2C,
    kPVelocity = 0x30,
    kPBaseRotationRate = 0x3C,
    kPBaseSize = 0x40,
    kPRotationRate = 0x4C,
    kPSize = 0x50,
    kPFlags = 0x5C,             // bit 0: frozen
    kPColor = 0x60,
    kPBaseColor = 0x70,

    // FOrbitChainModuleInstancePayload
    kOBaseOffset = 0x00,
    kOOffset = 0x0C,
    kORotation = 0x18,
    kOBaseRotationRate = 0x24,
    kORotationRate = 0x30,
    kOPreviousOffset = 0x3C,

    // UParticleModule
    kModFlags = 0x3C,           // bit 25: enabled; 29, 30: as Spawn and Update modules

    // UParticleLODLevel: arrays { data, count, max }
    kLodUpdateModules = 0x78,
    kLodOrbitModules = 0x84,

    // FRawDistribution (lookup table form)
    kRawType = 0x00,            // bits 0-2, 3-5: axes of the minimum, of the maximum that are locked together; bit 7
    kRawOp = 0x01,              // 1: one table, 2: random between two
    kRawChunk = 0x03,
    kRawTable = 0x04,
    kRawTableNum = 0x08,
    kRawTimeScale = 0x10,
    kRawStartTime = 0x14,
    kRawDistribution = 0x18,
};

// The address of a module's payload offset in the instance's map (TMap::Find), or 0.
template <class M> static inline uint32_t d3p_map_find(uint32_t inst, uint32_t key)
{
    const uint32_t size = M::r32(inst + kInstMapSize);
    if (!size) return 0;
    uint32_t a = 0x9E3779B9u - key, b = 0u - key, c;
    a ^= key << 8;
    b = (b - a) ^ (a >> 13);
    c = key - a;
    c = (c - b) ^ (b >> 12);
    a = (a - b - c) ^ (c << 16);
    b = (b - c - a) ^ (a >> 5);
    c = (c - a - b) ^ (b >> 3);
    a = (a - b - c) ^ (c << 10);
    b = (b - c - a) ^ (a >> 15);
    const uint32_t hash = M::r32(inst + kInstMapHash);
    uint32_t e = M::r32((hash ? hash : inst + kInstMapInline) + (b & (size - 1)) * 4);
    while (e != 0xFFFFFFFFu) {
        const uint32_t el = M::r32(inst + kInstMap) + e * 16;
        if (M::r32(el) == key) return el ? el + 4 : 0;
        e = M::r32(el + 8);
    }
    return 0;
}

// TArray's growth with nothing allocated yet (DefaultCalculateSlack, 00010390 with r4 = 0), num > 0
static inline int32_t d3p_first_slack(int32_t num) { return num <= 4 ? 4 : num <= 6 ? 6 : num + 3 * num / 8 + 16; }

// Fetch a cache line early; nothing else. (Tried over cold memory in the main thread's passes: no gain, so only the
// vertex fill, where the original does it too, has it.)
template <class M> static inline void d3p_prefetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}

// ---- four floats ---------------------------------------------------------------------------------------------------
#if (defined(__x86_64__) || defined(_M_X64)) && defined(__FMA__) && !defined(D3P_PLAIN)
#define D3P_X86 1
#include <immintrin.h>
typedef __m128 d3p_v4;
#else
#define D3P_X86 0
struct d3p_v4 {
    float f[4];
};
#endif

#if D3P_X86
static inline __m128i d3p_swapmask() { return _mm_set_epi8(12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3); }
static inline d3p_v4 d3p_bswap(__m128i v) { return _mm_castsi128_ps(_mm_shuffle_epi8(v, d3p_swapmask())); }
template <class M> static inline d3p_v4 d3p_ld4(uint32_t ea)
{
    __m128i v;
    M::rd(ea, &v, 16);
    return d3p_bswap(v);
}
// three floats; the fourth lane is +0
template <class M> static inline d3p_v4 d3p_ld3(uint32_t ea)
{
    uint64_t a;
    uint32_t b;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 4);
    return d3p_bswap(_mm_set_epi64x((long long)b, (long long)a));
}
template <class M> static inline void d3p_st4(uint32_t ea, d3p_v4 x)
{
    const __m128i v = _mm_shuffle_epi8(_mm_castps_si128(x), d3p_swapmask());
    M::wr(ea, &v, 16);
}
template <class M> static inline void d3p_st3(uint32_t ea, d3p_v4 x)
{
    const __m128i v = _mm_shuffle_epi8(_mm_castps_si128(x), d3p_swapmask());
    const uint64_t a = (uint64_t)_mm_cvtsi128_si64(v);
    const uint32_t b = (uint32_t)_mm_extract_epi32(v, 2);
    M::wr(ea, &a, 8);
    M::wr(ea + 8, &b, 4);
}
static inline d3p_v4 d3p_set1(float x) { return _mm_set1_ps(x); }
static inline d3p_v4 d3p_set(float a, float b, float c, float d) { return _mm_setr_ps(a, b, c, d); }
static inline d3p_v4 d3p_zero() { return _mm_setzero_ps(); }
static inline d3p_v4 d3p_add(d3p_v4 a, d3p_v4 b) { return _mm_add_ps(a, b); }
static inline d3p_v4 d3p_sub(d3p_v4 a, d3p_v4 b) { return _mm_sub_ps(a, b); }
static inline d3p_v4 d3p_mul(d3p_v4 a, d3p_v4 b) { return _mm_mul_ps(a, b); }
static inline d3p_v4 d3p_madd(d3p_v4 a, d3p_v4 c, d3p_v4 b) { return _mm_fmadd_ps(a, c, b); }      // a*c + b
static inline float d3p_maddf(float a, float c, float b) { return _mm_cvtss_f32(_mm_fmadd_ss(_mm_set_ss(a), _mm_set_ss(c), _mm_set_ss(b))); }
static inline d3p_v4 d3p_madds(d3p_v4 a, d3p_v4 c, d3p_v4 b)
{
    return _mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd(a), _mm256_cvtps_pd(c), _mm256_cvtps_pd(b)));
}
// fsel(a - b, x, y), x and y being a and b: y when either is a NaN
static inline d3p_v4 d3p_sel_ge(d3p_v4 a, d3p_v4 b, d3p_v4 x, d3p_v4 y) { return _mm_blendv_ps(y, x, _mm_cmpge_ps(a, b)); }
static inline d3p_v4 d3p_abs(d3p_v4 a) { return _mm_and_ps(a, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF))); }
static inline d3p_v4 d3p_neg(d3p_v4 a) { return _mm_xor_ps(a, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000u))); }
static inline float d3p_x(d3p_v4 a) { return _mm_cvtss_f32(a); }
static inline float d3p_y(d3p_v4 a) { return _mm_cvtss_f32(_mm_movehdup_ps(a)); }
static inline float d3p_z(d3p_v4 a) { return _mm_cvtss_f32(_mm_movehl_ps(a, a)); }
static inline float d3p_w(d3p_v4 a) { return _mm_cvtss_f32(_mm_shuffle_ps(a, a, 0xFF)); }
template <int I> static inline d3p_v4 d3p_splat(d3p_v4 a) { return _mm_shuffle_ps(a, a, I * 0x55); }
// is x, y or z at least t
static inline bool d3p_any3_ge(d3p_v4 a, float t) { return (_mm_movemask_ps(_mm_cmpge_ps(a, _mm_set1_ps(t))) & 7) != 0; }
// where the limit is above 0: at least it, at most it
static inline d3p_v4 d3p_raise(d3p_v4 v, d3p_v4 lo)
{
    return _mm_blendv_ps(v, lo, _mm_and_ps(_mm_cmpgt_ps(lo, _mm_setzero_ps()), _mm_cmpgt_ps(lo, v)));
}
static inline d3p_v4 d3p_lower(d3p_v4 v, d3p_v4 hi)
{
    return _mm_blendv_ps(v, hi, _mm_and_ps(_mm_cmpgt_ps(hi, _mm_setzero_ps()), _mm_cmplt_ps(hi, v)));
}
// a NaN lane as vmaddfp leaves it: 7FC00000
static inline d3p_v4 d3p_fixnan(d3p_v4 a) { return _mm_blendv_ps(a, _mm_castsi128_ps(_mm_set1_epi32(0x7FC00000)), _mm_cmpunord_ps(a, a)); }
static inline bool d3p_all3_lt(d3p_v4 a, float t) { return (_mm_movemask_ps(_mm_cmplt_ps(a, _mm_set1_ps(t))) & 7) == 7; }
#else
static inline float d3p_bsw(uint32_t v)
{
    v = __builtin_bswap32(v);
    float f;
    memcpy(&f, &v, 4);
    return f;
}
static inline uint32_t d3p_wsb(float f)
{
    uint32_t v;
    memcpy(&v, &f, 4);
    return __builtin_bswap32(v);
}
template <class M> static inline d3p_v4 d3p_ld4(uint32_t ea)
{
    uint32_t t[4];
    M::rd(ea, t, 16);
    return {{ d3p_bsw(t[0]), d3p_bsw(t[1]), d3p_bsw(t[2]), d3p_bsw(t[3]) }};
}
template <class M> static inline d3p_v4 d3p_ld3(uint32_t ea)
{
    uint32_t t[3];
    M::rd(ea, t, 12);
    return {{ d3p_bsw(t[0]), d3p_bsw(t[1]), d3p_bsw(t[2]), 0.0f }};
}
template <class M> static inline void d3p_st4(uint32_t ea, d3p_v4 x)
{
    const uint32_t t[4] = { d3p_wsb(x.f[0]), d3p_wsb(x.f[1]), d3p_wsb(x.f[2]), d3p_wsb(x.f[3]) };
    M::wr(ea, t, 16);
}
template <class M> static inline void d3p_st3(uint32_t ea, d3p_v4 x)
{
    const uint32_t t[3] = { d3p_wsb(x.f[0]), d3p_wsb(x.f[1]), d3p_wsb(x.f[2]) };
    M::wr(ea, t, 12);
}
static inline d3p_v4 d3p_set1(float x) { return {{ x, x, x, x }}; }
static inline d3p_v4 d3p_set(float a, float b, float c, float d) { return {{ a, b, c, d }}; }
static inline d3p_v4 d3p_zero() { return d3p_set1(0.0f); }
#define D3P_EACH(expr) \
    d3p_v4 r;          \
    for (int i = 0; i < 4; i++) r.f[i] = (expr); \
    return r
static inline d3p_v4 d3p_add(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] + b.f[i]); }
static inline d3p_v4 d3p_sub(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] - b.f[i]); }
static inline d3p_v4 d3p_mul(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] * b.f[i]); }
static inline d3p_v4 d3p_madd(d3p_v4 a, d3p_v4 c, d3p_v4 b) { D3P_EACH(fmaf(a.f[i], c.f[i], b.f[i])); }
static inline float d3p_maddf(float a, float c, float b) { return fmaf(a, c, b); }
static inline d3p_v4 d3p_madds(d3p_v4 a, d3p_v4 c, d3p_v4 b) { D3P_EACH((float)__builtin_fma((double)a.f[i], (double)c.f[i], (double)b.f[i])); }
static inline d3p_v4 d3p_sel_ge(d3p_v4 a, d3p_v4 b, d3p_v4 x, d3p_v4 y) { D3P_EACH(a.f[i] >= b.f[i] ? x.f[i] : y.f[i]); }
static inline d3p_v4 d3p_abs(d3p_v4 a) { D3P_EACH(fabsf(a.f[i])); }
static inline d3p_v4 d3p_neg(d3p_v4 a) { D3P_EACH(-a.f[i]); }
static inline float d3p_x(d3p_v4 a) { return a.f[0]; }
static inline float d3p_y(d3p_v4 a) { return a.f[1]; }
static inline float d3p_z(d3p_v4 a) { return a.f[2]; }
static inline float d3p_w(d3p_v4 a) { return a.f[3]; }
template <int I> static inline d3p_v4 d3p_splat(d3p_v4 a) { return d3p_set1(a.f[I]); }
static inline bool d3p_any3_ge(d3p_v4 a, float t) { return a.f[0] >= t || a.f[1] >= t || a.f[2] >= t; }
static inline d3p_v4 d3p_raise(d3p_v4 v, d3p_v4 lo) { D3P_EACH(lo.f[i] > 0.0f && lo.f[i] > v.f[i] ? lo.f[i] : v.f[i]); }
static inline d3p_v4 d3p_lower(d3p_v4 v, d3p_v4 hi) { D3P_EACH(hi.f[i] > 0.0f && hi.f[i] < v.f[i] ? hi.f[i] : v.f[i]); }
static inline d3p_v4 d3p_fixnan(d3p_v4 a) { D3P_EACH(a.f[i] != a.f[i] ? __builtin_nanf("") : a.f[i]); }
static inline bool d3p_all3_lt(d3p_v4 a, float t) { return a.f[0] < t && a.f[1] < t && a.f[2] < t; }
#endif

static inline float d3p_fmadds(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }

// fctiwz: cut toward zero, saturating; the smallest for a NaN
static inline int32_t d3p_fctiwz(float f)
{
#if D3P_X86
    const int32_t i = _mm_cvttss_si32(_mm_set_ss(f));
    return (uint32_t)i == 0x80000000u && f > 0.0f ? 0x7FFFFFFF : i;
#else
    if (!(f >= -2147483648.0f)) return (int32_t)0x80000000u;
    return f >= 2147483648.0f ? 0x7FFFFFFF : (int32_t)f;
#endif
}

// ---- a distribution's table ----------------------------------------------------------------------------------------
struct d3p_table {
    uint32_t data, last, chunk;
    float start, scale;
};
// the two entries around a time, and how far between them it is
struct d3p_spot {
    uint32_t a, b;
    float frac;
};
template <class M> static inline void d3p_load(d3p_table& t, uint32_t d)
{
    t.start = d3_rf<M>(d + kRawStartTime);
    t.scale = d3_rf<M>(d + kRawTimeScale);
    t.chunk = M::r8(d + kRawChunk);
    t.last = M::r32(d + kRawTableNum) - t.chunk;
    t.data = M::r32(d + kRawTable);
}
static inline d3p_spot d3p_find(const d3p_table& t, float time)
{
    float x = (time - t.start) * t.scale;
    x = x >= 0.0f ? x : 0.0f;
    const uint32_t at = (uint32_t)d3p_fctiwz(x) * t.chunk + 2, to = at + t.chunk;
    const float whole = x < 9223372036854775808.0f ? truncf(x) : 9223372036854775808.0f;
    return { t.data + (at > t.last ? t.last : at) * 4, t.data + (to > t.last ? t.last : to) * 4, x - whole };
}
// FRawDistribution::GetLookupTable: is there a table to read, and only that
template <class M> static inline bool d3p_has_table(uint32_t d) { return M::r8(d + kRawOp) == 1 && M::r32(d + kRawDistribution) == 0; }
