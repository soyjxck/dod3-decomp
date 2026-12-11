// D3FN 000E1564 RotatorVector ret=f1
// FRotator::Vector (out, rotator) (64 callers): (cos p * cos y, cos p * sin y, sin p) from the engine's sine table at
// 019AD65C (16384 floats; an angle's entry at its bits 2..15, cosine a quarter turn on). f1 is left with the y
// component (cos p * sin y, fmuls), as the original leaves it.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_RotatorVector(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], r = (uint32_t)ctx->gpr[4];
    const uint32_t p = M::r32(r), y = M::r32(r + 4);
    const auto t = [](uint32_t angle) { return d3_rf<M>(0x019AD65C + (angle & 0xFFFC)); };
    const float sy = t(y), cp = t(p + 16384), cy = t(y + 16384), sp = t(p);
    d3_wf<M>(out + 8, sp);
    d3_wf<M>(out + 4, cp * sy);
    d3_wf<M>(out, cp * cy);
    ctx->fpr[1] = ppud::muls(cp, sy);
}
template void d3_RotatorVector<MemDirect>(ppu_context*);
template void d3_RotatorVector<MemOverlay>(ppu_context*);
