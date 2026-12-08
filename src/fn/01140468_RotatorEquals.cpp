// D3FN 01140468 RotatorEquals ret=r3 state=wip
// (a, b) (2 callers): 1 when the three words (a rotator's pitch, yaw, roll) are equal, else 0.
#include "cpu/decomp.h"

template <class M> void d3_RotatorEquals(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = M::r32(a) == M::r32(b) && M::r32(a + 4) == M::r32(b + 4) && M::r32(a + 8) == M::r32(b + 8) ? 1 : 0;
}
template void d3_RotatorEquals<MemDirect>(ppu_context*);
template void d3_RotatorEquals<MemOverlay>(ppu_context*);
