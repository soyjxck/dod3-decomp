// D3FN 00FBD398 DepthRangeCount ret=r3,f1
// (slot 0x3C of vtable 01652CC4): the signed count at 0x2C8 when the distance at 0x2C4 is above the constant at
// 0008B6F0 (0) or NaN; else 0.
#include "cpu/decomp.h"

template <class M> void d3_DepthRangeCount(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const float zero = d3_rf<M>(0x0008B6F0);
    ctx->gpr[3] = d3_rf<M>(s + 0x2C4) <= zero ? 0 : (uint64_t)(int64_t)(int32_t)M::r32(s + 0x2C8);
    // A virtual slot, so hand back what the original leaves in f1 on both paths: the constant it compared against.
    ctx->fpr[1] = zero;
}
template void d3_DepthRangeCount<MemDirect>(ppu_context*);
template void d3_DepthRangeCount<MemOverlay>(ppu_context*);
