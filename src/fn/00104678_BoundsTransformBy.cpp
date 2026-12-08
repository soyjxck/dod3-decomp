// D3FN 00104678 BoundsTransformBy ret=none state=wip
// FBoxSphereBounds::TransformBy (out, bounds, matrix) (15 callers: the UpdateBounds of most component classes): the
// origin through the matrix; the box extent as the largest of the eight corners (+-x, +-y, +-z of the extent) through
// the matrix's rotation, per axis, starting from 0 (fsel); the sphere radius times the square root of the largest
// squared row length. Each step as the original: fused where it fuses, the corners in its loop order. When the origin
// or radius comes out NaN, they are computed again with the PPC's NaN rules (d3/ppc_fp.h).
#include "d3/ppc_fp.h"

namespace {
struct Bounds {
    float o[3], e[3], r;
};

template <class O> Bounds transform(const float (&m)[16], const float (&b)[7], float zero)
{
    const float x = b[0], y = b[1], z = b[2];
    float t0 = O::mul(y, m[4]), t1 = O::mul(y, m[5]), t2 = O::mul(y, m[6]);
    t0 = O::madd(x, m[0], t0);
    t1 = O::madd(x, m[1], t1);
    t2 = O::madd(x, m[2], t2);
    t0 = O::madd(z, m[8], t0);
    t1 = O::madd(z, m[9], t1);
    t2 = O::madd(z, m[10], t2);
    Bounds out;
    out.o[0] = O::add(t0, m[12]);
    out.o[1] = O::add(t1, m[13]);
    out.o[2] = O::add(t2, m[14]);
    const float ex = b[3], ey = b[4], ez = b[5];
    const float a0 = O::mul(ey, m[4]), a1 = O::mul(ey, m[5]), a2 = O::mul(ey, m[6]);
    static const float kSign[2] = { -1.0f, 1.0f };
    float mx = zero, my = zero, mz = zero;    // the constant at 0008B6F0
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 2; j++)
            for (int k = 0; k < 2; k++) {
                const float sx = kSign[i], sy = kSign[j], sz = kSign[k];
                const float p = O::mul(sx, ex), w = O::mul(sz, ez);
                float c0 = O::madd(p, m[0], O::mul(sy, a0));
                float c1 = O::madd(p, m[1], O::mul(sy, a1));
                float c2 = O::madd(p, m[2], O::mul(sy, a2));
                c0 = O::madd(w, m[8], c0);
                c1 = O::madd(w, m[9], c1);
                c2 = O::madd(w, m[10], c2);
                mx = fp::sel(O::sub(c0, mx), c0, mx);
                my = fp::sel(O::sub(c1, my), c1, my);
                mz = fp::sel(O::sub(c2, mz), c2, mz);
            }
    out.e[0] = mx;
    out.e[1] = my;
    out.e[2] = mz;
    float s1 = O::mul(m[5], m[5]), s2 = O::mul(m[9], m[9]), s3 = O::mul(m[1], m[1]);
    s1 = O::madd(m[4], m[4], s1);
    s2 = O::madd(m[8], m[8], s2);
    s3 = O::madd(m[0], m[0], s3);
    s1 = O::madd(m[6], m[6], s1);
    s2 = O::madd(m[10], m[10], s2);
    s3 = O::madd(m[2], m[2], s3);
    float s = fp::sel(O::sub(s1, s2), s1, s2);
    s = fp::sel(O::sub(s3, s), s3, s);
    out.r = O::mul(O::sqrt(s), b[6]);
    return out;
}
}  // namespace

template <class M> void d3_BoundsTransformBy(ppu_context* ctx)
{
    const uint32_t to = (uint32_t)ctx->gpr[3], from = (uint32_t)ctx->gpr[4], mat = (uint32_t)ctx->gpr[5];
    float m[16], b[7];
    for (uint32_t k = 0; k < 16; k++) m[k] = d3_rf<M>(mat + 4 * k);
    for (uint32_t k = 0; k < 7; k++) b[k] = d3_rf<M>(from + 4 * k);
    const float zero = d3_rf<M>(0x0008B6F0);
    Bounds r = transform<fp::Fast>(m, b, zero);
    if (__builtin_expect(r.o[0] != r.o[0] || r.o[1] != r.o[1] || r.o[2] != r.o[2] || r.r != r.r, 0))
        r = transform<fp::Ppc>(m, b, zero);
    for (uint32_t k = 0; k < 3; k++) d3_wf<M>(to + 4 * k, r.o[k]);
    for (uint32_t k = 0; k < 3; k++) d3_wf<M>(to + 12 + 4 * k, r.e[k]);
    d3_wf<M>(to + 0x18, r.r);
}
template void d3_BoundsTransformBy<MemDirect>(ppu_context*);
template void d3_BoundsTransformBy<MemOverlay>(ppu_context*);
