// The fit of a shadow's view to its subject (00767950): of all the edges of the subject's hull, the one along which a
// rectangle around the hull, seen along the light, is smallest. Eight edges at a time, each in its own lane, with the
// lifted code's order of steps (vmaddfp: one rounding), so every lane holds the bits that code would have had.
#pragma once
#include "d3/v4.h"

namespace shadow_fit {

typedef float V8 __attribute__((vector_size(32)));
typedef int32_t I8 __attribute__((vector_size(32)));
typedef uint32_t U8 __attribute__((vector_size(32)));

static inline V8 all(float f) { return (V8){f, f, f, f, f, f, f, f}; }
#if defined(__FMA__) && defined(__AVX2__) && !defined(V4_PLAIN)
static inline V8 madd(V8 a, V8 c, V8 b) { return (V8)_mm256_fmadd_ps((__m256)a, (__m256)c, (__m256)b); }
static inline V8 msub(V8 a, V8 c, V8 b) { return (V8)_mm256_fmsub_ps((__m256)a, (__m256)c, (__m256)b); }
static inline V8 root(V8 a) { return (V8)_mm256_sqrt_ps((__m256)a); }
static inline V8 pick(I8 m, V8 yes, V8 no) { return (V8)_mm256_blendv_ps((__m256)no, (__m256)yes, (__m256)m); }
#else
static inline V8 madd(V8 a, V8 c, V8 b) { for (int i = 0; i < 8; i++) a[i] = __builtin_fmaf(a[i], c[i], b[i]); return a; }
static inline V8 msub(V8 a, V8 c, V8 b) { for (int i = 0; i < 8; i++) a[i] = __builtin_fmaf(a[i], c[i], -b[i]); return a; }
static inline V8 root(V8 a) { for (int i = 0; i < 8; i++) a[i] = __builtin_sqrtf(a[i]); return a; }
static inline V8 pick(I8 m, V8 yes, V8 no) { return (V8)(((I8)yes & m) | ((I8)no & ~m)); }
#endif
static inline V8 flip(V8 a, uint32_t mask) { return (V8)((U8)a ^ mask); }
static inline V8 nmsub(V8 a, V8 c, V8 b) { return flip(msub(a, c, b), 0x80000000u); }
static inline float nmsub1(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }

struct Constants {
    float big, one, tiny, half, low, two, step, least;
    uint32_t sign;
};
template <class M> Constants constants()
{
    const uint32_t k = 0x007678C0;
    return { d3_rf<M>(k), d3_rf<M>(k + 4), d3_rf<M>(k + 8), d3_rf<M>(k + 12), d3_rf<M>(k + 20), d3_rf<M>(k + 24), d3_rf<M>(k + 28),
             d3_rf<M>(k + 32), M::r32(k + 16) };
}

// x, y, z divided by their length, unless its square is exactly 1; zero when that is below "tiny".
static inline void normal(const Constants& k, V8& x, V8& y, V8& z)
{
    const V8 m = madd(z, z, madd(x, x, y * y)), one = all(k.one), half = all(k.half);
    V8 g = all(1.0f) / root(m);
    for (int i = 0; i < 3; i++) {
        const V8 a = m * g, b = half * g;
        g = madd(nmsub(a, g, one), b, g);
    }
    const I8 keep = m == one, gone = all(k.tiny) > m;
    x = pick(keep, x, (V8)((I8)(x * g) & ~gone));
    y = pick(keep, y, (V8)((I8)(y * g) & ~gone));
    z = pick(keep, z, (V8)((I8)(z * g) & ~gone));
}

struct Edges { V8 x0, y0, z0, x1, y1, z1; };

// One group of eight edges, measured.
struct Group {
    alignas(32) float ax[8], ay[8], az[8], bx[8], by[8], bz[8], min1[8], max1[8], min2[8], max2[8], w[8], h[8], area[8];
};
static inline void measure(const Constants& k, const float* d, const Edges& e, const float* px, const float* py, const float* pz,
                           int points, bool middle, Group& g)
{
    const V8 dx = all(d[0]), dy = all(d[1]), dz = all(d[2]);
    V8 ay = e.y1 - e.y0, ax = e.x1 - e.x0, az = e.z1 - e.z0;
    const V8 along = madd(az, dz, madd(ax, dx, ay * dy));
    ay = nmsub(dy, along, ay);
    ax = nmsub(dx, along, ax);
    az = nmsub(dz, along, az);
    normal(k, ax, ay, az);
    const uint32_t s = k.sign ^ 0x80000000u;
    V8 by = flip(msub(dz, ax, dx * az), s), bx = flip(msub(dy, az, dz * ay), s), bz = flip(msub(dx, ay, dy * ax), s);
    normal(k, bx, by, bz);
    V8 min1 = all(k.big), max1 = all(k.low), min2 = min1, max2 = max1;
    for (int i = 0; i < points; i++) {
        const V8 x = all(px[i]), y = all(py[i]), z = all(pz[i]);
        const V8 p = madd(z, az, madd(x, ax, y * ay)), q = madd(z, bz, madd(x, bx, y * by));
        min1 = pick(min1 >= p, p, min1);
        max1 = pick(max1 >= p, max1, p);
        min2 = pick(min2 >= q, q, min2);
        max2 = pick(max2 >= q, max2, q);
    }
    V8 w = max1 - min1, h = max2 - min2;
    if (!middle) {
        const U8 m = (U8)(I8){} + 0x7FFFFFFFu;
        const V8 a = (V8)((U8)max1 & m), b = (V8)((U8)min1 & m), c = (V8)((U8)max2 & m), f = (V8)((U8)min2 & m);
        w = pick(a >= b, a, b) * k.two;
        h = pick(c >= f, c, f) * k.two;
    }
    const V8 area = w * h;
    memcpy(g.ax, &ax, 32), memcpy(g.ay, &ay, 32), memcpy(g.az, &az, 32);
    memcpy(g.bx, &bx, 32), memcpy(g.by, &by, 32), memcpy(g.bz, &bz, 32);
    memcpy(g.min1, &min1, 32), memcpy(g.max1, &max1, 32), memcpy(g.min2, &min2, 32), memcpy(g.max2, &max2, 32);
    memcpy(g.w, &w, 32), memcpy(g.h, &h, 32), memcpy(g.area, &area, 32);
}

// The best edge so far. The two numbers kept from edge to edge, u and v, are the middle of the rectangle.
struct Best {
    float area, w, h, a[3], b[3], u, v;
    bool any;
};
static inline void choose(const Constants& k, const Group& g, int n, bool middle, Best& t)
{
    for (int i = 0; i < n; i++) {
        if (g.area[i] >= t.area - k.step || !(g.area[i] > k.least)) continue;
        t.area = g.area[i], t.w = g.w[i], t.h = g.h[i], t.any = true;
        t.a[0] = g.ax[i], t.a[1] = g.ay[i], t.a[2] = g.az[i];
        t.b[0] = g.bx[i], t.b[1] = g.by[i], t.b[2] = g.bz[i];
        if (middle) {
            t.u = (g.max1[i] + g.min1[i]) * k.half;
            t.v = (g.max2[i] + g.min2[i]) * k.half;
        }
        if (!(t.w >= t.h)) {
            const float u = t.u;
            t.u = -t.v, t.v = u;
        }
    }
}

static inline float inverse(float two, float e)
{
    float r = 1.0f / e;
    for (int i = 0; i < 3; i++) r = r * nmsub1(r, e, two);
    return r;
}

// The matrix of the chosen rectangle, its rows m[0] to m[3], and the returned ratio of its sides.
template <class M> float finish(const Constants& k, const float* d, const Best& t, V4 m[4])
{
    const float rw = inverse(k.two, t.w), rh = inverse(k.two, t.h);
    float a[3], b[3], ratio;
    for (int i = 0; i < 3; i++) a[i] = t.a[i] * k.two * rw, b[i] = t.b[i] * k.two * rh;
    if (t.w >= t.h) ratio = rh * t.w;
    else {
        ratio = rw * t.h;
        for (int i = 0; i < 3; i++) {
            const float x = a[i];
            a[i] = -b[i], b[i] = x;
        }
    }
    const V4 c0 = v4_ld<M>(0x007678F0), c1 = v4_ld<M>(0x00767900), c2 = v4_ld<M>(0x00767910), c3 = v4_ld<M>(0x00767920),
             z = v4_ld<M>(0x01A57100), zero = {0, 0, 0, 0}, at = {t.u, t.v, c3[2], c3[3]};
    for (int i = 0; i < 3; i++)
        m[i] = v4_madd(zero, at, v4_madd(v4_splat(d[i]), c2, v4_madd(v4_splat(b[i]), c1, v4_madd(v4_splat(a[i]), c0, z))));
    m[3] = v4_madd(v4_splat(k.one), at, v4_madd(zero, c2, v4_madd(zero, c1, v4_madd(zero, c0, z))));
    return ratio;
}

}  // namespace shadow_fit
