// D3FN 009981E0 PawnTargetObject ret=r3 state=wip
// ASqex03GamePawn slot 0xD78: 0 when its flags (0x520) have bit 8; else the object at 0x748, or failing that the word
// at 0xEC of the object at 0x5E8, or 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnTargetObject(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (M::r32(p + 0x520) >> 8 & 1) {
        ctx->gpr[3] = 0;
        return;
    }
    if (const uint32_t t = M::r32(p + 0x748)) {
        ctx->gpr[3] = t;
        return;
    }
    const uint32_t o = M::r32(p + 0x5E8);
    ctx->gpr[3] = o ? M::r32(o + 0xEC) : 0;
}
template void d3_PawnTargetObject<MemDirect>(ppu_context*);
template void d3_PawnTargetObject<MemOverlay>(ppu_context*);
