// D3FN 00FBDE88 DepthRangeParams ret=r3,f1
// (component, out): from the component's distance at 0x2C4 (d) and the constants at 00FBDE78 (1.5, 0.1, 1, 0):
// out = { d*1.5 - d*0.1, 1 / (d*1.5 - that) }, each difference one fused step. Returns 1 when d is above 0 and the
// count at 0x2C8 is above 0, else 0. (Slot 0x68 of vtable 01652CC4.)
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
enum : uint32_t { kConst = 0x00FBDE78 };
}

template <class M> void d3_DepthRangeParams(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const float a = d3_rf<M>(kConst), b = d3_rf<M>(kConst + 4), one = d3_rf<M>(kConst + 8), zero = d3_rf<M>(kConst + 12);
    const float d = d3_rf<M>(self + 0x2C4);
    const float near_ = fma1(d, a, -(d * b));
    const float span = fma1(d, a, -near_);
    d3_wf<M>(out, near_);
    d3_wf<M>(out + 4, one / span);
    ctx->gpr[3] = !(d3_rf<M>(self + 0x2C4) <= zero) && (int32_t)M::r32(self + 0x2C8) > 0 ? 1 : 0;
    // A virtual slot, so hand back what the original leaves in f1 on every path: the constant 0 it compared against.
    ctx->fpr[1] = zero;
}
template void d3_DepthRangeParams<MemDirect>(ppu_context*);
template void d3_DepthRangeParams<MemOverlay>(ppu_context*);
