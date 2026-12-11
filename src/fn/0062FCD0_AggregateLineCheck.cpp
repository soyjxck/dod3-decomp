// D3FN 0062FCD0 aggregate_line_check ret=r3,f1 unused=v2 depth=3
// FKAggregateGeom's line check: a moving box or point (r7 end, r8 start, r9 half sizes) against the set's convex bodies, in
// the set's own space (r5 its matrix, r6 its scale); the result in r4. With it the test of one body (005E8740), its
// separating axes (0120D530: four corners at once), the matrix inverse, the box and the normal's way back.
// Sets with spheres, boxes or capsules go on to the lifted body, which starts over and leaves the same.
#include "d3/kconvex.h"

D3_LIFTED_DECL(0062FCD0);

using namespace kconvex;

template <class M> void d3_aggregate_line_check(ppu_context* ctx)
{
    const uint32_t set = (uint32_t)ctx->gpr[3], res = (uint32_t)ctx->gpr[4], mat = (uint32_t)ctx->gpr[5], scale = (uint32_t)ctx->gpr[6],
                   end_ea = (uint32_t)ctx->gpr[7], start_ea = (uint32_t)ctx->gpr[8], ext_ea = (uint32_t)ctx->gpr[9];
    const bool any = (uint32_t)ctx->gpr[10] != 0;
    const float one = d3_rf<M>(0x0062FCB0), zero = d3_rf<M>(0x0062FCB4);
    const int32_t count = (int32_t)M::r32(set + 0x28);
    M::w32(res + 0x20, 0x3F800000u);
    float time = 1.0f;
    if (count > 0) {
        const V4 m0 = v4_ld<M>(mat), m1 = v4_ld<M>(mat + 16), m2 = v4_ld<M>(mat + 32), m3 = v4_ld<M>(mat + 48), o = v4_splat(0.0f);
        const V3 sc = d3v::rd3<M>(scale);
        V4 w[4], iv[4];                                     // the set's space to the world, and back
        w[0] = v4_madd(o, m3, v4_madd(o, m2, v4_madd(o, m1, v4_splat(sc.x) * m0)));
        const V4 t0 = o * m0, t1 = v4_madd(o, m1, t0), t2 = v4_madd(o, m2, t1);
        w[1] = v4_madd(o, m3, v4_madd(o, m2, v4_madd(v4_splat(sc.y), m1, t0)));
        w[2] = v4_madd(o, m3, v4_madd(v4_splat(sc.z), m2, t1));
        w[3] = v4_madd(v4_splat(one), m3, t2);
        inverse<M>(w, iv);
        const V3 start = d3v::rd3<M>(start_ea), end = d3v::rd3<M>(end_ea), e = d3v::rd3<M>(ext_ea);
        const V4 ls = v4_madd2(v4_splat(start.z), iv[2], v4_madd2(v4_splat(start.x), iv[0], v4_splat(start.y) * iv[1])) + iv[3];
        const V4 le = v4_madd2(v4_splat(end.y), iv[1], v4_madd2(v4_splat(end.z), iv[2], v4_madd2(v4_splat(end.x), iv[0], iv[3])));
        const V3 a = { ls[0], ls[1], ls[2] }, b = { le[0], le[1], le[2] };
        const V3 box[3] = { { iv[0][0], iv[0][1], iv[0][2] }, { iv[1][0], iv[1][1], iv[1][2] }, { iv[2][0], iv[2][1], iv[2][2] } };
        const uint32_t bodies = M::r32(set + 0x24);
        Hit hit = { 1.0f, { 0.0f, 0.0f, 0.0f }, 0 };
        V3 n = { 0.0f, 0.0f, 0.0f };
        float best = time;
        bool got = false;
        if (e.x == zero && e.y == zero && e.z == zero) {
            for (int32_t i = 0; i < count; i++) {
                hit.time = time;
                convex<M>(bodies + (uint32_t)i * 100, hit, box, b, a, e, M::r32(set + 0x34) >> 31);
                if (hit.time >= time) continue;
                best = time = hit.time;
                n = hit.n;
                got = true;
                if (any) break;
            }
        } else {
            const V4 size = turned_size(e, iv);
            const float half = d3_rf<M>(0x0062FCB8), more = d3_rf<M>(0x0062FCBC);
            const V3 h = { fma1(size[0], half, more), fma1(size[1], half, more), fma1(size[2], half, more) };
            const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
            const V3 lo = { (dx >= 0.0f ? b.x : a.x) - h.x, (dy >= 0.0f ? b.y : a.y) - h.y, (dz >= 0.0f ? b.z : a.z) - h.z },
                     hi = { h.x + (dx >= 0.0f ? a.x : b.x), h.y + (dy >= 0.0f ? a.y : b.y), h.z + (dz >= 0.0f ? a.z : b.z) };
            for (int32_t i = 0; i < count; i++) {
                const uint32_t body = bodies + (uint32_t)i * 100;
                if (d3_rf<M>(body + 0x48) > hi.x || lo.x > d3_rf<M>(body + 0x54) || d3_rf<M>(body + 0x4C) > hi.y || lo.y > d3_rf<M>(body + 0x58) ||
                    d3_rf<M>(body + 0x50) > hi.z || lo.z > d3_rf<M>(body + 0x5C))
                    continue;
                hit.time = 1.0f;
                convex<M>(body, hit, box, b, a, e, M::r32(set + 0x34) >> 31);
                best = time;
                if (hit.time >= time) continue;
                best = time = hit.time;
                n = hit.n;
                got = true;
                M::w32(res + 0x48, hit.item);
                if (any) break;
            }
        }
        if (got) {
            d3_wf<M>(res + 0x20, time);
            d3_wf<M>(res + 0x14, n.x);
            d3_wf<M>(res + 0x18, n.y);
            d3_wf<M>(res + 0x1C, n.z);
        }
        if (!(best >= one)) {
            if (!got) n = d3v::rd3<M>(res + 0x14);
            // the normal back to the world: by the matrix of w's cofactors, the sign of its determinant
            float f[4][4];
            memcpy(f, w, sizeof f);
            const auto sub = [](float p, float q, float r, float s) { return fma1(p, q, -(r * s)); };
            const float t00 = sub(f[1][1], f[2][2], f[1][2], f[2][1]), t01 = sub(f[1][2], f[2][0], f[1][0], f[2][2]), t02 = sub(f[1][0], f[2][1], f[1][1], f[2][0]);
            const float t10 = sub(f[2][1], f[0][2], f[2][2], f[0][1]), t11 = sub(f[2][2], f[0][0], f[2][0], f[0][2]), t12 = sub(f[2][0], f[0][1], f[2][1], f[0][0]);
            const float t20 = sub(f[0][1], f[1][2], f[0][2], f[1][1]), t21 = sub(f[0][2], f[1][0], f[0][0], f[1][2]), t22 = sub(f[0][0], f[1][1], f[0][1], f[1][0]);
            const float d1 = sub(f[1][1], f[2][2], f[1][2], f[2][1]), d2 = sub(f[0][1], f[2][2], f[0][2], f[2][1]), d3 = sub(f[0][1], f[1][2], f[0][2], f[1][1]);
            const float det = fma1(f[2][0], d3, fma1(f[0][0], d1, -(f[1][0] * d2)));
            V3 v = { fma1(n.z, t20, fma1(n.x, t00, n.y * t10)), fma1(n.z, t21, fma1(n.x, t01, n.y * t11)), fma1(n.z, t22, fma1(n.x, t02, n.y * t12)) };
            if (!((double)det - (double)zero >= 0.0)) v = { turned(v.x), turned(v.y), turned(v.z) };
            d3v::safe_normal(one, d3_rf<M>(0x0062FCC0), zero, d3_rf<M>(0x0062FCB8), v);
            d3_wf<M>(res + 0x14, v.x);
            d3_wf<M>(res + 0x18, v.y);
            d3_wf<M>(res + 0x1C, v.z);
            d3_wf<M>(res + 8, fma1(end.x - start.x, time, start.x));
            d3_wf<M>(res + 12, fma1(end.y - start.y, time, start.y));
            d3_wf<M>(res + 16, fma1(end.z - start.z, time, start.z));
            if (any) {
                ctx->gpr[3] = 0;
                ctx->fpr[1] = d3_rf<M>(res + 8);        // f1 as the original leaves it: the place's x it stored
                return;
            }
        }
    }
    const float sx = d3_rf<M>(scale), sy = d3_rf<M>(scale + 4), eps = d3_rf<M>(0x0062FCC4);
    if (!(__builtin_fabsf(sx - sy) >= eps) && !(__builtin_fabsf(sy - d3_rf<M>(scale + 8)) >= eps)) {
        if ((int32_t)M::r32(set + 4) > 0 || (int32_t)M::r32(set + 0x10) > 0 || (int32_t)M::r32(set + 0x1C) > 0) {
            D3_LIFTED(M, ctx, 0062FCD0);
            return;
        }
    }
    ctx->gpr[3] = time < one ? 0 : 1;
    ctx->fpr[1] = d3_rf<M>(res + 0x20);         // f1 as the original leaves it: the time it reads back for r3
}
template void d3_aggregate_line_check<MemDirect>(ppu_context*);
template void d3_aggregate_line_check<MemOverlay>(ppu_context*);
