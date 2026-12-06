// A box moving along a line against a triangle: sorting out what func_00272E58 (the engine's FindSeparatingAxis, 13
// axes) would reject, without calling it.
//
// The original works out every axis from scratch for every triangle. Here Query keeps what depends on the box and its
// path alone, and a leaf's triangles are tried against the three box axes together (not_apart). One in 14 gets past
// those; its ten other axes follow in lots of 8 and 2 (sat_rest). What then may be a hit, about one in 1,000, goes to
// func_00272E58 itself, so what is stored is its own.
//
// The vector code rounds a little differently (d3/vec3_exact.h), so it says "apart" only with a margin of a few times
// that. A triangle that is sorted out leaves nothing behind in the original either, so the order of the axes does not
// matter.
//
// Also left to func_00272E58: a number that is not finite, and a path nearly, but not quite, at right angles to an axis
// with the start just outside the triangle on it (the original may then report a hit at time 0 for touching).
#pragma once
#include "cpu/decomp.h"
#include "d3/vec3_exact.h"
#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#endif

#ifndef SAT_NOTE
#define SAT_NOTE(what) ((void)0)       // a test program counts the paths here
#endif

namespace sat {
using namespace d3v;

// Where func_00272E58 finds the numbers, in guest memory.
struct Addresses { uint32_t x, y, z, ext, start, end; };

struct Query {
    // the constants of the original, read from the executable's own memory
    float lowest, highest, one, tiny, zero, half, parallel;             // 272E30..50
    double tiny2;                                                        // 272E48
    float tiny2_up;                                                      // the smallest float not below tiny2
    V3 x, y, z, ext, start, end;
    bool slow;                                                           // nothing is sorted out
#if defined(__AVX2__) && defined(__FMA__)
    struct Axis { __m256 x, y, z, r, s, rs, inv, neg, move, par, zone; } first[3];   // Y x X, Z x Y, X x Z, one at a time, eight lanes of each
    int zone_bits;
    __m256 px, py, pz;          // the left sides of the first lot's cross products: (E0) X X X Y Y Y Z
    __m256 xx, xy, xz, yx, yy, yz, zx, zy, zz, ex, ey, ez, sx, sy, sz, tx, ty, tz;
#endif
};

// func_00272E58 itself. best: the latest time that is a hit.
template <class M>
__attribute__((noinline)) bool original(ppu_context* ctx, const Addresses& q, uint32_t p0, uint32_t p1, uint32_t p2, float best, float* t, V3* n)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t r1 = (uint32_t)sp - 0xD0, time = r1 + 0xA0, normal = r1 + 0xB0;
    ctx->gpr[1] = sp - 0xD0;
    d3_wf<M>(time, best);
    for (int i = 0; i < 3; i++) M::w32(normal + 4 * i, 0);
    ctx->gpr[3] = p0;
    ctx->gpr[4] = p1;
    ctx->gpr[5] = p2;
    ctx->gpr[6] = q.start;
    ctx->gpr[7] = q.end;
    ctx->gpr[8] = q.ext;
    ctx->gpr[9] = q.x;
    ctx->gpr[10] = q.y;
    M::w64(r1 + 0x70, q.z);
    M::w64(r1 + 0x78, time);
    M::w64(r1 + 0x80, normal);
    D3_CALL(M, ctx, 00272E58);
    ctx->gpr[1] = sp;
    if (!(uint32_t)ctx->gpr[3]) return false;
    *t = d3_rf<M>(time);
    *n = rd3<M>(normal);
    return true;
}

#if defined(__AVX2__) && defined(__FMA__)
// ---- several axes at once ----
inline __m128 add(__m128 a, __m128 b) { return _mm_add_ps(a, b); }
inline __m256 add(__m256 a, __m256 b) { return _mm256_add_ps(a, b); }
inline __m128 sub(__m128 a, __m128 b) { return _mm_sub_ps(a, b); }
inline __m256 sub(__m256 a, __m256 b) { return _mm256_sub_ps(a, b); }
inline __m128 mul(__m128 a, __m128 b) { return _mm_mul_ps(a, b); }
inline __m256 mul(__m256 a, __m256 b) { return _mm256_mul_ps(a, b); }
inline __m128 div(__m128 a, __m128 b) { return _mm_div_ps(a, b); }
inline __m256 div(__m256 a, __m256 b) { return _mm256_div_ps(a, b); }
inline __m128 fma(__m128 a, __m128 c, __m128 b) { return _mm_fmadd_ps(a, c, b); }
inline __m256 fma(__m256 a, __m256 c, __m256 b) { return _mm256_fmadd_ps(a, c, b); }
inline __m128 fms(__m128 a, __m128 c, __m128 b) { return _mm_fmsub_ps(a, c, b); }
inline __m256 fms(__m256 a, __m256 c, __m256 b) { return _mm256_fmsub_ps(a, c, b); }
inline __m128 lesser(__m128 a, __m128 b) { return _mm_min_ps(a, b); }       // a < b ? a : b
inline __m256 lesser(__m256 a, __m256 b) { return _mm256_min_ps(a, b); }
inline __m128 greater(__m128 a, __m128 b) { return _mm_max_ps(a, b); }      // a > b ? a : b
inline __m256 greater(__m256 a, __m256 b) { return _mm256_max_ps(a, b); }
inline __m128 both(__m128 a, __m128 b) { return _mm_and_ps(a, b); }
inline __m256 both(__m256 a, __m256 b) { return _mm256_and_ps(a, b); }
inline __m128 either(__m128 a, __m128 b) { return _mm_or_ps(a, b); }
inline __m256 either(__m256 a, __m256 b) { return _mm256_or_ps(a, b); }
inline __m128 unless(__m128 no, __m128 a) { return _mm_andnot_ps(no, a); }
inline __m256 unless(__m256 no, __m256 a) { return _mm256_andnot_ps(no, a); }
inline __m128 choose(__m128 m, __m128 yes, __m128 no) { return _mm_blendv_ps(no, yes, m); }
inline __m256 choose(__m256 m, __m256 yes, __m256 no) { return _mm256_blendv_ps(no, yes, m); }
inline int bits(__m128 m) { return _mm_movemask_ps(m); }
inline int bits(__m256 m) { return _mm256_movemask_ps(m); }
inline __m128 mag(__m128 a) { return _mm_and_ps(a, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF))); }
inline __m256 mag(__m256 a) { return _mm256_and_ps(a, _mm256_castsi256_ps(_mm256_set1_epi32(0x7FFFFFFF))); }
template <int P> inline __m128 cmp(__m128 a, __m128 b) { return _mm_cmp_ps(a, b, P); }
template <int P> inline __m256 cmp(__m256 a, __m256 b) { return _mm256_cmp_ps(a, b, P); }
template <class V> V all(float);
template <> inline __m128 all<__m128>(float f) { return _mm_set1_ps(f); }
template <> inline __m256 all<__m256>(float f) { return _mm256_set1_ps(f); }
template <class V> inline V low_part(__m256 a);
template <> inline __m256 low_part<__m256>(__m256 a) { return a; }
template <> inline __m128 low_part<__m128>(__m256 a) { return _mm256_castps256_ps128(a); }
template <class V> inline V low_part(__m128 a);
template <> inline __m128 low_part<__m128>(__m128 a) { return a; }
template <> inline __m256 low_part<__m256>(__m128 a) { return _mm256_set_m128(a, a); }

inline float least(__m128 v)
{
    v = _mm_min_ps(v, _mm_movehl_ps(v, v));
    return _mm_cvtss_f32(_mm_min_ss(v, _mm_shuffle_ps(v, v, 1)));
}
inline float most(__m128 v)
{
    v = _mm_max_ps(v, _mm_movehl_ps(v, v));
    return _mm_cvtss_f32(_mm_max_ss(v, _mm_shuffle_ps(v, v, 1)));
}
inline float least(__m256 v) { return least(_mm_min_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1))); }
inline float most(__m256 v) { return most(_mm_max_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1))); }

enum { APART = 0, GO_ON = 1, HARD = 2 };
constexpr float kMargin = 1e-6f;        // of the sizes that went into a sum: some eight times one rounding

// One lot of a triangle's own axes (p x q, lane by lane). t0, t1: the entry and exit times so far.
template <class V>
inline int lot(const Query& q, V px, V py, V pz, V qx, V qy, V qz, const __m128* vx, const __m128* vy, const __m128* vz, float* t0, float* t1)
{
    const V ax = fms(py, qz, mul(pz, qy)), ay = fms(pz, qx, mul(px, qz)), az = fms(px, qy, mul(py, qx));
    const V m = fma(az, az, fma(ax, ax, mul(ay, ay)));
    auto along = [&](V x, V y, V z) { return fma(az, z, fma(ax, x, mul(ay, y))); };
    const V r = fma(low_part<V>(q.ez), mag(along(low_part<V>(q.zx), low_part<V>(q.zy), low_part<V>(q.zz))),
                    fma(low_part<V>(q.ex), mag(along(low_part<V>(q.xx), low_part<V>(q.xy), low_part<V>(q.xz))),
                        mul(low_part<V>(q.ey), mag(along(low_part<V>(q.yx), low_part<V>(q.yy), low_part<V>(q.yz))))));
    const V p0 = along(low_part<V>(vx[0]), low_part<V>(vy[0]), low_part<V>(vz[0])),
            p1 = along(low_part<V>(vx[1]), low_part<V>(vy[1]), low_part<V>(vz[1])),
            p2 = along(low_part<V>(vx[2]), low_part<V>(vy[2]), low_part<V>(vz[2]));
    const V s = along(low_part<V>(q.sx), low_part<V>(q.sy), low_part<V>(q.sz)),
            e = along(low_part<V>(q.tx), low_part<V>(q.ty), low_part<V>(q.tz));
    const V lo0 = sub(lesser(p0, lesser(p1, p2)), r), hi0 = add(greater(greater(p2, p1), p0), r);
    const V slack = mul(add(add(mag(lo0), mag(hi0)), add(r, mag(s))), all<V>(kMargin));
    const V lo = sub(lo0, slack), hi = add(hi0, slack);
    const V d = sub(e, s), ad = mag(d);
    const V valid = cmp<_CMP_NLT_UQ>(m, all<V>(q.tiny2_up));
    const V zone = unless(cmp<_CMP_GE_OQ>(ad, all<V>(q.parallel)), valid);
    const V par = unless(cmp<_CMP_GE_OQ>(ad, all<V>(q.tiny2_up)), zone);
    const V move = unless(par, valid);
    const V inv = div(all<V>(q.one), d);
    const V b = mul(sub(hi, s), inv), c = mul(sub(lo, s), inv);
    const V neg = cmp<_CMP_GE_OQ>(sub(all<V>(q.zero), d), all<V>(0.0f));
    const V le = choose(move, choose(neg, c, b), all<V>(q.highest)), en = choose(move, choose(neg, b, c), all<V>(q.lowest));
    if (__builtin_expect(bits(both(cmp<_CMP_UNORD_Q>(b, c), move)), 0)) {
        SAT_NOTE(0);
        return HARD;
    }
    const float ne = most(en), nl = least(le);
    const float a = *t0 < ne ? ne : *t0, z = nl < *t1 ? nl : *t1;
    if (z < a || z < q.zero) return APART;
    const V below = cmp<_CMP_LT_OQ>(s, lo), above = cmp<_CMP_GT_OQ>(s, hi);
    if (bits(both(par, either(below, above)))) return APART;
    if (__builtin_expect(bits(zone), 0)) {
        const V wide = add(slack, all<V>(q.parallel + q.parallel));
        const V near_lo = both(cmp<_CMP_LT_OQ>(s, add(lo0, slack)), cmp<_CMP_GT_OQ>(s, sub(lo0, wide))),
                near_hi = both(cmp<_CMP_GT_OQ>(s, sub(hi0, slack)), cmp<_CMP_LT_OQ>(s, add(hi0, wide)));
        if (bits(both(zone, either(near_lo, near_hi)))) {
            SAT_NOTE(1);
            return HARD;
        }
    }
    *t0 = a, *t1 = z;
    return GO_ON;
}

inline __m128 splat(float f) { return _mm_set1_ps(f); }
// as the lifted code rounds: to double, then to float
inline __m128 twice(__m256d v) { return _mm256_cvtpd_ps(v); }
inline __m128 fma_twice(__m128 a, __m128 c, __m128 b) { return twice(_mm256_fmadd_pd(_mm256_cvtps_pd(a), _mm256_cvtps_pd(c), _mm256_cvtps_pd(b))); }
inline __m128 fms_twice(__m128 a, __m128 c, __m128 b) { return twice(_mm256_fmsub_pd(_mm256_cvtps_pd(a), _mm256_cvtps_pd(c), _mm256_cvtps_pd(b))); }
#endif

inline bool finite3(const V3& v) { return fabsf(v.x) < 1e30f && fabsf(v.y) < 1e30f && fabsf(v.z) < 1e30f; }

// The box and its path. x, y, z: its axes; ext: half its size along them.
template <class M> __attribute__((noinline)) void prepare(Query& q, const V3& x, const V3& y, const V3& z, const V3& ext, const V3& start, const V3& end)
{
    constexpr uint32_t k = 0x272E30;
    q.lowest = d3_rf<M>(k), q.highest = d3_rf<M>(k + 4), q.one = d3_rf<M>(k + 8), q.tiny = d3_rf<M>(k + 12);
    q.zero = d3_rf<M>(k + 16), q.half = d3_rf<M>(k + 20);
    const uint64_t t2 = M::r64(k + 24);
    memcpy(&q.tiny2, &t2, 8);
    q.tiny2_up = (float)q.tiny2;
    if ((double)q.tiny2_up < q.tiny2) q.tiny2_up = nextafterf(q.tiny2_up, INFINITY);
    q.x = x, q.y = y, q.z = z, q.ext = ext, q.start = start, q.end = end;
    // the original reads the last constant only for an axis that is not nearly zero
    bool any = false;
    const V3 box[3] = { cross(q.y, q.x), cross(q.z, q.y), cross(q.x, q.z) };
    for (const V3& a : box) any |= !((double)fma1(a.z, a.z, fma1(a.x, a.x, a.y * a.y)) < q.tiny2);
    q.slow = !any || !finite3(q.x) || !finite3(q.y) || !finite3(q.z) || !finite3(q.ext) || !finite3(q.start) || !finite3(q.end);
    q.parallel = any ? d3_rf<M>(k + 32) : 1e-4f;
#if defined(__AVX2__) && defined(__FMA__)
    const __m128 ax = _mm_setr_ps(box[0].x, box[1].x, box[2].x, box[2].x), ay = _mm_setr_ps(box[0].y, box[1].y, box[2].y, box[2].y),
                 az = _mm_setr_ps(box[0].z, box[1].z, box[2].z, box[2].z);
    auto along = [&](const V3& v) { return fma_twice(az, splat(v.z), fma_twice(ax, splat(v.x), mul(ay, splat(v.y)))); };
    const __m128 r = fma(splat(q.ext.z), mag(along(q.z)), fma(splat(q.ext.x), mag(along(q.x)), mul(splat(q.ext.y), mag(along(q.y)))));
    const __m128 s = along(q.start), d = sub(along(q.end), s), ad = mag(d), m = fma_twice(az, az, fma_twice(ax, ax, mul(ay, ay)));
    const __m128 valid = cmp<_CMP_NLT_UQ>(m, splat(q.tiny2_up));
    const __m128 zone = unless(cmp<_CMP_GE_OQ>(ad, splat(q.parallel)), valid), par = unless(cmp<_CMP_GE_OQ>(ad, splat(q.tiny2_up)), zone);
    const __m128 move = unless(par, valid), inv = div(splat(q.one), d), neg = cmp<_CMP_GE_OQ>(sub(splat(q.zero), d), splat(0.0f));
    q.zone_bits = bits(zone);
    for (int i = 0; i < 3; i++) {
        const __m256i lane = _mm256_set1_epi32(i);
        auto one_of = [&](__m128 v) { return _mm256_permutevar8x32_ps(_mm256_castps128_ps256(v), lane); };
        q.first[i] = { one_of(ax), one_of(ay), one_of(az), one_of(r), one_of(s), one_of(add(r, mag(s))), one_of(inv), one_of(neg), one_of(move),
                       one_of(par), one_of(zone) };
    }
    auto row = [](float a, float b, float c) { return _mm256_setr_ps(0.0f, a, a, a, b, b, b, c); };
    q.px = row(q.x.x, q.y.x, q.z.x), q.py = row(q.x.y, q.y.y, q.z.y), q.pz = row(q.x.z, q.y.z, q.z.z);
    q.xx = all<__m256>(q.x.x), q.xy = all<__m256>(q.x.y), q.xz = all<__m256>(q.x.z);
    q.yx = all<__m256>(q.y.x), q.yy = all<__m256>(q.y.y), q.yz = all<__m256>(q.y.z);
    q.zx = all<__m256>(q.z.x), q.zy = all<__m256>(q.z.y), q.zz = all<__m256>(q.z.z);
    q.ex = all<__m256>(q.ext.x), q.ey = all<__m256>(q.ext.y), q.ez = all<__m256>(q.ext.z);
    q.sx = all<__m256>(q.start.x), q.sy = all<__m256>(q.start.y), q.sz = all<__m256>(q.start.z);
    q.tx = all<__m256>(q.end.x), q.ty = all<__m256>(q.end.y), q.tz = all<__m256>(q.end.z);
#endif
}

#if defined(__AVX2__) && defined(__FMA__)
// The ten axes after the box's own: true if it takes func_00272E58 to tell. t0, t1: entry and exit so far.
__attribute__((noinline)) static bool sat_rest(const Query& q, __m128 v0, __m128 v1, __m128 v2, float t0, float t1, float best)
{
    SAT_NOTE(4);
    const __m128 vx[3] = { _mm_shuffle_ps(v0, v0, 0x00), _mm_shuffle_ps(v1, v1, 0x00), _mm_shuffle_ps(v2, v2, 0x00) },
                 vy[3] = { _mm_shuffle_ps(v0, v0, 0x55), _mm_shuffle_ps(v1, v1, 0x55), _mm_shuffle_ps(v2, v2, 0x55) },
                 vz[3] = { _mm_shuffle_ps(v0, v0, 0xAA), _mm_shuffle_ps(v1, v1, 0xAA), _mm_shuffle_ps(v2, v2, 0xAA) };
    // the edges, made unit length (safe_normal), in the lanes 1, 0, 1, 2
    __m128 x = sub(v2, v1), y = sub(v1, v0), z = x, w = sub(v0, v2);
    _MM_TRANSPOSE4_PS(x, y, z, w);
    const __m128 m = fma(z, z, fma(x, x, mul(y, y)));
    {
        const __m256d md = _mm256_cvtps_pd(m), e = _mm256_div_pd(_mm256_set1_pd(1.0), _mm256_sqrt_pd(md));
        const __m128 a0 = _mm256_cvtpd_ps(_mm256_mul_pd(md, e)), b0 = _mm256_cvtpd_ps(_mm256_mul_pd(_mm256_set1_pd((double)q.half), e));
        const __m128 a1 = _mm256_cvtpd_ps(_mm256_fnmadd_pd(_mm256_cvtps_pd(a0), e, _mm256_set1_pd((double)q.one)));
        __m128 g = _mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd(a1), _mm256_cvtps_pd(b0), e));
        const __m128 one = splat(q.one), half = splat(q.half);
        for (int i = 0; i < 2; i++) g = fma(_mm_fnmadd_ps(mul(m, g), g, one), mul(half, g), g);
        const __m128 ok = cmp<_CMP_GE_OQ>(sub(m, splat(q.tiny)), splat(0.0f)), unit = cmp<_CMP_EQ_OQ>(m, one), nil = splat(q.zero);
        x = choose(unit, x, choose(ok, mul(x, g), nil));
        y = choose(unit, y, choose(ok, mul(y, g), nil));
        z = choose(unit, z, choose(ok, mul(z, g), nil));
    }
    // q: E1 E0 E1 E2 | E0 E1 E2 E0; p: E0 X X X | Y Y Y Z
    const __m256 qx = _mm256_set_m128(_mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 3, 2, 1)), x),
                 qy = _mm256_set_m128(_mm_shuffle_ps(y, y, _MM_SHUFFLE(1, 3, 2, 1)), y),
                 qz = _mm256_set_m128(_mm_shuffle_ps(z, z, _MM_SHUFFLE(1, 3, 2, 1)), z);
    const __m256 px = _mm256_blend_ps(q.px, _mm256_castps128_ps256(_mm_shuffle_ps(x, x, 1)), 1),
                 py = _mm256_blend_ps(q.py, _mm256_castps128_ps256(_mm_shuffle_ps(y, y, 1)), 1),
                 pz = _mm256_blend_ps(q.pz, _mm256_castps128_ps256(_mm_shuffle_ps(z, z, 1)), 1);
    int k = lot<__m256>(q, px, py, pz, qx, qy, qz, vx, vy, vz, &t0, &t1);
    if (k == APART) return false;
    if (k == GO_ON) {
        // Z x E1, Z x E2 (twice)
        const __m128 x2 = _mm_shuffle_ps(x, x, _MM_SHUFFLE(3, 2, 3, 2)), y2 = _mm_shuffle_ps(y, y, _MM_SHUFFLE(3, 2, 3, 2)),
                     z2 = _mm_shuffle_ps(z, z, _MM_SHUFFLE(3, 2, 3, 2));
        k = lot<__m128>(q, low_part<__m128>(q.zx), low_part<__m128>(q.zy), low_part<__m128>(q.zz), x2, y2, z2, vx, vy, vz, &t0, &t1);
        if (k == APART) return false;
        if (k == GO_ON) {
            SAT_NOTE(5);
            if (t0 > best + 0.001f) return false;      // not apart, but met too late (the times are a little early here)
        }
    }
    SAT_NOTE(2);
    return true;
}

// Up to five triangles (vertex addresses) against the box axes: the ones that are not apart, as bits. in, out: each
// one's entry and exit times; hard: the ones that only func_00272E58 can tell.
template <class M> inline int not_apart(const Query& q, const uint32_t* p0, const uint32_t* p1, const uint32_t* p2, int n, float* in, float* out, int* hard)
{
    const Lanes v0 = five<M>(p0), v1 = five<M>(p1), v2 = five<M>(p2);
    const __m256 low = all<__m256>(q.lowest), high = all<__m256>(q.highest), margin = all<__m256>(kMargin);
    __m256 t0 = low, t1 = high, gone = _mm256_setzero_ps(), sum = gone, touch = gone;
    for (const Query::Axis& a : q.first) {
        const Lanes ax = { a.x, a.y, a.z };
        const __m256 a0 = dot(ax, v0), a1 = dot(ax, v1), a2 = dot(ax, v2);
        sum = add(sum, add(add(a0, a1), a2));
        const __m256 lo0 = sub(lesser(a0, lesser(a1, a2)), a.r), hi0 = add(greater(greater(a2, a1), a0), a.r);
        const __m256 slack = mul(add(add(mag(lo0), mag(hi0)), a.rs), margin);
        const __m256 lo = sub(lo0, slack), hi = add(hi0, slack);
        const __m256 b = mul(sub(hi, a.s), a.inv), c = mul(sub(lo, a.s), a.inv);
        t0 = greater(t0, choose(a.move, choose(a.neg, b, c), low));
        t1 = lesser(t1, choose(a.move, choose(a.neg, c, b), high));
        gone = either(gone, both(a.par, either(cmp<_CMP_LT_OQ>(a.s, lo), cmp<_CMP_GT_OQ>(a.s, hi))));
        if (__builtin_expect(q.zone_bits, 0)) {
            const __m256 wide = add(slack, all<__m256>(q.parallel + q.parallel));
            const __m256 near_lo = both(cmp<_CMP_LT_OQ>(a.s, add(lo0, slack)), cmp<_CMP_GT_OQ>(a.s, sub(lo0, wide))),
                         near_hi = both(cmp<_CMP_GT_OQ>(a.s, sub(hi0, slack)), cmp<_CMP_LT_OQ>(a.s, add(hi0, wide)));
            touch = either(touch, both(a.zone, either(near_lo, near_hi)));
        }
    }
    gone = either(gone, either(cmp<_CMP_LT_OQ>(t1, t0), cmp<_CMP_LT_OQ>(t1, all<__m256>(q.zero))));
    const __m256 nan = cmp<_CMP_UNORD_Q>(sub(sum, sum), sum);
    _mm256_storeu_ps(in, t0);
    _mm256_storeu_ps(out, t1);
    *hard = q.slow ? 0xFF : bits(either(touch, nan));
    return (q.slow ? 0xFF : ~bits(unless(nan, gone))) & ((1 << n) - 1);
}

#endif

}  // namespace sat
