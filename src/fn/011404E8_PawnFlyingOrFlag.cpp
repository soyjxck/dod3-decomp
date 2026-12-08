// D3FN 011404E8 PawnFlyingOrFlag ret=r3 state=wip
// (actor) (2 callers): 0 unless bit 3 of 0xB0 is set; then 1 when its physics byte (0x90) is 7 or 10, or bit 26 of
// 0xB4 is set; else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnFlyingOrFlag(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    if (!(M::r32(s + 0xB0) >> 3 & 1)) return;
    const uint32_t k = M::r8(s + 0x90);
    ctx->gpr[3] = k == 7 || k == 10 || (M::r32(s + 0xB4) >> 26 & 1) ? 1 : 0;
}
template void d3_PawnFlyingOrFlag<MemDirect>(ppu_context*);
template void d3_PawnFlyingOrFlag<MemOverlay>(ppu_context*);
