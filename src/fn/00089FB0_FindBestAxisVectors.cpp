// D3FN 00089FB0 FindBestAxisVectors ret=f1
// FVector::FindBestAxisVectors (v, &axis1, &axis2) (10 callers): axis1 = (1,0,0) when |z| is above |x| and |y|, else
// (0,0,1) (1 and 0 at 00089F9C/00089FA0), stored, then made perpendicular to v (axis1 - v * (axis1 . v)) and
// normalised as SafeNormal does (as is at length 1; frsqrte and three Newton steps, h at 00089FA8; 0 below the
// small number at 00089FA4); axis2 = axis1 x v, v read again after the stores. Every step as the lifted code's.
// f1 is left with axis2's x (the last fmsubs), as the original leaves it.
#include "cpu/decomp.h"
#include "d3/rsqrt_newton.h"

template <class M> void d3_FindBestAxisVectors(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t v = (uint32_t)ctx->gpr[3], o1 = (uint32_t)ctx->gpr[4], o2 = (uint32_t)ctx->gpr[5];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double nx = fabs(f(v)), ny = fabs(f(v + 4)), nz = fabs(f(v + 8));
    const double one = f(0x00089F9C), zero = f(0x00089FA0);
    const bool zbest = nx < nz && ny < nz;
    const double ax = zbest ? one : zero, az = zbest ? zero : one;
    d3_wf<M>(o1, (float)ax);
    M::w32(o1 + 4, 0);
    d3_wf<M>(o1 + 8, (float)az);
    const double vx = f(v), vz = f(v + 8), vy = f(v + 4);
    const double dot = madds(az, vz, muls(ax, vx));
    const double py = muls(vy, dot);
    double x = fused(vx, dot, ax, true, true), z = fused(vz, dot, az, true, true), y = -py;
    const double len2 = madds(z, z, madds(x, x, muls(py, py)));
    if (!(len2 == one)) {
        const double r = rsqrt_newton::three(len2, f(0x00089FA8), one);
        const bool keep = len2 - f(0x00089FA4) >= 0.0;
        const double sy = muls(py, r), sx = muls(x, r), sz = muls(z, r);
        x = keep ? sx : zero;
        z = keep ? sz : zero;
        y = keep ? -sy : zero;
    }
    d3_wf<M>(o1, (float)x);
    d3_wf<M>(o1 + 4, (float)y);
    d3_wf<M>(o1 + 8, (float)z);
    const double wz = f(v + 8), wy = f(v + 4), wx = f(v);
    const double cy = msubs(z, wx, muls(x, wz)), cx = msubs(y, wz, muls(z, wy)), cz = msubs(x, wy, muls(y, wx));
    d3_wf<M>(o2 + 4, (float)cy);
    d3_wf<M>(o2, (float)cx);
    d3_wf<M>(o2 + 8, (float)cz);
    ctx->fpr[1] = cx;
}
template void d3_FindBestAxisVectors<MemDirect>(ppu_context*);
template void d3_FindBestAxisVectors<MemOverlay>(ppu_context*);
