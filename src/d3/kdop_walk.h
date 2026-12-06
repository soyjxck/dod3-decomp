// The two walks of a static mesh's collision tree: a line (func_012B1FF8) and a moving box (func_012B32D0). Nearer
// child first. The originals call themselves for each child; these are loops with a stack.
//
// C is where the query's numbers are and where a hit goes: GuestCheck, the engine's own structure in guest memory
// (d3/kdop.h), read as late as the original reads it, or what a caller keeps in host variables.
//   stop                                       one hit is enough
//   start() dir() inv() grow()                 four floats each (the fourth is not used); local_extent(), axes and the rest: V3
//   time()                                     of the best hit so far
//   mesh(&triangles, &vertices, &stride)       guest addresses
//   numbers<M>(ctx, addresses)                 where start, end, extent and the axes can be found in guest memory
//   take<M>(ctx, triangle, material, time, normal, point)
#pragma once
#include "d3/kdop.h"
#include "d3/sat_box_triangle.h"

#if defined(__AVX2__) && defined(__FMA__)
namespace kdop {
using d3v::Lanes;
using d3v::V3;
using d3v::fma1;

template <class M> struct GuestCheck {
    uint32_t at, result;
    bool stop;

    explicit GuestCheck(uint32_t check) : at(check), result(M::r32(check + kResult)), stop((M::r32(check + kFlags) & kStopAtAnyHit) != 0) {}
    __m128 start() const { return four<M>(at + kStart); }
    __m128 dir() const { return four<M>(at + kDir); }
    __m128 inv() const { return four<M>(at + kInvDir); }
    __m128 grow() const { return four<M>(at + kGrow); }
    V3 start3() const { return d3v::rd3<M>(at + kStart); }
    V3 end3() const { return d3v::rd3<M>(at + kEnd); }
    V3 local_extent() const { return d3v::rd3<M>(at + kLocalExtent); }
    V3 axis(int i) const { return d3v::rd3<M>(at + kAxisX + 12 * i); }
    V3 extent() const { return d3v::rd3<M>(M::r32(at + kExtent)); }
    float time() const { return d3_rf<M>(result + kTime); }
    void mesh(uint32_t* triangles, uint32_t* vertices, uint32_t* stride) const
    {
        *triangles = M::r32(M::r32(at + kTriangles));
        const uint32_t vb = M::r32(M::r32(at + kProvider) + 0xC);
        *vertices = M::r32(vb + 0x1C);
        *stride = M::r32(vb + 0x20);
    }
    sat::Addresses numbers(ppu_context*) const
    {
        return { at + kAxisX, at + kAxisY, at + kAxisZ, M::r32(at + kExtent), at + kStart, at + kEnd };
    }
    void take(ppu_context* ctx, uint32_t triangle, uint32_t material, float t, const V3& n, const V3& p)
    {
        d3_wf<M>(result + kTime, t);
        d3_wf<M>(at + kNormal, n.x);
        d3_wf<M>(at + kNormal + 4, n.y);
        d3_wf<M>(at + kNormal + 8, n.z);
        uint32_t mat, phys;
        ask<M>(ctx, M::r32(at + kProvider), triangle, material, p, &mat, &phys);
        M::w32(result + kMaterial, mat);
        M::w32(result + kItem, 0);
        M::w32(result + kPhysMaterial, phys);
    }
};

// ---- a line -------------------------------------------------------------------------------------------------------
template <class M, class C> struct LineWalk {
    ppu_context* ctx;
    C& c;
    bool ready = false, dir_ready = false;
    uint32_t triangles = 0, vertices = 0, stride = 0;
    float near_minus, near_plus, zero, one, tiny, half;     // 115AEC8..
    V3 s, e, d;
    float reach = INFINITY, longest;    // the largest coordinate about; the direction's largest

    LineWalk(ppu_context* x, C& y) : ctx(x), c(y) {}

    // One triangle, exactly as the original does it.
    __attribute__((noinline)) bool triangle(uint32_t tri)
    {
        using namespace d3v;
        const uint64_t t8 = M::r64(tri);
        const V3 v0 = rd3<M>(vertices + (uint32_t)(t8 >> 48) * stride), v1 = rd3<M>(vertices + ((uint32_t)(t8 >> 32) & 0xFFFF) * stride),
                 v2 = rd3<M>(vertices + ((uint32_t)(t8 >> 16) & 0xFFFF) * stride);
        // the plane
        const V3 a = { v1.x - v2.x, v1.y - v2.y, v1.z - v2.z }, b = { v0.x - v2.x, v0.y - v2.y, v0.z - v2.z };
        const V3 n = cross(a, b);
        const float w = dot(n, v0);
        const float ds = dot(n, s) - w, de = dot(n, e) - w;
        if ((!(ds >= near_minus) && de < near_minus) || (ds > near_plus && de > near_plus)) return false;
        const float t = ds / (ds - de);
        if (t < zero || !(t < c.time())) return false;
        direction();
        const V3 p = { fma1(d.x, t, s.x), fma1(d.y, t, s.y), fma1(d.z, t, s.z) };
        // the three sides
        auto beyond = [&](const V3& from, const V3& to) {
            const V3 g = { to.x - from.x, to.y - from.y, to.z - from.z };
            const V3 side = cross(n, g);
            return !(dot(side, p) - dot(side, from) < near_plus);
        };
        if (beyond(v0, v1) || beyond(v1, v2) || beyond(v2, v0)) return false;
        V3 u = n;
        safe_normal(one, tiny, zero, half, u);
        c.take(ctx, tri, (uint32_t)t8 & 0xFFFF, t, u, p);
        return true;
    }

    void direction()
    {
        if (dir_ready) return;
        dir_ready = true;
        alignas(16) float f[4];
        _mm_store_ps(f, c.dir());
        d = { f[0], f[1], f[2] };
        longest = fmaxf(fabsf(d.x), fmaxf(fabsf(d.y), fabsf(d.z)));
    }

    static __m256 size1(const Lanes& v)     // |x| + |y| + |z|
    {
        const __m256 m = _mm256_castsi256_ps(_mm256_set1_epi32(0x7FFFFFFF));
        return _mm256_add_ps(_mm256_add_ps(_mm256_and_ps(v.x, m), _mm256_and_ps(v.y, m)), _mm256_and_ps(v.z, m));
    }

    // Up to five triangles at once: a bit for each that the line may meet. The margins are many times what the two
    // ways of rounding can come to.
    int maybe(const uint64_t* t8, int n)
    {
        using namespace d3v;
        uint32_t p0[5], p1[5], p2[5];
        for (int i = 0; i < 5; i++) {
            p0[i] = vertices + (uint32_t)(t8[i] >> 48) * stride;
            p1[i] = vertices + ((uint32_t)(t8[i] >> 32) & 0xFFFF) * stride;
            p2[i] = vertices + ((uint32_t)(t8[i] >> 16) & 0xFFFF) * stride;
        }
        const Lanes v0 = five<M>(p0), v1 = five<M>(p1), v2 = five<M>(p2);
        // the planes
        const Lanes nn = cross(v1 - v2, v0 - v2);
        const __m256 w = dot(nn, v0), ds = _mm256_sub_ps(dot(nn, same(s)), w), de = _mm256_sub_ps(dot(nn, same(e)), w);
        const __m256 n1 = size1(nn), m = _mm256_mul_ps(n1, _mm256_set1_ps(reach * 2e-6f)), sign = _mm256_set1_ps(-0.0f);
        const __m256 plus = _mm256_add_ps(_mm256_set1_ps(near_plus), m), minus = _mm256_sub_ps(_mm256_set1_ps(near_minus), m);
        const __m256 off = _mm256_or_ps(_mm256_and_ps(_mm256_cmp_ps(ds, minus, _CMP_LT_OQ), _mm256_cmp_ps(de, minus, _CMP_LT_OQ)),
                                        _mm256_and_ps(_mm256_cmp_ps(ds, plus, _CMP_GT_OQ), _mm256_cmp_ps(de, plus, _CMP_GT_OQ)));
        const int some = ((1 << n) - 1) & ~_mm256_movemask_ps(off);
        if (!some) return 0;
        const __m256 inv = _mm256_div_ps(_mm256_set1_ps(1.0f), _mm256_sub_ps(ds, de)), t = _mm256_mul_ps(ds, inv);
        const __m256 tt = _mm256_add_ps(_mm256_set1_ps(1.0f), _mm256_andnot_ps(sign, t));
        const __m256 err = _mm256_mul_ps(tt, _mm256_fmadd_ps(_mm256_mul_ps(m, _mm256_set1_ps(4.0f)), _mm256_andnot_ps(sign, inv), _mm256_set1_ps(1e-6f)));
        const __m256 wrong = _mm256_or_ps(_mm256_cmp_ps(t, _mm256_xor_ps(err, sign), _CMP_LT_OQ),
                                          _mm256_cmp_ps(t, _mm256_add_ps(_mm256_set1_ps(c.time()), err), _CMP_GT_OQ));
        const int left = some & ~_mm256_movemask_ps(wrong);
        if (!left) return 0;
        direction();
        const Lanes p = { _mm256_fmadd_ps(_mm256_set1_ps(d.x), t, _mm256_set1_ps(s.x)), _mm256_fmadd_ps(_mm256_set1_ps(d.y), t, _mm256_set1_ps(s.y)),
                          _mm256_fmadd_ps(_mm256_set1_ps(d.z), t, _mm256_set1_ps(s.z)) };
        // how far off a point may be, and from it how far off the side tests
        const __m256 units = _mm256_fmadd_ps(_mm256_set1_ps(longest), _mm256_fmadd_ps(tt, _mm256_set1_ps(1e-5f), err), _mm256_set1_ps(reach * 1e-5f));
        const __m256 scale = _mm256_mul_ps(_mm256_add_ps(n1, n1), units), limit = _mm256_set1_ps(near_plus);
        auto beyond = [&](const Lanes& from, const Lanes& to) {
            const Lanes g = to - from, side = cross(nn, g);
            return _mm256_cmp_ps(_mm256_sub_ps(dot(side, p), dot(side, from)), _mm256_fmadd_ps(scale, size1(g), limit), _CMP_GT_OQ);
        };
        return left & ~_mm256_movemask_ps(_mm256_or_ps(beyond(v0, v1), _mm256_or_ps(beyond(v1, v2), beyond(v2, v0))));
    }

    __attribute__((noinline)) bool leaf(uint32_t first, int32_t count)
    {
        if (count <= 0) return false;
        if (!ready) {
            ready = true;
            constexpr uint32_t k = 0x115AEC8;
            near_minus = d3_rf<M>(k), near_plus = d3_rf<M>(k + 4), zero = d3_rf<M>(k + 8), one = d3_rf<M>(k + 12);
            tiny = d3_rf<M>(k + 16), half = d3_rf<M>(k + 20);
            c.mesh(&triangles, &vertices, &stride);
            s = c.start3();
            e = c.end3();
            const float ends[6] = { s.x, s.y, s.z, e.x, e.y, e.z };
            for (const float f : ends)
                if (!(fabsf(f) <= reach)) reach = fabsf(f);
        }
        bool any = false;
        // The check's memory holds what the original read, and that stops at the first hit when one is enough: there
        // one triangle at a time, so that nothing beyond is read.
        const int32_t step = M::overlay && c.stop ? 1 : 5;
        for (int32_t i = 0; i < count; i += step) {
            const int n = count - i < step ? count - i : step;
            const uint32_t from = triangles + (first + (uint32_t)i) * 8;
            uint64_t t8[5];
            for (int j = 0; j < 5; j++) t8[j] = M::r64(from + (uint32_t)(j < n ? j : n - 1) * 8);
            for (int left = maybe(t8, n); __builtin_expect(left, 0); left &= left - 1) {
                if (triangle(from + (uint32_t)__builtin_ctz((unsigned)left) * 8)) {
                    any = true;
                    if (c.stop) return true;
                }
            }
        }
        return any;
    }

    struct Node {
        __m256 box;
        uint32_t node, first;
        int32_t count;
    };

    // tree: the guest's. node_at: the address of the node to start at. box: its box (a function, as a tree of one leaf
    // has none to read). -1: the tables are not ready, nothing was done (then the lifted code must run).
    template <class Box> int run(uint32_t tree, uint32_t node_at, uint32_t node, uint32_t first, int32_t count, Box box)
    {
        const int32_t last = (int32_t)(M::r32(tree + 4) - 1);
        const uint32_t nodes = M::r32(tree);
        bool hit = false;
        Node stack[64];
        int depth = 0;
        Node at;
        at.node = node, at.first = first, at.count = count;
        Split split;
        __m256 grow, start, inv;
        float one_ = 0;
        if ((int32_t)at.node < last) {
            if (__builtin_expect(!masks_ready<M>(true), 0)) return -1;
            at.box = box();
            split.load<M>();
            alignas(32) float f[8];
            _mm256_store_ps(f, at.box);
            reach = 1.0f;
            for (int i = 0; i < 8; i++)
                if (!(fabsf(f[i]) <= reach)) reach = fabsf(f[i]);
            const __m128 g = c.grow(), s4 = c.start(), i4 = c.inv();
            grow = _mm256_set_m128(g, _mm_xor_ps(g, _mm_set1_ps(-0.0f)));
            start = _mm256_set_m128(s4, s4);
            inv = _mm256_set_m128(i4, i4);
            one_ = d3_rf<M>(0x15FBEDC);
        }
        for (;;) {
            // down from here, the nearer child each time
            for (;;) {
                if ((int32_t)at.node >= last) {
                    if (leaf(at.first, at.count)) {
                        hit = true;
                        if (c.stop) return 1;
                    }
                    break;
                }
                Node a, b;
                children<M>(split, node_at, at.box, &a.box, &b.box);
                const __m256 ta = _mm256_mul_ps(_mm256_sub_ps(_mm256_add_ps(a.box, grow), start), inv),
                             tb = _mm256_mul_ps(_mm256_sub_ps(_mm256_add_ps(b.box, grow), start), inv);
                const __m256 lo = _mm256_permute2f128_ps(ta, tb, 0x20), hi = _mm256_permute2f128_ps(ta, tb, 0x31);
                const float now = c.time();
                const float until = now != now ? now : now < one_ ? now : one_;
                __m256 in = _mm256_blend_ps(_mm256_min_ps(lo, hi), _mm256_setzero_ps(), 0x88),
                       out = _mm256_blend_ps(_mm256_max_ps(lo, hi), _mm256_set1_ps(until), 0x88);
                in = _mm256_max_ps(in, _mm256_permute_ps(in, 0x4E));
                out = _mm256_min_ps(out, _mm256_permute_ps(out, 0x4E));
                in = _mm256_max_ps(in, _mm256_permute_ps(in, 0xB1));
                out = _mm256_min_ps(out, _mm256_permute_ps(out, 0xB1));
                const int miss = _mm256_movemask_ps(_mm256_cmp_ps(in, out, _CMP_GT_OQ));
                const int nan = _mm256_movemask_ps(_mm256_cmp_ps(lo, hi, _CMP_UNORD_Q)) & 0x77;
                bool ha = !(miss & 1), hb = !(miss & 0x10);
                const __m128 ina = _mm256_castps256_ps128(in), inb = _mm256_extractf128_ps(in, 1);
                bool later = _mm_comigt_ss(inb, ina);           // the second is entered later than the first
                if (nan | (until != until)) {
                    // A comparison with "not a number" is false, so that child counts as met. Not rare: 1 / direction
                    // is "not a number" along an axis the line does not move on.
                    if ((nan & 0x07) || until != until) ha = true;
                    if ((nan & 0x70) || until != until) hb = true;
                    if (nan) later = false;
                }
                if (!ha && !hb) break;
                const int32_t k = at.node * 2 + 1;
                a.node = (uint32_t)(k > last ? last : k);
                b.node = (uint32_t)((int32_t)(a.node + 1) > last ? last : (int32_t)(a.node + 1));
                b.count = at.count / 2;
                a.count = at.count - b.count;
                a.first = at.first;
                b.first = at.first + (uint32_t)a.count;
                const bool swap = !ha || (!later && hb);
                const Node *nearer = swap ? &b : &a, *farther = swap ? &a : &b;
                if (ha && hb) stack[depth++] = *farther;
                at = *nearer;
                node_at = nodes + at.node * 6;
            }
            if (!depth) return hit;
            at = stack[--depth];
            node_at = nodes + at.node * 6;
        }
    }
};

// ---- a moving box -------------------------------------------------------------------------------------------------
template <class M, class C> struct BoxWalk {
    ppu_context* ctx;
    C& c;
    bool ready = false;                 // what follows
    uint32_t triangles = 0, vertices = 0, stride = 0;
    sat::Query sat;
    __m256 grow;                        // (-grow | +grow)
    __m128 start, dir, inv;
    __m256 eps;                         // (-eps | +eps)
    float one;
    bool dir_ready = false, inv_ready = false, one_ready = false;

    BoxWalk(ppu_context* x, C& y) : ctx(x), c(y) {}

    __attribute__((noinline)) bool leaf(uint32_t first, int32_t count)
    {
        if (count <= 0) return false;
        if (!ready) {
            ready = true;
            c.mesh(&triangles, &vertices, &stride);
            sat::prepare<M>(sat, c.axis(0), c.axis(1), c.axis(2), c.extent(), c.start3(), c.end3());
        }
        bool any = false;
        // (one at a time in the check when one hit is enough: see LineWalk::leaf)
        const int32_t step = M::overlay && c.stop ? 1 : 5;
        for (int32_t i = 0; i < count; i += step) {
            const int n = count - i < step ? count - i : step;
            const uint32_t from = triangles + (first + (uint32_t)i) * 8;
            uint64_t t8[5];
            uint32_t p0[5], p1[5], p2[5];
            for (int j = 0; j < 5; j++) {
                t8[j] = M::r64(from + (uint32_t)(j < n ? j : n - 1) * 8);
                p0[j] = vertices + (uint32_t)(t8[j] >> 48) * stride;
                p1[j] = vertices + ((uint32_t)(t8[j] >> 32) & 0xFFFF) * stride;
                p2[j] = vertices + ((uint32_t)(t8[j] >> 16) & 0xFFFF) * stride;
            }
            float t, in[8], out[8];
            V3 nm;
            int hard;
            for (int left = sat::not_apart<M>(sat, p0, p1, p2, n, in, out, &hard); left; left &= left - 1) {
                const int j = __builtin_ctz((unsigned)left);
                if (!(hard >> j & 1) && !sat::sat_rest(sat, d3v::load3<M>(p0[j]), d3v::load3<M>(p1[j]), d3v::load3<M>(p2[j]), in[j], out[j], 1.0f)) continue;
                if (!sat::original<M>(ctx, c.numbers(ctx), p0[j], p1[j], p2[j], 1.0f, &t, &nm) || t >= c.time()) continue;
                any = true;
                const V3 &s = sat.start, &e = sat.end;
                c.take(ctx, from + (uint32_t)j * 8, (uint32_t)t8[j] & 0xFFFF, t, nm,
                       { fma1(e.x - s.x, t, s.x), fma1(e.y - s.y, t, s.y), fma1(e.z - s.z, t, s.z) });
                if (c.stop) return true;
            }
        }
        return any;
    }

    // The box grown by the query's: does the path meet it, and when?
    bool meets(__m256 grown, float* t)
    {
        const __m128 mn = _mm256_castps256_ps128(grown), mx = _mm256_extractf128_ps(grown, 1);
        const __m128 below = _mm_cmp_ps(start, mn, _CMP_NGE_UQ), above0 = _mm_cmp_ps(start, mx, _CMP_GT_OQ);
        const __m128 out = _mm_or_ps(below, above0);
        if (!(_mm_movemask_ps(out) & 7)) {
            *t = 0.0f;
            return true;
        }
        if (!dir_ready) {
            dir_ready = true;
            dir = c.dir();
        }
        const __m128 above = _mm_andnot_ps(below, above0), zero = _mm_setzero_ps();
        const __m128 miss = _mm_or_ps(_mm_and_ps(below, _mm_cmp_ps(dir, zero, _CMP_NGT_UQ)), _mm_and_ps(above, _mm_cmp_ps(dir, zero, _CMP_GE_OQ)));
        if (_mm_movemask_ps(miss) & 7) return false;
        if (!inv_ready) {
            inv_ready = true;
            inv = c.inv();
        }
        const __m128 when = _mm_and_ps(out, _mm_mul_ps(_mm_sub_ps(_mm_blendv_ps(mx, mn, below), start), inv));
        const __m128 wy = _mm_shuffle_ps(when, when, 0x55), wz = _mm_shuffle_ps(when, when, 0xAA);
        __m128 m = _mm_blendv_ps(wy, when, _mm_cmp_ps(_mm_sub_ps(when, wy), zero, _CMP_GE_OQ));
        m = _mm_blendv_ps(wz, m, _mm_cmp_ps(_mm_sub_ps(m, wz), zero, _CMP_GE_OQ));
        const float f = _mm_cvtss_f32(m);
        if (!(f >= 0.0f)) return false;
        if (!one_ready) {
            one_ready = true;
            one = d3_rf<M>(0x3B2820);
            const __m128 e = _mm_set1_ps(d3_rf<M>(0x3B2824));
            eps = _mm256_set_m128(e, _mm_xor_ps(e, _mm_set1_ps(-0.0f)));
        }
        if (f > one) return false;
        const __m128 p = _mm_fmadd_ps(dir, _mm_shuffle_ps(m, m, 0), start);
        const __m256 wider = _mm256_add_ps(grown, eps);
        const __m128 inside = _mm_andnot_ps(_mm_cmp_ps(p, _mm256_extractf128_ps(wider, 1), _CMP_GE_OQ),
                                            _mm_cmp_ps(p, _mm256_castps256_ps128(wider), _CMP_GT_OQ));
        if ((_mm_movemask_ps(inside) & 7) != 7) return false;
        *t = f;
        return true;
    }

    struct Node {
        __m256 box;
        uint32_t node, first;
        int32_t count;
        float t;
        uint32_t hits;
    };

    // As LineWalk::run. The farther child is left out when a hit was found under the nearer one, and nearer than its box.
    template <class Box> int run(uint32_t tree, uint32_t node_at, uint32_t node, uint32_t first, int32_t count, Box box)
    {
        const int32_t last = (int32_t)(M::r32(tree + 4) - 1);
        const uint32_t nodes = M::r32(tree);
        uint32_t hits = 0;
        Split split;
        Node stack[64];
        int depth = 0;
        Node at;
        at.node = node, at.first = first, at.count = count;
        if ((int32_t)at.node < last) {
            if (__builtin_expect(!masks_ready<M>(false), 0)) return -1;
            at.box = box();
            split.load<M>();
            const V3 g = c.local_extent();
            grow = _mm256_setr_ps(-g.x, -g.y, -g.z, 0.0f, g.x, g.y, g.z, 0.0f);
            start = c.start();
        }
        for (;;) {
            // down from here, the nearer child each time
            for (;;) {
                if ((int32_t)at.node >= last) {
                    if (leaf(at.first, at.count)) {
                        hits++;
                        if (c.stop) return 1;
                    }
                    break;
                }
                Node a, b;
                children<M>(split, node_at, at.box, &a.box, &b.box);
                const int32_t k = at.node * 2 + 1;
                a.node = (uint32_t)(k > last ? last : k);
                b.node = (uint32_t)((int32_t)(a.node + 1) > last ? last : (int32_t)(a.node + 1));
                b.count = at.count / 2;
                a.count = at.count - b.count;
                a.first = at.first;
                b.first = at.first + (uint32_t)a.count;
                const bool ha = meets(_mm256_add_ps(a.box, grow), &a.t), hb = meets(_mm256_add_ps(b.box, grow), &b.t);
                if (!ha && !hb) break;
                Node *nearer = &a, *farther = &b;
                if (!ha) nearer = &b, farther = nullptr;
                else if (!hb) farther = nullptr;
                else if (!(b.t >= a.t)) nearer = &b, farther = &a;
                if (farther) {
                    stack[depth] = *farther;
                    stack[depth].hits = hits;
                    depth++;
                }
                if (!(c.time() > nearer->t)) break;
                at = *nearer;
                node_at = nodes + at.node * 6;
            }
            // up to the next child put aside that is still wanted
            for (;;) {
                if (!depth) return hits != 0;
                const Node& n = stack[--depth];
                if (n.hits != hits && !(c.time() > n.t)) continue;
                at = n;
                node_at = nodes + at.node * 6;
                break;
            }
        }
    }
};
}  // namespace kdop
#endif
