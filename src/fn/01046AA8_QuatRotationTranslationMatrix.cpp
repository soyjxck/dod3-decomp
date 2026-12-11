// D3FN 01046AA8 QuatRotationTranslationMatrix ret=f1
// FQuatRotationTranslationMatrix (out, &quat, &origin) (3 callers): the rotation of the quaternion (x 0, y 4, z 8,
// w 0xC) with the origin as the last row, every product, fused step and difference from 1 (the constant at 0008C3F0)
// as the lifted code computes it.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_QuatRotationTranslationMatrix(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t o = (uint32_t)ctx->gpr[3], q = (uint32_t)ctx->gpr[4], org = (uint32_t)ctx->gpr[5];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double x = f(q), y = f(q + 4), z = f(q + 8), w = f(q + 0xC), one = f(0x0008C3F0);
    const double y2 = adds(y, y), z2 = adds(z, z), x2 = adds(x, x);
    const double yy = muls(y, y2), zz = muls(z, z2), xy = muls(x, y2), xz = muls(x, z2), yz = muls(y, z2);
    const double yyzz = adds(yy, zz), xxzz = madds(x, x2, zz);
    const double m10 = fused(w, z2, xy, true, true), m20 = madds(w, y2, xz), m01 = madds(w, z2, xy);
    const double xxyy = madds(x, x2, yy), m21 = fused(w, x2, yz, true, true), m02 = fused(w, y2, xz, true, true);
    const double m12 = madds(w, x2, yz);
    d3_wf<M>(o + 0x10, (float)m10);
    d3_wf<M>(o + 0x20, (float)m20);
    d3_wf<M>(o, (float)subs(one, yyzz));
    d3_wf<M>(o + 0x30, d3_rf<M>(org));
    d3_wf<M>(o + 4, (float)m01);
    d3_wf<M>(o + 0x14, (float)subs(one, xxzz));
    d3_wf<M>(o + 0x24, (float)m21);
    d3_wf<M>(o + 0x34, d3_rf<M>(org + 4));
    d3_wf<M>(o + 8, (float)m02);
    d3_wf<M>(o + 0x18, (float)m12);
    d3_wf<M>(o + 0x28, (float)subs(one, xxyy));
    const float oz = d3_rf<M>(org + 8);
    d3_wf<M>(o + 0x38, oz);
    M::w32(o + 0xC, 0);
    M::w32(o + 0x1C, 0);
    M::w32(o + 0x2C, 0);
    M::w32(o + 0x3C, 0x3F800000u);
    // Called through pointers, so hand back what the original leaves in f1: the origin's z it loaded last.
    ctx->fpr[1] = oz;
}
template void d3_QuatRotationTranslationMatrix<MemDirect>(ppu_context*);
template void d3_QuatRotationTranslationMatrix<MemOverlay>(ppu_context*);
