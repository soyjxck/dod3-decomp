// D3FN 00994434 PawnHasLink ret=r3 state=wip
// ASqex03GamePawn slot 0xD10: 1 when its word at 0x2B8C is set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnHasLink(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0x2B8C) ? 1 : 0;
}
template void d3_PawnHasLink<MemDirect>(ppu_context*);
template void d3_PawnHasLink<MemOverlay>(ppu_context*);
