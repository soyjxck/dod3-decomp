// D3FN 005133FC PawnPhysicsWalkOrFall ret=r3 state=wip
// APawn slot 0x430 (26 classes): 1 when bit 16 of 0x1FC is clear and the physics byte (0x90) is 3 or 4, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnPhysicsWalkOrFall(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t k = M::r8(s + 0x90);
    ctx->gpr[3] = !(M::r32(s + 0x1FC) >> 16 & 1) && (k == 3 || k == 4) ? 1 : 0;
}
template void d3_PawnPhysicsWalkOrFall<MemDirect>(ppu_context*);
template void d3_PawnPhysicsWalkOrFall<MemOverlay>(ppu_context*);
