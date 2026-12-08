// D3FN 00F5FD34 ActorPendingOrFlag ret=r3 state=wip
// AActor slot 0x30 (225 classes): 1 when the actor's flags at 0xAC have bit 27, or its object flags (64-bit at 8)
// have bit 61; else 0.
#include "cpu/decomp.h"

template <class M> void d3_ActorPendingOrFlag(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (M::r32(a + 0xAC) >> 27 & 1) || (M::r64(a + 8) & 0x2000000000000000ull) ? 1 : 0;
}
template void d3_ActorPendingOrFlag<MemDirect>(ppu_context*);
template void d3_ActorPendingOrFlag<MemOverlay>(ppu_context*);
