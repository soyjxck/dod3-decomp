// D3FN 00990930 PawnOwnerScaled ret=r3,f1
// ASqex03GamePawn (pawn): the float at 0x8C times the float at 0x1CC of the owner of its owner (0x460, twice).
#include "cpu/decomp.h"

template <class M> void d3_PawnOwnerScaled(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t o = M::r32(p + 0x460);
    const float a = d3_rf<M>(p + 0x8C);
    const uint32_t oo = M::r32(o + 0x460);
    ctx->fpr[1] = (double)(d3_rf<M>(oo + 0x1CC) * a);
    ctx->gpr[3] = oo;   // r3 = the owner's owner, as the original leaves it
}
template void d3_PawnOwnerScaled<MemDirect>(ppu_context*);
template void d3_PawnOwnerScaled<MemOverlay>(ppu_context*);
