// A box that stands still and is not turned (a place and its half sizes) against a turned box: do they overlap, and how
// far must the first go to be free (FKBoxElem::PointCheck, 005E7DA0, with its 15 separating axes, 0120D2E0).
//
// Box of a body (FKBoxElem, 80 bytes): +00 its matrix (four rows), +40 +44 +48 its sizes.
//
// `apart` is for sorting out: it says yes only when one of the 15 axes separates by more than any rounding could turn
// around. `overlap` gives the original's bits: fmadds rounds twice (v4_madd2). Both want numbers that are finite.
#pragma once
#include "d3/simd.h"
#include "d3/vec3_exact.h"
#include "d3/bone_matrix.h"

namespace d3box {

using d3v::V3;
using d3v::fma1;

inline V4 vabs(V4 a) { return (V4)((V4u)a & 0x7FFFFFFFu); }
inline V4 gt(V4 a, V4 b) { return (V4)(a > b); }
inline int bits(V4 m) { return v4_bits((V4u)m); }
// The same lane of three vectors side by side.
inline void turn3(const V4* a, V4& x, V4& y, V4& z)
{
    const V4 l = V4_SHUF(a[0], a[1], 0, 4, 1, 5), h = V4_SHUF(a[0], a[1], 2, 6, 3, 7);
    x = V4_SHUF(l, a[2], 0, 1, 4, 4);
    y = V4_SHUF(l, a[2], 2, 3, 5, 5);
    z = V4_SHUF(h, a[2], 0, 1, 6, 6);
}

// 1 / sqrt(m): the estimate and three Newton steps, as 0120D2E0 and 00978C48 write them (frsqrte is 1 / sqrt in double).
inline V4 inverse_length(V4 m, float half, float one)
{
#if D3_AVX2 && !defined(V4_PLAIN)
    const __m256d md = _mm256_cvtps_pd((__m128)m), o = _mm256_set1_pd(one), e = _mm256_div_pd(_mm256_set1_pd(1.0), _mm256_sqrt_pd(md));
    const __m128 b = _mm256_cvtpd_ps(_mm256_mul_pd(_mm256_set1_pd(half), e));
    __m128 a = _mm256_cvtpd_ps(_mm256_mul_pd(md, e));
    a = _mm256_cvtpd_ps(_mm256_fmsub_pd(_mm256_cvtps_pd(a), e, o));
    V4 g = (V4)_mm256_cvtpd_ps(_mm256_fmadd_pd(_mm256_cvtps_pd((__m128)v4_neg((V4)a)), _mm256_cvtps_pd(b), e));
#else
    V4 g;
    for (int i = 0; i < 4; i++) {
        const double e = 1.0 / sqrt((double)m[i]);
        float a = (float)((double)m[i] * e);
        const float b = (float)((double)half * e);
        a = -(float)__builtin_fma((double)a, e, -(double)one);
        g[i] = (float)__builtin_fma((double)a, (double)b, e);
    }
#endif
    const V4 h = v4_splat(half), o4 = v4_splat(-one);
    for (int i = 0; i < 2; i++) {
        const V4 c = v4_neg(v4_madd2(m * g, g, o4));
        g = v4_madd2(c, h * g, g);
    }
    return g;
}

struct Place { V4 at, size; };        // the standing box: its middle and half sizes (lane 3: 0)

// Surely apart? a: the turned box's three directions (lane 3 is not looked at), c its middle, h its half sizes. `far_`
// is what the numbers c came from may have been (for the rounding). Directions longer than 2 a component: says no.
inline bool apart(const V4* a, V4 c, V4 h, const Place& p, V4 far_)
{
    const V4 a0 = vabs(a[0]), a1 = vabs(a[1]), a2 = vabs(a[2]), hx = V4_SPLAT(h, 0), hy = V4_SPLAT(h, 1), hz = V4_SPLAT(h, 2);
    if (bits((V4)((V4u)gt(a0, v4_splat(2.0f)) | (V4u)gt(a1, v4_splat(2.0f)) | (V4u)gt(a2, v4_splat(2.0f)))) & 7) return false;
    const V4 ha = vabs(h), d = c - p.at;
    const V4 sum = V4_SPLAT(ha, 0) + V4_SPLAT(ha, 1) + V4_SPLAT(ha, 2);
    const V4 ext = p.size + v4_splat(4e-6f) * (vabs(c) + far_ + vabs(p.at) + vabs(p.size)) + v4_splat(3.2e-5f) * sum + v4_splat(1e-20f);
    // the world's directions
    if (bits(gt(vabs(d), v4_madd(hz, a2, v4_madd(hy, a1, v4_madd(hx, a0, ext))))) & 7) return true;
    V4 x, y, z;
    turn3(a, x, y, z);
    const V4 dx = V4_SPLAT(d, 0), dy = V4_SPLAT(d, 1), dz = V4_SPLAT(d, 2), ex = V4_SPLAT(ext, 0), ey = V4_SPLAT(ext, 1), ez = V4_SPLAT(ext, 2);
    const V4 ax = vabs(x), ay = vabs(y), az = vabs(z), least = v4_splat(1.01e-4f);
    // its own directions
    {
        V4 r = v4_madd(ez, az, v4_madd(ey, ay, ex * ax));
        r = v4_madd(hx, vabs(v4_madd(z, V4_SPLAT(a[0], 2), v4_madd(y, V4_SPLAT(a[0], 1), x * V4_SPLAT(a[0], 0)))), r);
        r = v4_madd(hy, vabs(v4_madd(z, V4_SPLAT(a[1], 2), v4_madd(y, V4_SPLAT(a[1], 1), x * V4_SPLAT(a[1], 0)))), r);
        r = v4_madd(hz, vabs(v4_madd(z, V4_SPLAT(a[2], 2), v4_madd(y, V4_SPLAT(a[2], 1), x * V4_SPLAT(a[2], 0)))), r);
        const V4 far1 = vabs(v4_madd(z, dz, v4_madd(y, dy, x * dx))), m = v4_madd(z, z, v4_madd(y, y, x * x));
        if (bits((V4)((V4u)gt(far1, r) & (V4u)gt(m, least))) & 7) return true;
    }
    // each of its directions across each of the world's: (0 z -y), (-z 0 x), (y -x 0)
    const auto across = [&](V4 u, V4 v, V4 au, V4 av, int iu, int iv, V4 du, V4 dv, V4 eu, V4 ev) {
        V4 r = v4_madd(eu, av, ev * au);
        for (int j = 0; j < 3; j++) {
            const V4 ju = v4_splat(a[j][iu]), jv = v4_splat(a[j][iv]);
            r = v4_madd(j == 0 ? hx : j == 1 ? hy : hz, vabs(v4_madd(ju, v, v4_neg(jv * u))), r);
        }
        const V4 far1 = vabs(v4_madd(du, v, v4_neg(dv * u))), m = v4_madd(u, u, v * v);
        return (bits((V4)((V4u)gt(far1, r) & (V4u)gt(m, least))) & 7) != 0;
    };
    return across(y, z, ay, az, 1, 2, dy, dz, ey, ez) || across(z, x, az, ax, 2, 0, dz, dx, ez, ex) || across(x, y, ax, ay, 0, 1, dx, dy, ex, ey);
}

struct Out { float time; V3 n; };

struct Numbers {                                // of 0120D2E0
    double least;
    float half, one;
    template <class M> static Numbers get()
    {
        const uint64_t v = M::r64(0x0120D2D0);
        Numbers k;
        memcpy(&k.least, &v, 8);
        k.half = k.one = 0.0f;
        return k;
    }
    template <class M> void rest()
    {
        half = d3_rf<M>(0x0120D2D8);
        one = d3_rf<M>(0x0120D2DC);
    }
    bool usual() const { return least == 0.0001 && half == 0.5f && one == 1.0f; }
};

// Finite, and far from what could overflow.
inline bool finite3(V4 v) { return (bits(gt(v4_splat(1e12f), vabs(v))) & 7) == 7; }

// The overlap itself. 0: apart. 1: they overlap, `out` filled. Wants finite numbers and the usual constants.
inline int overlap(const V4* a, V4 c, V4 h, const Place& p, Out& out)
{
    V4 x, y, z;
    turn3(a, x, y, z);
    const V4 hx = V4_SPLAT(h, 0), hy = V4_SPLAT(h, 1), hz = V4_SPLAT(h, 2), one = v4_splat(1.0f);
    const V4 cx = V4_SPLAT(c, 0), cy = V4_SPLAT(c, 1), cz = V4_SPLAT(c, 2), px = V4_SPLAT(p.at, 0), py = V4_SPLAT(p.at, 1), pz = V4_SPLAT(p.at, 2);
    const V4 ex = V4_SPLAT(p.size, 0), ey = V4_SPLAT(p.size, 1), ez = V4_SPLAT(p.size, 2);
    V4 under[5], over[5], m[5];                 // groups: its own directions, the world's, then across x, y, z
    const auto group = [&](int g, V4 d0, V4 d1, V4 d2, V4 mid, V4 ext, V4 at, V4 len) {
        const V4 r = v4_madd2(hz, d2, v4_madd2(hx, d0, hy * d1)), lo = (mid - r) - ext, hi = (mid + r) + ext;
        m[g] = len;
        under[g] = at - lo;
        over[g] = hi - at;
        const V4u skip = (V4u)(len <= v4_splat(1e-4f)), far_ = (V4u)(lo > at) | (V4u)(hi < at);
        return (v4_bits(far_ & ~skip) & 7) != 0;
    };
    const auto dot = [&](V4 qx, V4 qy, V4 qz) { return v4_madd2(z, qz, v4_madd2(x, qx, y * qy)); };
    // The world's directions are (1 0 0), (0 1 0), (0 0 1) with +0s (005E7DA0's stack 108..128), multiplied out as any
    // axis: y, then x, then z. Every step is exact, so only the sign of a 0 can come out other than the raw lane.
    const V4 ix = { 1.0f, 0.0f, 0.0f, 0.0f }, iy = { 0.0f, 1.0f, 0.0f, 0.0f }, iz = { 0.0f, 0.0f, 1.0f, 0.0f };
    const auto world = [&](V4 qx, V4 qy, V4 qz) { return iy * qy + ix * qx + iz * qz; };
    if (group(1, vabs(a[0]), vabs(a[1]), vabs(a[2]), world(cx, cy, cz), world(ex, ey, ez), world(px, py, pz), one)) return 0;
    if (group(0, vabs(dot(V4_SPLAT(a[0], 0), V4_SPLAT(a[0], 1), V4_SPLAT(a[0], 2))), vabs(dot(V4_SPLAT(a[1], 0), V4_SPLAT(a[1], 1), V4_SPLAT(a[1], 2))),
              vabs(dot(V4_SPLAT(a[2], 0), V4_SPLAT(a[2], 1), V4_SPLAT(a[2], 2))), dot(cx, cy, cz),
              v4_madd2(ez, vabs(z), v4_madd2(ex, vabs(x), ey * vabs(y))), dot(px, py, pz), v4_madd2(z, z, v4_madd2(x, x, y * y))))
        return 0;
    // across a direction of the world one component is 0: u is the one the code multiplies first (y before x before z).
    // The code makes all three as a*w - b*w' (w a world direction), so each is a lane, its negative or 0, with the sign of a
    // 0 as that gives it, and then multiplies the 0 one (w) in too, where it comes. A step with a 0 product or a 0 added
    // has nothing to round, so v4_madd is the code's fmadds there. The lengths and the d only lose a sign: as they were.
    const auto across = [&](int g, V4 u, V4 v, V4 w, int iu, int iv, V4 cu, V4 cv, V4 cw, V4 eu, V4 ev, V4 ew, V4 pu, V4 pv, V4 pw) {
        const auto sum = [g](V4 su, V4 sv, V4 sw, V4 qu, V4 qv, V4 qw) {
            if (g == 2) return v4_madd2(sv, qv, v4_madd(sw, qw, su * qu));   // y, x (0), z
            if (g == 3) return v4_madd2(sv, qv, v4_madd(su, qu, sw * qw));   // y (0), x, z
            return v4_madd(sw, qw, v4_madd2(sv, qv, su * qu));               // y, x, z (0)
        };
        V4 d[3];
        for (int j = 0; j < 3; j++) d[j] = vabs(v4_madd2(v, v4_splat(a[j][iv]), u * v4_splat(a[j][iu])));
        return group(g, d[0], d[1], d[2], sum(u, v, w, cu, cv, cw), sum(vabs(u), vabs(v), vabs(w), eu, ev, ew), sum(u, v, w, pu, pv, pw),
                     v4_madd2(v, v, u * u));
    };
    const V4 zero = v4_splat(0.0f), x0 = x * zero, y0 = y * zero, z0 = z * zero;
    if (across(2, z - x0, x0 - y, y0 - z0, 1, 2, cy, cz, cx, ey, ez, ex, py, pz, px)) return 0;   // (0 z -y)
    if (across(3, y0 - z, x - y0, z0 - x0, 0, 2, cx, cz, cy, ex, ez, ey, px, pz, py)) return 0;   // (-z 0 x)
    if (across(4, z0 - x, y - z0, x0 - y0, 1, 0, cy, cx, cz, ey, ex, ez, py, px, pz)) return 0;   // (y -x 0): y first
    // The shortest way out, the axes in the code's order. Both ways along an axis are compared with the best one before
    // the axis, so the second may take the place of a shorter first. First with lengths that are right to one part in a
    // million; when two ways are too much alike for that, again as the code does it.
    uint32_t most = 0x7F7FC99Eu;
    float best;
    memcpy(&best, &most, 4);
    int g0 = -1, k0 = 0;
    bool minus = false, alike = false;
    for (int g = 0; g < 5; g++) {
        const V4 len = g == 1 ? one : one / v4_sqrt(m[g]), v1 = under[g] * len, v2 = over[g] * len;
        const int skip = g == 1 ? 0 : bits((V4)(m[g] <= v4_splat(1e-4f)));
        for (int k = 0; k < 3; k++) {
            if (skip >> k & 1) continue;
            const float w1 = v1[k], w2 = v2[k], slack = best * 1e-5f;
            alike |= __builtin_fabsf(w2 - best) <= slack;
            if (w2 < best) {
                best = w2;
                g0 = g, k0 = k, minus = false;
                continue;
            }
            alike |= __builtin_fabsf(w1 - best) <= slack;
            if (w1 < best) {
                best = w1;
                g0 = g, k0 = k, minus = true;
            }
        }
    }
    V4 inv[5];
    if (__builtin_expect(alike || g0 < 0, 0)) {
        memcpy(&best, &most, 4);
        g0 = -1;
        for (int g = 0; g < 5; g++) {
            inv[g] = g == 1 ? one : inverse_length(m[g], 0.5f, 1.0f);
            for (int k = 0; k < 3; k++) {
                if (!((double)m[g][k] >= 0.0001)) continue;
                const float i1 = inv[g][k], a1 = under[g][k], a2 = over[g][k], q = best / i1;
                if (!(a1 >= q)) {
                    best = i1 * a1;
                    g0 = g, k0 = k, minus = true;
                }
                if (a2 < q) {
                    best = i1 * a2;
                    g0 = g, k0 = k, minus = false;
                }
            }
        }
    } else {
        inv[g0] = g0 == 1 ? one : inverse_length(m[g0], 0.5f, 1.0f);
        best = inv[g0][k0] * (minus ? under[g0][k0] : over[g0][k0]);
    }
    out.time = best;
    out.n = { 0.0f, 0.0f, 0.0f };
    if (g0 < 0) return 1;
    V3 n;
    if (g0 == 0) n = { a[k0][0], a[k0][1], a[k0][2] };
    else if (g0 == 1) n = { k0 == 0 ? 1.0f : 0.0f, k0 == 1 ? 1.0f : 0.0f, k0 == 2 ? 1.0f : 0.0f };
    else {
        const V3 w = { g0 == 2 ? 1.0f : 0.0f, g0 == 3 ? 1.0f : 0.0f, g0 == 4 ? 1.0f : 0.0f }, v = { a[k0][0], a[k0][1], a[k0][2] };
        n = { fma1(v.y, w.z, -(v.z * w.y)), fma1(v.z, w.x, -(v.x * w.z)), fma1(v.x, w.y, -(v.y * w.x)) };
    }
    const float i1 = inv[g0][k0];
    if (minus) out.n = { -(n.x * i1), -(n.y * i1), -(n.z * i1) };
    else out.n = { n.x * i1, n.y * i1, n.z * i1 };
    return 1;
}

// A row of one matrix times another.
inline V4 times(V4 e, const V4* m, V4 nz)
{
    V4 r = v4_madd(V4_SPLAT(e, 0), m[0], nz);
    r = v4_madd(V4_SPLAT(e, 1), m[1], r);
    r = v4_madd(V4_SPLAT(e, 2), m[2], r);
    return v4_madd(V4_SPLAT(e, 3), m[3], r);
}

// One body's box: its matrix and its half sizes.
struct Shape {
    V4 e[4], half;
};
template <class M> inline Shape shape(uint32_t e, float f)
{
    Shape s;
    for (int j = 0; j < 4; j++) s.e[j] = v4_ld<M>(e + 16 * j);
    s.half = (V4){ d3_rf<M>(e + 0x40) * f, d3_rf<M>(e + 0x44) * f, d3_rf<M>(e + 0x48) * f, 0.0f };
    return s;
}
inline void turned(const Shape& s, const V4* m, const V3& scale, V4 nz, V4* a, V4& c)
{
    const V4 sc = { scale.x, scale.y, scale.z, 1.0f };
    for (int j = 0; j < 3; j++) a[j] = times(s.e[j], m, nz);
    c = times(s.e[3] * sc, m, nz);
}

// The boxes of a set of bodies (the first half of FKAggregateGeom::PointCheck, 00630CC0). m: its matrix, s its scale, all
// three the same. 0: none overlaps, 1: one does (`place` and `n` as the last one left them), -1: numbers for the original.
template <class M> inline int boxes(uint32_t set, const V4* m, const V3& s, const Place& p, const d3bone::K& k, V3& place, V3& n)
{
    const int32_t count = (int32_t)M::r32(set + 0x10);
    if (count <= 0) return 0;
    const uint32_t data = M::r32(set + 0xC);
    const float f = s.x * d3_rf<M>(0x0025ACA0);
    int hit = 0;
    Numbers num = Numbers::get<M>();
    if (!finite3(m[0]) || !finite3(m[1]) || !finite3(m[2]) || !finite3(m[3]) || num.least != 0.0001) return -1;
    for (int32_t i = 0; i < count; i++) {
        const uint32_t e = data + (uint32_t)i * 80;
        const Shape sh = shape<M>(e, f);
        V4 a[3], c;
        turned(sh, m, s, k.nz, a, c);
        if (!finite3(a[0] + a[1] + a[2] + c + sh.half)) return -1;
        if (apart(a, c, sh.half, p, vabs(m[3]))) continue;
        num.template rest<M>();
        if (!num.usual()) return -1;
        Out o;
        if (!overlap(a, c, sh.half, p, o)) continue;
        hit = 1;
        n = o.n;
        place = { fma1(o.n.x, o.time, p.at[0]), fma1(o.n.y, o.time, p.at[1]), fma1(o.n.z, o.time, p.at[2]) };
    }
    return hit;
}

}  // namespace d3box
