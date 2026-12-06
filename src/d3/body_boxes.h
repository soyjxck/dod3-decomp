/*
 * The box around a physics body's shapes, and the bone lookups it needs.
 *
 * USkeletalMeshComponent: +90 its matrix, +1B8 scale, +1BC scale per axis,
 * +1E4 the mesh, +250 bones (32 bytes each), +254 how many, +29C the component
 * whose bones are used instead, +2A0 the map to them, +2A4 its length.
 * URB_BodySetup: +48 the shapes (FKAggregateGeom): four arrays, spheres,
 * boxes, capsules (80 bytes each: a matrix, then sizes at +40) and convex
 * shapes (100 bytes each, their box at +48); +84 the bone's name.
 *
 * A box is 28 bytes: smallest x y z, largest x y z, a byte that says it holds
 * something.
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace d3b {
struct M44 { V4 r[4]; };
struct Box { V4 lo, hi; bool valid; };

/* 004C32C4: the bone's number by its name, from the mesh's hash table. */
template <class M> inline int32_t find_bone(uint32_t mesh, uint64_t name)
{
    const uint32_t size = name ? M::r32(mesh + 0xF4) : 0;
    if (!size) return -1;
    const uint32_t h = M::r32(mesh + 0xF0), data = M::r32(mesh + 0xBC);
    for (uint32_t e = M::r32((h ? h : mesh + 0xEC) + ((uint32_t)(name >> 32) & (size - 1)) * 4); e != 0xFFFFFFFFu;) {
        const uint32_t el = data + e * 20;
        if (M::r64(el) == name) return el ? (int32_t)M::r32(el + 8) : -1;
        e = M::r32(el + 12);
    }
    return -1;
}

/* 004CAB78: where the bone's rotation and place are kept; 0: nowhere, the matrix is the one that changes nothing. */
template <class M> inline uint32_t bone_atom(uint32_t comp, uint32_t bone)
{
    if (const uint32_t other = M::r32(comp + 0x29C)) {
        if (bone >= M::r32(comp + 0x2A4)) return 0;
        const uint32_t to = M::r32(M::r32(comp + 0x2A0) + bone * 4);
        if (to == 0xFFFFFFFFu || (int32_t)to >= (int32_t)M::r32(other + 0x254)) return 0;
        return M::r32(other + 0x250) + to * 32;
    }
    const uint32_t n = M::r32(comp + 0x254);
    return bone < n ? M::r32(comp + 0x250) + bone * 32 : 0;
}

/* a row times a matrix: x y z w of the row, one after the other */
inline V4 row(V4 a, const M44& m)
{
    return v4_madd(V4_SPLAT(a, 3), m.r[3], v4_madd(V4_SPLAT(a, 2), m.r[2], v4_madd(V4_SPLAT(a, 1), m.r[1], V4_SPLAT(a, 0) * m.r[0])));
}
inline M44 rows(V4 a, V4 b, V4 c, V4 d, const M44& m)
{
#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
    const __m256 m0 = _mm256_broadcast_ps((const __m128*)&m.r[0]), m1 = _mm256_broadcast_ps((const __m128*)&m.r[1]);
    const __m256 m2 = _mm256_broadcast_ps((const __m128*)&m.r[2]), m3 = _mm256_broadcast_ps((const __m128*)&m.r[3]);
    const __m256 p = _mm256_set_m128((__m128)b, (__m128)a), q = _mm256_set_m128((__m128)d, (__m128)c);
    const auto two = [&](__m256 x) {
        return _mm256_fmadd_ps(_mm256_permute_ps(x, 0xFF), m3, _mm256_fmadd_ps(_mm256_permute_ps(x, 0xAA), m2,
               _mm256_fmadd_ps(_mm256_permute_ps(x, 0x55), m1, _mm256_mul_ps(_mm256_permute_ps(x, 0x00), m0))));
    };
    M44 o;
    _mm256_storeu_ps((float*)&o.r[0], two(p));
    _mm256_storeu_ps((float*)&o.r[2], two(q));
    return o;
#else
    return {{row(a, m), row(b, m), row(c, m), row(d, m)}};
#endif
}

/* The bone's matrix in the world: the atom's, times the component's. */
template <class M> inline M44 bone_matrix(uint32_t atom, const M44& world, V4u wm)
{
    const V4 q = v4_ld<M>(atom), t = v4_ld<M>(atom + 16);
    const V4 s = V4_SPLAT(t, 3), w = V4_SPLAT(q, 3);
    const V4 q2 = s * (q + q);
    const V4 sq = q * q2;                                                   /* xX yY zZ */
    const V4 a = V4_SHUF(q, q, 0, 1, 0, 0) * V4_SHUF(q2, q2, 1, 2, 2, 0);   /* xY yZ xZ */
    const V4 b = V4_SHUF(q2, q2, 2, 0, 1, 0) * w;                           /* wZ wX wY */
    const V4 d = v4_andc(s - (V4_SHUF(sq, sq, 1, 0, 0, 0) + V4_SHUF(sq, sq, 2, 2, 1, 0)), wm);
    const V4 p = a + b, m = a - b;
    const V4 r0 = {d[0], p[0], m[2], d[3]}, r1 = {m[0], d[1], p[1], d[3]}, r2 = {p[2], m[1], d[2], d[3]};
    const V4 r3 = v4_sel(t, v4_ld<M>(0x015FBED0), wm);
    return rows(r0, r1, r2, r3, world);
}

/* The determinant, in the game's order of steps. */
inline float det3(const M44& m)
{
    const V4 a = m.r[0], b = m.r[1], c = m.r[2];
    const V4 p = V4_SHUF(a, b, 1, 5, 1, 1), q = V4_SHUF(c, b, 2, 2, 6, 6), u = V4_SHUF(a, b, 2, 6, 2, 2), v = V4_SHUF(c, b, 1, 1, 5, 5);
    const V4 f = v4_madd2(p, q, v4_neg(u * v));         /* ay cz - az cy, by cz - bz cy, ay bz - az by */
    return d3v::fma1(c[0], f[2], d3v::fma1(a[0], f[1], -(b[0] * f[0])));
}

/* 1 / sqrt of each, as the game works it out: an estimate (a double here) and three steps. */
inline V4 unit_factor(V4 len, V4 one, V4 tiny, V4 half)
{
    V4 a, b, g;
#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
    const __m256d l = _mm256_cvtps_pd((__m128)len), e = _mm256_div_pd(_mm256_set1_pd(1.0), _mm256_sqrt_pd(l));
    a = (V4)_mm256_cvtpd_ps(_mm256_mul_pd(l, e));
    b = (V4)_mm256_cvtpd_ps(_mm256_mul_pd(e, _mm256_cvtps_pd((__m128)half)));
    a = v4_neg((V4)_mm256_cvtpd_ps(_mm256_fmsub_pd(_mm256_cvtps_pd((__m128)a), e, _mm256_cvtps_pd((__m128)one))));
    g = (V4)_mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd((__m128)a), _mm256_cvtps_pd((__m128)b), e));
#else
    for (int i = 0; i < 4; i++) {
        const double e = 1.0 / sqrt((double)len[i]);
        a[i] = (float)((double)len[i] * e);
        b[i] = (float)(e * (double)half[i]);
        a[i] = (float)-__builtin_fma((double)a[i], e, -(double)one[i]);
        g[i] = (float)__builtin_fma((double)a[i], (double)b[i], e);
    }
#endif
    for (int i = 0; i < 2; i++) {
        a = len * g;
        b = g * half;
        a = v4_neg(v4_madd2(a, g, v4_neg(one)));
        g = v4_madd2(a, b, g);
    }
    return v4_sel(one, g, (V4u)(len - tiny >= (V4){0, 0, 0, 0}));
}

/* The three axes made one unit long. The last lanes are not worth anything afterwards. */
inline void unit_axes(M44& m, V4 one, V4 tiny, V4 half)
{
    const V4 ab = V4_SHUF(m.r[0], m.r[1], 0, 4, 1, 5), ab2 = V4_SHUF(m.r[0], m.r[1], 2, 6, 2, 6);
    const V4 x = V4_SHUF(ab, m.r[2], 0, 1, 4, 4), y = V4_SHUF(ab, m.r[2], 2, 3, 5, 5), z = V4_SHUF(ab2, m.r[2], 0, 1, 6, 6);
    const V4 k = unit_factor(v4_madd2(z, z, v4_madd2(x, x, y * y)), one, tiny, half);
    m.r[0] = m.r[0] * V4_SPLAT(k, 0);
    m.r[1] = m.r[1] * V4_SPLAT(k, 1);
    m.r[2] = m.r[2] * V4_SPLAT(k, 2);
}

/* vminfp: of -0 and +0 the smaller is -0; NaN when either is. */
#if defined(__SSE2__) && !defined(V4_PLAIN)
inline V4 vmin(V4 a, V4 b) { return (V4)_mm_or_ps(_mm_min_ps((__m128)a, (__m128)b), _mm_min_ps((__m128)b, (__m128)a)); }
#else
inline V4 vmin(V4 a, V4 b)
{
    V4 r;
    for (int i = 0; i < 4; i++)
        r[i] = a[i] != a[i] ? a[i] : b[i] != b[i] ? b[i] : a[i] == b[i] ? (signbit(a[i]) ? a[i] : b[i]) : a[i] < b[i] ? a[i] : b[i];
    return r;
}
#endif

/* 00104450: the box around a turned box. */
inline Box turned(V4 lo, V4 hi, const M44& m)
{
#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
    /* Two corners in each: the smaller and the larger x. What the plain minimum gets wrong (a zero's sign, a NaN) is
     * left to the slow form below. */
    const __m256 r0 = _mm256_broadcast_ps((const __m128*)&m.r[0]), r1 = _mm256_broadcast_ps((const __m128*)&m.r[1]);
    const __m256 r2 = _mm256_broadcast_ps((const __m128*)&m.r[2]), r3 = _mm256_broadcast_ps((const __m128*)&m.r[3]);
    const __m256 z0 = _mm256_broadcastss_ps((__m128)V4_SPLAT(lo, 2)), z1 = _mm256_broadcastss_ps((__m128)V4_SPLAT(hi, 2));
    const __m256 x = _mm256_mul_ps(_mm256_set_m128((__m128)V4_SPLAT(hi, 0), (__m128)V4_SPLAT(lo, 0)), r0);
    const __m256 p = _mm256_fmadd_ps(_mm256_broadcastss_ps((__m128)V4_SPLAT(lo, 1)), r1, x);
    const __m256 q = _mm256_fmadd_ps(_mm256_broadcastss_ps((__m128)V4_SPLAT(hi, 1)), r1, x);
    const __m256 c0 = _mm256_add_ps(_mm256_fmadd_ps(z0, r2, p), r3), c1 = _mm256_add_ps(_mm256_fmadd_ps(z1, r2, p), r3);
    const __m256 c2 = _mm256_add_ps(_mm256_fmadd_ps(z0, r2, q), r3), c3 = _mm256_add_ps(_mm256_fmadd_ps(z1, r2, q), r3);
    const __m256 n = _mm256_min_ps(_mm256_min_ps(c0, c1), _mm256_min_ps(c2, c3)), g = _mm256_max_ps(_mm256_max_ps(c0, c1), _mm256_max_ps(c2, c3));
    const __m128 n4 = _mm_min_ps(_mm256_castps256_ps128(n), _mm256_extractf128_ps(n, 1));
    const __m128 g4 = _mm_max_ps(_mm256_castps256_ps128(g), _mm256_extractf128_ps(g, 1));
    const __m256 nan = _mm256_or_ps(_mm256_cmp_ps(c0, c1, _CMP_UNORD_Q), _mm256_cmp_ps(c2, c3, _CMP_UNORD_Q));
    const __m128 zero = _mm_or_ps(_mm_cmpeq_ps(n4, _mm_setzero_ps()), _mm_cmpeq_ps(g4, _mm_setzero_ps()));
    if (!((_mm256_movemask_ps(nan) & 0x77) | (_mm_movemask_ps(zero) & 7))) return {(V4)n4, (V4)g4, true};
#endif
    const V4 x0 = V4_SPLAT(lo, 0) * m.r[0], x1 = V4_SPLAT(hi, 0) * m.r[0];
    const V4 y0 = V4_SPLAT(lo, 1), y1 = V4_SPLAT(hi, 1), zz0 = V4_SPLAT(lo, 2), zz1 = V4_SPLAT(hi, 2);
    V4 mn = {0, 0, 0, 0}, mx = mn;      /* (mx holds the largest, negated) */
    for (int k = 0; k < 4; k++) {
        const V4 xy = v4_madd(k & 2 ? y1 : y0, m.r[1], k & 1 ? x1 : x0);
        const V4 a = v4_madd(zz0, m.r[2], xy) + m.r[3], b = v4_madd(zz1, m.r[2], xy) + m.r[3];
        const V4 n = vmin(a, b), g = vmin(v4_neg(a), v4_neg(b));
        mn = k ? vmin(mn, n) : n;
        mx = k ? vmin(mx, g) : g;
    }
    return {v4_fix(mn), v4_fix(v4_neg(mx)), true};
}

/* FBox += FBox */
inline void join(Box& a, const Box& b)
{
    if (!b.valid) return;
    if (!a.valid) {
        a = b;
        return;
    }
    const V4 zero = {0, 0, 0, 0};
    a.lo = v4_sel(a.lo, b.lo, (V4u)(a.lo - b.lo >= zero));
    a.hi = v4_sel(b.hi, a.hi, (V4u)(a.hi - b.hi >= zero));
}

/* where a shape is: its matrix's last row, the place scaled */
inline V4 place(V4 r3, V4 scale, V4u wm) { return v4_sel(r3 * scale, r3, wm); }

/* 005ECC78: the box around all of a body's shapes. */
template <class M> inline Box shapes_box(uint32_t geom, const M44& m, const float* scale)
{
    Box all = {{0, 0, 0, 0}, {0, 0, 0, 0}, false};
    const V4u wm = {0, 0, 0, 0xFFFFFFFFu};
    const float s1 = scale[0], s2 = scale[1], s3 = scale[2];
    const float near_enough = d3_rf<M>(0x003C2D60);
    if (!(fabsf(s1 - s2) >= near_enough) && !(fabsf(s2 - s3) >= near_enough)) {
        const V4 s = v4_splat(s1);
        const int32_t spheres = (int32_t)M::r32(geom + 4);
        for (int32_t i = 0; i < spheres; i++) {                 /* 005ECB70 */
            const uint32_t e = M::r32(geom) + (uint32_t)i * 80;
            const V4 c = row(place(v4_ld<M>(e + 0x30), s, wm), m), r = v4_ldsplat<M>(e + 0x40);
            join(all, {v4_fix(v4_nmsub(r, s, c)), v4_fix(v4_madd(r, s, c)), true});
        }
        const int32_t boxes = (int32_t)M::r32(geom + 0x10);
        for (int32_t i = 0; i < boxes; i++) {                   /* 005EC8E0 */
            const uint32_t e = M::r32(geom + 0xC) + (uint32_t)i * 80;
            const V4 r3 = place(v4_ld<M>(e + 0x30), s, wm);
            const M44 at = rows(v4_ld<M>(e), v4_ld<M>(e + 16), v4_ld<M>(e + 32), r3, m);
            const V4 f = s * v4_ldsplat<M>(0x005EC8D8);
            const V4 hi = f * (V4){d3_rf<M>(e + 0x40), d3_rf<M>(e + 0x44), d3_rf<M>(e + 0x48), 0};
            const V4 lo = (V4)((V4u)hi ^ (V4u)v4_ldsplat<M>(0x005EC8DC));
            join(all, turned(lo, hi, at));
        }
        const int32_t capsules = (int32_t)M::r32(geom + 0x1C);
        for (int32_t i = 0; i < capsules; i++) {                /* 005EC758 */
            const uint32_t e = M::r32(geom + 0x18) + (uint32_t)i * 80;
            const V4 c = v4_fix(row(place(v4_ld<M>(e + 0x30), s, wm), m)), axis = v4_fix(row(v4_ld<M>(e + 0x20), m));
            const V4 half = s * v4_ldsplat<M>(0x0025ACA0) * v4_ldsplat<M>(e + 0x44), r = v4_ldsplat<M>(e + 0x40);
            const V4 along = (V4)((V4u)axis & 0x7FFFFFFFu);
            const V4 lo = v4_neg(v4_madd2(along, half, v4_neg(c))), hi = v4_madd2(along, half, c);
            join(all, {v4_fix(v4_neg(v4_madd2(s, r, v4_neg(lo)))), v4_fix(v4_madd2(s, r, hi)), true});
        }
    }
    const int32_t convex = (int32_t)M::r32(geom + 0x28);
    if (convex > 0) {                                           /* 005E9370 */
        const V4 z0 = v4_splat(0) * m.r[0], o = v4_splat(0), w = v4_ldsplat<M>(0x0008C3F0);
        const V4 z1 = v4_madd(o, m.r[1], z0), z2 = v4_madd(o, m.r[2], z1);
        const M44 at = {{v4_madd(o, m.r[3], v4_madd(o, m.r[2], v4_madd(o, m.r[1], v4_splat(s1) * m.r[0]))),
                         v4_madd(o, m.r[3], v4_madd(o, m.r[2], v4_madd(v4_splat(s2), m.r[1], z0))),
                         v4_madd(o, m.r[3], v4_madd(v4_splat(s3), m.r[2], z1)), v4_madd(w, m.r[3], z2)}};
        for (int32_t i = 0; i < convex; i++) {
            const uint32_t e = M::r32(geom + 0x24) + (uint32_t)i * 100 + 0x48;
            if (!M::r8(e + 0x18)) continue;
            const V4 lo = {d3_rf<M>(e), d3_rf<M>(e + 4), d3_rf<M>(e + 8), 0}, hi = {d3_rf<M>(e + 12), d3_rf<M>(e + 16), d3_rf<M>(e + 20), 0};
            join(all, turned(lo, hi, at));
        }
    }
    return all;
}

/* A box as it is stored: the three bytes after the flag are whatever the original's frame had there. */
template <class M> inline void store_box(uint32_t ea, const Box& b, uint32_t frame_word)
{
    for (int i = 0; i < 3; i++) d3_wf<M>(ea + (uint32_t)i * 4, b.lo[i]);
    for (int i = 0; i < 3; i++) d3_wf<M>(ea + 12 + (uint32_t)i * 4, b.hi[i]);
    M::w32(ea + 24, (M::r32(frame_word) & 0xFFFFFFu) | (b.valid ? 0x01000000u : 0u));
}
}  // namespace d3b
