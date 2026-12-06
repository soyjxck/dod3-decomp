// The world's octree asked for what lies within a distance of a point (005362D0, 005367D0): every component once (its
// tag), its owner once, the distance to its box, and a result at the front of the list for each.
//
// Node: +0 components, +4 their number, +C its eight children (16 bytes each). Query: +C list of results, +10 memory
// stack, +3C the asking actor, +A4 and +B0 the box around it all. Component: 4C owner, 58 tag, 5C middle, 68 half sizes,
// 12C flags. Actor: B0 flags, 18C tag. Point: x y z and the square of the distance.
#pragma once
#include "d3/vec3_exact.h"

namespace d3oct {

using d3v::V3;
using d3v::fma1;

enum : uint32_t { kTag = 0x01990DD8, kZero = 0x00105A10, kHalf = 0x00105A14, kFrame = 0x120 };

struct Centre { float x, y, z, half; };

template <class M> inline void fetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}

// Filter: which components count; false leaves one out.
template <class M, class Filter> struct Radius {
    ppu_context* ctx;
    uint32_t query;
    Filter filter;
    V3 p, mn, mx;
    float r2, zero;
    bool point_read = false, box_read = false;
#if defined(__AVX2__) && defined(__FMA__)
    __m128 at;
    int usual;
#endif

    void result(uint32_t component, uint32_t owner, uint32_t tag, uint64_t frame)
    {
        const uint32_t stack = M::r32(query + 0x10);
        uint32_t at = (M::r32(stack) + 7) & ~7u, end = at + 76;
        if (end > M::r32(stack + 4)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = stack;
            ctx->gpr[4] = 84;
            D3_CALL(M, ctx, 0013D9C0);
            at = (M::r32(stack) + 7) & ~7u;
            end = at + 76;
        }
        M::w32(stack, end);
        if (at) {
            M::w32(at + 4, 0);
            for (uint32_t k = 8; k < 0x24; k += 4) d3_wf<M>(at + k, zero);
            M::w32(at + 0x24, 0xFFFFFFFFu);
            for (uint32_t k = 0x28; k < 0x44; k += 4) M::w32(at + k, 0);
            M::w32(at + 0x44, 0xFFFFFFFFu);
            M::w32(at + 0x48, 0);
        }
        M::w32(at + 4, owner);
        M::w32(at + 0x30, component);
        M::w32(at, M::r32(query + 0xC));
        M::w32(query + 0xC, at);
        M::w32(owner + 0x18C, tag);
    }

    void component(uint32_t c, uint32_t tag, uint32_t point, uint64_t frame)
    {
        if (M::r32(c + 0x58) == tag) return;
        M::w32(c + 0x58, tag);
        const uint32_t owner = M::r32(c + 0x4C);
        if (!owner || !filter.template wanted<M>(query, c, owner, tag)) return;
        if (!point_read) {
            point_read = true;
            p = d3v::rd3<M>(point);
            r2 = d3_rf<M>(point + 12);
            zero = d3_rf<M>(kZero);
#if defined(__AVX2__) && defined(__FMA__)
            at = _mm_setr_ps(p.x, p.y, p.z, 0.0f);
            usual = zero == 0.0f && __builtin_fabsf(p.x) < 1e30f && __builtin_fabsf(p.y) < 1e30f && __builtin_fabsf(p.z) < 1e30f ? 7 : 0;
#endif
        }
#if defined(__AVX2__) && defined(__FMA__)
        {
            // the three axes at once, without branches: how far outside along each (a box the wrong way round, or
            // numbers that are not numbers: below)
            const __m128 o = d3v::load3<M>(c + 0x5C), e = d3v::load3<M>(c + 0x68), lo = _mm_sub_ps(o, e), hi = _mm_add_ps(o, e);
            if ((_mm_movemask_ps(_mm_cmple_ps(lo, hi)) & usual) == 7) {
                const __m128 d = _mm_max_ps(_mm_max_ps(_mm_sub_ps(lo, at), _mm_sub_ps(at, hi)), _mm_setzero_ps());
                const float x = _mm_cvtss_f32(d), y = _mm_cvtss_f32(_mm_movehdup_ps(d)), z = _mm_cvtss_f32(_mm_movehl_ps(d, d));
                if (!(fma1(z, z, fma1(y, y, x * x)) > r2)) result(c, owner, tag, frame);
                return;
            }
        }
#endif
        const V3 o = d3v::rd3<M>(c + 0x5C), e = d3v::rd3<M>(c + 0x68);
        float d = zero;
        const float lx = o.x - e.x, hx = o.x + e.x, ly = o.y - e.y, hy = o.y + e.y, lz = o.z - e.z, hz = o.z + e.z;
        // x: the square alone; y and z: added in one step
        if (!(p.x >= lx)) d = (p.x - lx) * (p.x - lx);
        else if (p.x > hx) d = (p.x - hx) * (p.x - hx);
        if (!(p.y >= ly)) d = fma1(p.y - ly, p.y - ly, d);
        else if (p.y > hy) d = fma1(p.y - hy, p.y - hy, d);
        if (!(p.z >= lz)) d = fma1(p.z - lz, p.z - lz, d);
        else if (p.z > hz) d = fma1(p.z - hz, p.z - hz, d);
        if (d > r2) return;
        result(c, owner, tag, frame);
    }

    void node(uint32_t n, const Centre& c, uint32_t point, uint64_t sp)
    {
        const uint64_t frame = sp - kFrame;
        for (int32_t i = 0; i < (int32_t)M::r32(n + 4); i++) {
            const uint32_t at = M::r32(n) + (uint32_t)i * 4;
            if constexpr (!M::overlay) {
                const uint32_t next = M::r32(at + 12);
                fetch<M>(next + 0x4C);
                fetch<M>(next + 0x70);
            }
            component(M::r32(at), M::r32(kTag), point, frame);
        }
        const uint32_t kids = M::r32(n + 0xC);
        if (!kids) return;
        if (!box_read) {
            box_read = true;
            mn = d3v::rd3<M>(query + 0xA4);
            mx = d3v::rd3<M>(query + 0xB0);
        }
        const bool xu = !(mx.x <= c.x), xd = !(mn.x > c.x), yu = !(mx.y <= c.y), yd = !(mn.y > c.y), zu = !(mx.z <= c.z), zd = !(mn.z > c.z);
        fetch<M>(kids);
        fetch<M>(kids + 64);
        const float h = (xu || xd) && (yu || yd) && (zu || zd) ? c.half * d3_rf<M>(kHalf) : 0.0f;
        for (int k = 7; k >= 0; k--) {
            if (!(k & 4 ? xu : xd) || !(k & 2 ? yu : yd) || !(k & 1 ? zu : zd)) continue;
            const Centre kid = { fma1(k & 4 ? 1.0f : -1.0f, h, c.x), fma1(k & 2 ? 1.0f : -1.0f, h, c.y), fma1(k & 1 ? 1.0f : -1.0f, h, c.z), h };
            node(M::r32(n + 0xC) + (uint32_t)k * 16, kid, point, frame);
        }
    }

    void run(uint32_t n, uint32_t centre, uint32_t point)
    {
        const uint64_t sp = ctx->gpr[1];
        Centre c = { 0.0f, 0.0f, 0.0f, 0.0f };
        if (M::r32(n + 0xC)) c = { d3_rf<M>(centre), d3_rf<M>(centre + 4), d3_rf<M>(centre + 8), d3_rf<M>(centre + 12) };
        node(n, c, point, sp);
        ctx->gpr[1] = sp;
    }
};

}  // namespace d3oct
