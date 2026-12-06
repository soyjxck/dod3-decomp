// A moving box or point against a convex body (FKConvexElem) and a whole set of bodies (FKAggregateGeom).
//
// Set: +00 +04 spheres, +0C +10 boxes, +18 +1C capsules, +24 +28 convex bodies (100 bytes each), +34 flags.
// Convex body: +00 +04 corners (12 bytes each), +18 +1C the same in another order, +24 +28 edge directions, +30 +34 face
//   normals, +3C +40 face planes (16 bytes), +48 bounding box (two corners).
// Every result is the same bits as the original's: fma1 and v4_madd2 round twice, as its fmadds does.
#pragma once
#include "cpu/decomp.h"
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace kconvex {

using d3v::V3;
using d3v::fma1;
using d3v::cross;

template <class M> inline double rd64(uint32_t ea) { const uint64_t v = M::r64(ea); double d; memcpy(&d, &v, 8); return d; }

// What a test against one body leaves (the fields of an FCheckResult it writes).
struct Hit {
    float time;
    V3 n;
    uint32_t item;
};

// The corners of one body, four at a time; read when the first axis needs them.
struct Corners {
    enum { kMost = 64 };
    uint32_t data;
    int32_t n;
    bool loaded, small;
    V4 x[kMost / 4], y[kMost / 4], z[kMost / 4];
};

template <class M> inline void load(Corners& c, uint32_t body)
{
    c.data = M::r32(body);
    c.n = (int32_t)M::r32(body + 4);
    c.loaded = true;
    c.small = c.n <= Corners::kMost;
    if (!c.small) return;
    for (int32_t i = 0; i < c.n; i += 4) {
        V4b b[4];
        const int32_t last = c.n - 1;
        for (int k = 0; k < 4; k++) {
            uint32_t w[4] = { 0, 0, 0, 0 };
            M::rd(c.data + (uint32_t)(i + k < last ? i + k : last) * 12, w, 12);
            memcpy(&b[k], w, 16);
        }
        const V4 p = (V4)v4_swap(b[0]), q = (V4)v4_swap(b[1]), r = (V4)v4_swap(b[2]), s = (V4)v4_swap(b[3]);
        const V4 a0 = V4_SHUF(p, q, 0, 4, 1, 5), a1 = V4_SHUF(r, s, 0, 4, 1, 5), a2 = V4_SHUF(p, q, 2, 6, 3, 7), a3 = V4_SHUF(r, s, 2, 6, 3, 7);
        c.x[i / 4] = V4_SHUF(a0, a1, 0, 1, 4, 5);
        c.y[i / 4] = V4_SHUF(a0, a1, 2, 3, 6, 7);
        c.z[i / 4] = V4_SHUF(a2, a3, 0, 1, 4, 5);
    }
}

// The least and the greatest place of the corners along an axis (starting from `lo` and `hi`).
template <class M> inline void span(const Corners& c, const V3& n, float& lo, float& hi)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    if (c.small) {
        const V4 nx = v4_splat(n.x), ny = v4_splat(n.y), nz = v4_splat(n.z);
        V4 l = v4_splat(lo), h = v4_splat(hi), odd = v4_splat(0.0f);
        for (int32_t i = 0; i < c.n; i += 4) {
            const int32_t k = i / 4;
            const V4 d = v4_madd2(nz, c.z[k], v4_madd2(nx, c.x[k], ny * c.y[k]));
            l = (V4)_mm_min_ps((__m128)l, (__m128)d);
            h = (V4)_mm_max_ps((__m128)h, (__m128)d);
            odd = (V4)((V4u)odd | (V4u)(d != d));
        }
        l = (V4)_mm_min_ps((__m128)l, (__m128)V4_SHUF(l, l, 2, 3, 0, 1));
        l = (V4)_mm_min_ps((__m128)l, (__m128)V4_SHUF(l, l, 1, 0, 3, 2));
        h = (V4)_mm_max_ps((__m128)h, (__m128)V4_SHUF(h, h, 2, 3, 0, 1));
        h = (V4)_mm_max_ps((__m128)h, (__m128)V4_SHUF(h, h, 1, 0, 3, 2));
        const float a = l[0], b = h[0];
        if (a != 0.0f && b != 0.0f && !v4_bits((V4u)odd)) {       // which zero, or a NaN: one by one
            lo = a;
            hi = b;
            return;
        }
    }
#endif
    for (int32_t i = 0; i < c.n; i++) {
        const V3 v = d3v::rd3<M>(c.data + (uint32_t)i * 12);
        const float d = fma1(n.z, v.z, fma1(n.x, v.x, n.y * v.y));
        lo = d - lo >= 0.0f ? lo : d;
        hi = d - hi >= 0.0f ? d : hi;
    }
}

struct Sweep {
    V3 start, end, extent, box[3];         // the moving box: from, to, half sizes, its three directions
    float enter, leave;
    V3 enter_n, leave_n;
    bool touching;
    V3 touch_n;
};

inline V3 neg(const V3& v) { return { -v.x, -v.y, -v.z }; }
// fnmadds and fnmsubs turn the sign of their result, but not a NaN's
inline float turned(float r) { return r != r ? r : -r; }

// 0120D530: one separating axis; false when nothing can be hit.
template <class M> inline bool axis(Sweep& s, Corners& c, uint32_t body, const V3& n)
{
    if (!((double)fma1(n.z, n.z, fma1(n.x, n.x, n.y * n.y)) >= rd64<M>(0x0120D508))) return true;
    if (!c.loaded) load<M>(c, body);
    const float ay = __builtin_fabsf(d3v::dot(n, s.box[1])), ax = __builtin_fabsf(d3v::dot(n, s.box[0])), az = __builtin_fabsf(d3v::dot(n, s.box[2]));
    const float r = fma1(s.extent.z, az, fma1(s.extent.x, ax, s.extent.y * ay)), from = d3v::dot(n, s.start), to = d3v::dot(n, s.end);
    float lo = d3_rf<M>(0x0120D514), hi = d3_rf<M>(0x0120D510);
    const float tiny = d3_rf<M>(0x0120D518);
    span<M>(c, n, lo, hi);
    lo = lo - r;
    hi = hi + r;
    const float way = to - from, far_ = __builtin_fabsf(way);
    if (!(far_ >= tiny)) {
        if (lo > from) {
            const float t = lo - tiny;
            if (!(from <= t)) {
                s.touching = true;
                s.touch_n = neg(n);
            }
        }
        if (hi < from) {
            const float t = hi + tiny;
            if (!(from >= t)) {
                s.touching = true;
                s.touch_n = n;
            }
        }
        if (!((double)far_ >= rd64<M>(0x0120D520))) return !(lo > from) && !(hi < from);
    }
    const float one = d3_rf<M>(0x0120D528), zero = d3_rf<M>(0x0120D51C), inv = one / way;
    const float a = (hi - from) * inv, b = (lo - from) * inv;
    float in, out;
    V3 m;
    if (way <= zero) {
        in = a;
        out = b;
        m = n;
    } else {
        in = b;
        out = a;
        m = neg(n);
    }
    if (!(in <= s.enter)) {
        s.enter = in;
        s.enter_n = m;
    }
    if (!(out >= s.leave)) {
        s.leave = out;
        s.leave_n = neg(m);
    }
    if (!(s.leave >= s.enter)) return false;
    return !(s.leave < zero);
}

template <class M> inline V3 unit(V3 v)
{
    d3v::safe_normal(d3_rf<M>(0x005E8730), d3_rf<M>(0x005E8734), d3_rf<M>(0x005E8718), d3_rf<M>(0x005E8738), v);
    return v;
}

// 005E8740: the box (or, with no size, the point) against one body. `hit.time` is the latest time that counts.
template <class M> inline void convex(uint32_t body, Hit& hit, const V3* box, const V3& end, const V3& start, const V3& extent, bool no_touch)
{
    if (!M::r32(body + 0x1C)) return;
    const int32_t planes = (int32_t)M::r32(body + 0x40);
    if (!planes) return;
    const float zero = d3_rf<M>(0x005E8718);
    if (extent.x == zero && extent.y == zero && extent.z == zero) {
        const V3 dir = { end.x - start.x, end.y - start.y, end.z - start.z };
        float leave = d3_rf<M>(0x005E871C), enter = d3_rf<M>(0x005E8720);
        const double eps = rd64<M>(0x005E8728);
        V3 n = { zero, zero, zero };
        const uint32_t p = M::r32(body + 0x3C);
        for (int32_t i = 0; i < planes; i++) {
            const uint32_t at = p + (uint32_t)i * 16;
            const V3 q = d3v::rd3<M>(at);
            const float off = fma1(q.z, start.z, fma1(q.x, start.x, q.y * start.y)) - d3_rf<M>(at + 12),
                        way = fma1(q.z, dir.z, fma1(q.x, dir.x, q.y * dir.y));
            if (!((double)__builtin_fabsf(way) >= eps)) {
                if (off > zero) return;
                continue;
            }
            const float t = -off / way;
            if (way > zero) leave = leave - t >= 0.0f ? t : leave;
            else if (t > enter) {
                enter = t;
                n = q;
            }
            if (!(leave >= enter)) return;
            if (leave < zero) return;
        }
        if (!(enter <= hit.time)) return;
        if (!(enter < zero)) {
            hit.time = enter;
            hit.n = n;
            return;
        }
        hit.time = 0.0f;
        V3 u = unit<M>(dir);
        hit.n = neg(u);
        const float len = u.x * u.x + u.y * u.y + u.z * u.z;
        if (!((double)len >= eps)) hit.n = { 0.0f, 0.0f, 1.0f };
        return;
    }
    Sweep s;
    s.start = start;
    s.end = end;
    s.extent = extent;
    s.box[0] = box[0];
    s.box[1] = box[1];
    s.box[2] = box[2];
    const uint32_t least = 0xFF7FC99Eu, most = 0x7F7FC99Eu;
    memcpy(&s.enter, &least, 4);
    memcpy(&s.leave, &most, 4);
    s.enter_n = { 0.0f, 0.0f, 0.0f };
    s.leave_n = { 0.0f, 0.0f, 0.0f };
    s.touching = false;
    s.touch_n = { 0.0f, 0.0f, 0.0f };
    Corners c;
    c.loaded = false;
    if (!axis<M>(s, c, body, cross(box[0], box[1]))) return;
    if (!axis<M>(s, c, body, cross(box[1], box[2]))) return;
    if (!axis<M>(s, c, body, cross(box[2], box[0]))) return;
    const int32_t faces = (int32_t)M::r32(body + 0x34);
    if (faces > 0) {
        const uint32_t p = M::r32(body + 0x30);
        for (int32_t i = 0; i < faces; i++)
            if (!axis<M>(s, c, body, d3v::rd3<M>(p + (uint32_t)i * 12))) return;
    }
    const int32_t edges = (int32_t)M::r32(body + 0x28);
    if (edges > 0) {
        const uint32_t p = M::r32(body + 0x24);
        for (int32_t i = 0; i < edges; i++) {
            const V3 e = d3v::rd3<M>(p + (uint32_t)i * 12);
            for (int k = 0; k < 3; k++)
                if (!axis<M>(s, c, body, cross(e, box[k]))) return;
        }
    }
    if (s.touching && !no_touch) {
        bool yes = s.enter <= hit.time;
        const V3 &t = s.touch_n, &n = s.enter_n;
        if (!yes) yes = t.x == n.x && t.y == n.y && t.z == n.z;
        if (!yes) yes = t.x == -n.x && t.y == -n.y && t.z == -n.z;
        if (yes) {
            hit.time = 0.0f;
            const V3 dir = unit<M>({ end.x - start.x, end.y - start.y, end.z - start.z }), w = unit<M>(t);
            const float k = d3_rf<M>(0x005E873C);
            hit.n = unit<M>({ turned(fma1(dir.x, k, -w.x)), turned(fma1(dir.y, k, -w.y)), turned(fma1(dir.z, k, -w.z)) });
            return;
        }
    }
    if (!(s.enter <= hit.time)) return;
    if (!(s.enter < zero)) {
        hit.time = s.enter;
        hit.n = s.enter_n;
        return;
    }
    const V3 dir = unit<M>({ end.x - start.x, end.y - start.y, end.z - start.z });
    if (!(s.leave >= -s.enter)) {
        const V3 m = unit<M>(s.leave_n);
        const float d = fma1(dir.z, m.z, fma1(dir.x, m.x, dir.y * m.y));
        if (!(d <= zero)) {
            hit.time = 1.0f;
            return;
        }
    }
    hit.item = 1;
    hit.time = zero;
    hit.n = neg(dir);
}

// FMatrix::Inverse (00F10A38).
template <class M> inline void inverse(const V4* m, V4* out)
{
    const V4 zero = v4_splat(0.0f), one = v4_ldsplat<M>(0x000F76A0);
    const auto mul = [&](V4 a, V4 c) { return v4_madd(a, c, zero); };
    const auto nmul = [&](V4 a, V4 c) { return v4_nmsub(a, c, zero); };
    const V4 a7 = V4_SHUF(m[0], m[1], 0, 4, 2, 6), a3 = V4_SHUF(m[2], m[3], 0, 4, 2, 6), a2 = V4_SHUF(m[0], m[1], 1, 5, 3, 7),
             a4 = V4_SHUF(m[2], m[3], 1, 5, 3, 7);
    const auto p4 = [](V4 v) { return V4_SHUF(v, v, 1, 0, 3, 2); };
    const auto p5 = [](V4 v) { return V4_SHUF(v, v, 3, 2, 1, 0); };
    const auto turn = [](V4 v) { return V4_SHUF(v, v, 2, 3, 0, 1); };
    V4 v6 = V4_SHUF(a7, a3, 2, 3, 6, 7);
    const V4 v5 = V4_SHUF(a4, a2, 2, 3, 6, 7), v2 = V4_SHUF(a4, a2, 0, 1, 4, 5), v3 = V4_SHUF(a7, a3, 0, 1, 4, 5);
    V4 v11 = mul(v6, v5), v4 = mul(v2, v6);
    V4 v14 = mul(turn(v2), v5);
    v6 = turn(v6);
    V4 v13 = p4(v11);
    v11 = p5(v11);
    V4 v0 = nmul(v2, v13), v1 = p4(v4);
    v13 = nmul(v3, v13);
    v4 = p5(v4);
    V4 v7 = p4(v14);
    v0 = v4_madd(v2, v11, v0);
    v11 = v4_madd(v3, v11, v13);
    V4 v9 = v4_madd(v5, v1, v0);
    v0 = p5(v14);
    v1 = mul(v3, v1);
    v14 = mul(v3, v7);
    v9 = v4_nmsub(v5, v4, v9);
    v4 = v4_nmsub(v3, v4, v1);
    v13 = v4_nmsub(v3, v0, v14);
    v1 = mul(v3, v2);
    v7 = v4_madd(v6, v7, v9);
    v9 = turn(v11);
    v11 = mul(v3, v5);
    v4 = turn(v4);
    v13 = turn(v13);
    v14 = p4(v1);
    v1 = p5(v1);
    v13 = v4_nmsub(v5, v14, v13);
    v4 = v4_madd(v6, v14, v4);
    v14 = mul(v3, v6);
    v7 = v4_nmsub(v6, v0, v7);
    v0 = p4(v11);
    v11 = p5(v11);
    v9 = v4_nmsub(v6, v0, v9);
    v13 = v4_madd(v5, v1, v13);
    v4 = v4_nmsub(v6, v1, v4);
    V4 v10 = p4(v14);
    V4 det = mul(v3, v7);
    v6 = v4_madd(v6, v11, v9);
    v13 = v4_madd(v2, v0, v13);
    v4 = v4_nmsub(v2, v10, v4);
    const V4 sum01 = V4_SPLAT(det, 0) + V4_SPLAT(det, 1), sum23 = V4_SPLAT(det, 2) + V4_SPLAT(det, 3);
    v6 = v4_madd(v5, v10, v6);
    v10 = p5(v14);
    det = sum01 + sum23;
    v9 = v4_nmsub(v2, v11, v13);
    const V4 r3 = v4_madd(v2, v10, v4), r1 = v4_nmsub(v5, v10, v6);
    const V4 e = v4_rcp(det);
    V4 k = v4_nmsub(det, e, one);
    k = v4_madd(k, e, e);
    k = v4_sel(e, k, (V4u)(k == k));
    out[0] = mul(v7, k);
    out[1] = mul(r1, k);
    out[2] = mul(v9, k);
    out[3] = mul(r3, k);
}

// The sizes of the box around a box of half sizes `e` turned by m (FBox::TransformBy, 00104450: its Max - Min).
inline V4 turned_size(const V3& e, const V4* m)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    const auto lo = [](V4 a, V4 b) { return (V4)_mm_min_ps((__m128)a, (__m128)b); };
    const auto hi = [](V4 a, V4 b) { return (V4)_mm_max_ps((__m128)a, (__m128)b); };
#else
    const auto lo = [](V4 a, V4 b) { return v4_sel(b, a, (V4u)(a < b)); };
    const auto hi = [](V4 a, V4 b) { return v4_sel(b, a, (V4u)(a > b)); };
#endif
    V4 l = { 0, 0, 0, 0 }, h = l;
    for (int i = 0; i < 8; i++) {
        const V4 p = v4_madd(v4_splat(i & 4 ? e.z : -e.z), m[2], v4_madd(v4_splat(i & 2 ? e.y : -e.y), m[1], v4_splat(i & 1 ? e.x : -e.x) * m[0])) + m[3];
        l = i ? lo(l, p) : p;
        h = i ? hi(h, p) : p;
    }
    return h - l;
}

}  // namespace kconvex
