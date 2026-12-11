// D3FN 00630CC0 ShapesPointCheck ret=r3 unused=f1,v2 depth=3
// FKAggregateGeom::PointCheck: does a standing box (r7 its middle, r8 its half sizes) overlap one of a set of shapes (r3;
// r5 its matrix, r6 its scale), and which way is out? Boxes first, then convex bodies in the set's own space; the last
// one hit counts. r4: the result (08 place, 14 direction). With it 005E7DA0, 0120D2E0, 0062D7F8, 012AB968, 00104450.
// f1 stays unused=: past the scale test the original's is scratch of 005E7DA0 (box_check.h) or of a body's bounds and tests.
#include "d3/box_check.h"
#include "d3/kconvex.h"

D3_LIFTED_DECL(00630CC0);

using namespace d3box;

namespace {

// kconvex::inverse reads its 1.0 from where its own function has it; here it was read already.
struct One {
    static uint32_t r32(uint32_t) { return 0x3F800000u; }
};

// p*q - a*b, the second product rounded (vmaddfp, vnmsubfp and the sign turned)
inline float less(float p, float q, float a, float b) { return __builtin_fmaf(p, q, -(a * b)); }

// The box's three directions in the set's space, and the point, side by side.
struct Dots {
    V4 x, y, z;
};

struct Axis {
    float m, under, over;
    V3 n;
};

enum { kMost = 512 };

// 012AB968 without the depth: false when this axis parts them. An axis too short is left out.
template <class M> inline bool test(const Dots& d, const V3& ext, kconvex::Corners& corners, uint32_t body, const V3& n, double least, Axis* list, int& count)
{
    const float m = fma1(n.z, n.z, fma1(n.x, n.x, n.y * n.y));
    if (!((double)m >= least)) return true;
    if (!corners.loaded) kconvex::load<M>(corners, body);
    const V4 v = v4_madd2(v4_splat(n.z), d.z, v4_madd2(v4_splat(n.x), d.x, v4_splat(n.y) * d.y)), w = vabs(v);
    const float r = fma1(ext.z, w[2], fma1(ext.x, w[0], ext.y * w[1])), p = v[3];
    float hi = d3_rf<M>(0x012AB958), lo = d3_rf<M>(0x012AB95C);
    kconvex::span<M>(corners, n, lo, hi);
    lo = lo - r;
    hi = hi + r;
    if (lo > p || hi < p) return false;
    list[count++] = { m, p - lo, hi - p, n };
    return true;
}

// 0062D7F8. 0: apart, 1: overlap (time and direction), -1: too many axes
template <class M> inline int convex(uint32_t body, const V4* iv, const V4& point, const V3& ext, Out& out)
{
    const uint64_t lw = M::r64(0x012AB950);
    double least;
    memcpy(&least, &lw, 8);
    const V3 a[3] = { { iv[0][0], iv[0][1], iv[0][2] }, { iv[1][0], iv[1][1], iv[1][2] }, { iv[2][0], iv[2][1], iv[2][2] } };
    Dots d;
    turn3(iv, d.x, d.y, d.z);
    d.x[3] = point[0];
    d.y[3] = point[1];
    d.z[3] = point[2];
    kconvex::Corners corners;
    corners.loaded = false;
    Axis list[kMost];
    int count = 0;
    for (int k = 0; k < 3; k++)
        if (!test<M>(d, ext, corners, body, d3v::cross(a[k], a[(k + 1) % 3]), least, list, count)) return 0;
    const int32_t faces = (int32_t)M::r32(body + 0x34);
    if (faces > 0) {
        if (faces > 128) return -1;
        const uint32_t p = M::r32(body + 0x30);
        for (int32_t i = 0; i < faces; i++)
            if (!test<M>(d, ext, corners, body, d3v::rd3<M>(p + (uint32_t)i * 12), least, list, count)) return 0;
    }
    const int32_t edges = (int32_t)M::r32(body + 0x28);
    if (edges > 0) {
        if (edges > 120) return -1;
        const uint32_t p = M::r32(body + 0x24);
        for (int32_t i = 0; i < edges; i++) {
            const V3 e = d3v::rd3<M>(p + (uint32_t)i * 12);
            for (int k = 0; k < 3; k++)
                if (!test<M>(d, ext, corners, body, d3v::cross(e, a[k]), least, list, count)) return 0;
        }
    }
    uint32_t most = 0x7F7FC99Eu;
    float best;
    memcpy(&best, &most, 4);
    out.n = { 0.0f, 0.0f, 0.0f };
    out.time = best;
    if (!count) return 1;
    const float half = d3_rf<M>(0x012AB960), one = d3_rf<M>(0x012AB964);
    // as in d3box::overlap: lengths right to one part in a million first
    int won = -1;
    bool minus = false, alike = !(half == 0.5f && one == 1.0f);
    for (int i = 0; i < count && !alike; i += 4) {
        V4 m, u, o;
        const int n = count - i < 4 ? count - i : 4;
        m = v4_splat(1.0f);
        u = o = v4_splat(0.0f);
        for (int k = 0; k < n; k++) m[k] = list[i + k].m, u[k] = list[i + k].under, o[k] = list[i + k].over;
        const V4 len = v4_splat(1.0f) / v4_sqrt(m), v1 = u * len, v2 = o * len;
        for (int k = 0; k < n; k++) {
            const float w1 = v1[k], w2 = v2[k], slack = best * 1e-5f;
            alike |= !(__builtin_fabsf(w2 - best) > slack);
            if (w2 < best) {
                best = w2;
                won = i + k, minus = false;
                continue;
            }
            alike |= !(__builtin_fabsf(w1 - best) > slack);
            if (w1 < best) {
                best = w1;
                won = i + k, minus = true;
            }
        }
    }
    float inv = 0.0f;
    if (alike || won < 0) {
        memcpy(&best, &most, 4);
        won = -1;
        for (int i = 0; i < count; i++) {
            const float g = inverse_length(v4_splat(list[i].m), half, one)[0], q = best / g;
            if (!(list[i].under >= q)) {
                best = g * list[i].under;
                won = i, minus = true, inv = g;
            }
            if (list[i].over < q) {
                best = g * list[i].over;
                won = i, minus = false, inv = g;
            }
        }
        if (won < 0) return 1;
    } else {
        inv = inverse_length(v4_splat(list[won].m), half, one)[0];
        best = inv * (minus ? list[won].under : list[won].over);
    }
    const V3 n = list[won].n;
    out.time = best;
    if (minus) out.n = { -(n.x * inv), -(n.y * inv), -(n.z * inv) };
    else out.n = { n.x * inv, n.y * inv, n.z * inv };
    return 1;
}

// FBox::TransformBy (00104450) of the box around `at`: its least and greatest corner.
inline void bounds(V4 least, V4 most, const V4* m, V4& lo, V4& hi)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    const auto mn = [](V4 a, V4 b) { return (V4)_mm_min_ps((__m128)a, (__m128)b); };
    const auto mx = [](V4 a, V4 b) { return (V4)_mm_max_ps((__m128)a, (__m128)b); };
#else
    const auto mn = [](V4 a, V4 b) { return v4_sel(b, a, (V4u)(a < b)); };
    const auto mx = [](V4 a, V4 b) { return v4_sel(b, a, (V4u)(a > b)); };
#endif
    const V4 x0 = V4_SPLAT(least, 0) * m[0], x1 = V4_SPLAT(most, 0) * m[0];
    for (int i = 0; i < 4; i++) {
        const V4 xy = v4_madd(i & 2 ? V4_SPLAT(most, 1) : V4_SPLAT(least, 1), m[1], i & 1 ? x1 : x0);
        const V4 p = v4_madd(V4_SPLAT(least, 2), m[2], xy) + m[3], q = v4_madd(V4_SPLAT(most, 2), m[2], xy) + m[3];
        lo = i ? mn(lo, mn(p, q)) : mn(p, q);
        hi = i ? mx(hi, mx(p, q)) : mx(p, q);
    }
}

}  // namespace

template <class M> void d3_ShapesPointCheck(ppu_context* ctx)
{
    const uint32_t set = (uint32_t)ctx->gpr[3], res = (uint32_t)ctx->gpr[4], mat = (uint32_t)ctx->gpr[5], scale = (uint32_t)ctx->gpr[6],
                   loc_ea = (uint32_t)ctx->gpr[7], ext_ea = (uint32_t)ctx->gpr[8];
    const V3 s = { d3_rf<M>(scale), d3_rf<M>(scale + 4), d3_rf<M>(scale + 8) };
    const float tol = d3_rf<M>(0x00630C40);
    const bool even = !(__builtin_fabsf(s.x - s.y) >= tol) && !(__builtin_fabsf(s.y - s.z) >= tol);
    const bool some = even && (int32_t)M::r32(set + 0x10) > 0;
    const int32_t count = (int32_t)M::r32(set + 0x28);
    if (!some && count <= 0) {
        ctx->gpr[3] = 1;
        return;
    }
    V4 m[4];
    for (int i = 0; i < 4; i++) m[i] = v4_ld<M>(mat + 16 * i);
    const V3 l = d3v::rd3<M>(loc_ea), e = d3v::rd3<M>(ext_ea);
    Place p;
    p.at = (V4){ l.x, l.y, l.z, 0.0f };
    p.size = (V4){ e.x, e.y, e.z, 0.0f };
    const V4 sv = { s.x, s.y, s.z, 0.0f };
    if (!finite3(p.at) || !finite3(p.size) || !finite3(sv) || !finite3(m[0]) || !finite3(m[1]) || !finite3(m[2]) || !finite3(m[3])) {
        D3_LIFTED(M, ctx, 00630CC0);
        return;
    }
    d3bone::K k;
    k.nz = v4_splat(-0.0f);
    V3 place, n;
    bool hit = false;
    if (some) {
        const int r = boxes<M>(set, m, s, p, k, place, n);
        if (r < 0) {
            D3_LIFTED(M, ctx, 00630CC0);
            return;
        }
        hit = r != 0;
    }
    if (count > 0) {
        const V4 o = v4_splat(0.0f);
        V4 w[4], iv[4];                                 // the set's space to the world, and back
        w[0] = v4_madd(o, m[3], v4_madd(o, m[2], v4_madd(o, m[1], v4_splat(s.x) * m[0])));
        const V4 t0 = o * m[0], t1 = v4_madd(o, m[1], t0), t2 = v4_madd(o, m[2], t1);
        w[1] = v4_madd(o, m[3], v4_madd(o, m[2], v4_madd(v4_splat(s.y), m[1], t0)));
        w[2] = v4_madd(o, m[3], v4_madd(v4_splat(s.z), m[2], t1));
        w[3] = v4_madd(v4_splat(1.0f), m[3], t2);
        kconvex::inverse<One>(w, iv);
        if (d3_rf<M>(0x00630C44) != 1.0f || !finite3(iv[0]) || !finite3(iv[1]) || !finite3(iv[2]) || !finite3(iv[3])) {
            D3_LIFTED(M, ctx, 00630CC0);
            return;
        }
        const V4 point = v4_madd(v4_splat(l.z), iv[2], v4_madd(v4_splat(l.x), iv[0], v4_splat(l.y) * iv[1])) + iv[3];
        V4 lo, hi;
        bounds(p.at - p.size, p.at + p.size, iv, lo, hi);
        const uint32_t bodies = M::r32(set + 0x24);
        for (int32_t i = 0; i < count; i++) {
            const uint32_t body = bodies + (uint32_t)i * 100;
            if (d3_rf<M>(body + 0x48) > hi[0] || lo[0] > d3_rf<M>(body + 0x54) || d3_rf<M>(body + 0x4C) > hi[1] || lo[1] > d3_rf<M>(body + 0x58) ||
                d3_rf<M>(body + 0x50) > hi[2] || lo[2] > d3_rf<M>(body + 0x5C))
                continue;
            Out c;
            const int r = convex<M>(body, iv, point, e, c);
            if (r < 0) {
                D3_LIFTED(M, ctx, 00630CC0);
                return;
            }
            if (!r) continue;
            hit = true;
            float f[4][4];
            memcpy(f, w, sizeof f);
            const V4 cx = { less(f[1][1], f[2][2], f[1][2], f[2][1]), less(f[1][2], f[2][0], f[1][0], f[2][2]), less(f[1][0], f[2][1], f[1][1], f[2][0]), 0.0f };
            const V4 cy = { less(f[2][1], f[0][2], f[2][2], f[0][1]), less(f[2][2], f[0][0], f[2][0], f[0][2]), less(f[2][0], f[0][1], f[2][1], f[0][0]), 0.0f };
            const V4 cz = { less(f[0][1], f[1][2], f[0][2], f[1][1]), less(f[0][2], f[1][0], f[0][0], f[1][2]), less(f[0][0], f[1][1], f[0][1], f[1][0]), 0.0f };
            const float d7 = less(f[0][1], f[2][2], f[0][2], f[2][1]);
            const float det = __builtin_fmaf(f[2][0], cz[0], __builtin_fmaf(f[0][0], cx[0], -(f[1][0] * d7)));
            const V4 t = v4_splat(c.time), nl = { c.n.x, c.n.y, c.n.z, 0.0f }, at = v4_madd(nl, t, point);
            // the place: x, then z, then y
            const V4 q = v4_madd(V4_SPLAT(at, 1), w[1], v4_madd(V4_SPLAT(at, 2), w[2], v4_madd(V4_SPLAT(at, 0), w[0], w[3])));
            place = { q[0], q[1], q[2] };
            V4 v = v4_madd(V4_SPLAT(nl, 2), cz, v4_madd(V4_SPLAT(nl, 0), cx, V4_SPLAT(nl, 1) * cy));
            if (0.0f > det) v = v4_neg(v);
            const float len = __builtin_fmaf(v[2], v[2], __builtin_fmaf(v[0], v[0], v[1] * v[1]));
            if (len != 1.0f) {
                const float half = d3_rf<M>(0x00630CB8), tiny = d3_rf<M>(0x00630CB4);
                float g = 1.0f / __builtin_sqrtf(len);
                for (int j = 0; j < 3; j++) g = __builtin_fmaf(-__builtin_fmaf(len * g, g, -1.0f), half * g, g);
                v = v * v4_splat(g);
                if (tiny > len) v = v4_splat(0.0f);
            }
            n = { v[0], v[1], v[2] };
        }
    }
    if (hit) {
        if (!finite3((V4){ place.x + n.x, place.y + n.y, place.z + n.z, 0.0f })) {     // a NaN's sign is not the same
            D3_LIFTED(M, ctx, 00630CC0);
            return;
        }
        d3_wf<M>(res + 0x08, place.x);
        d3_wf<M>(res + 0x0C, place.y);
        d3_wf<M>(res + 0x10, place.z);
        d3_wf<M>(res + 0x14, n.x);
        d3_wf<M>(res + 0x18, n.y);
        d3_wf<M>(res + 0x1C, n.z);
    }
    ctx->gpr[3] = !hit;
}
template void d3_ShapesPointCheck<MemDirect>(ppu_context*);
template void d3_ShapesPointCheck<MemOverlay>(ppu_context*);
