// D3FN 00935EC0 PawnActionKind ret=r3 state=wip
// ASqex03GamePawn slot 0x574: the signed word at 0x114 of its action (0x5EC), or 0 when there is none.
#include "cpu/decomp.h"

template <class M> void d3_PawnActionKind(ppu_context* ctx)
{
    const uint32_t a = M::r32((uint32_t)ctx->gpr[3] + 0x5EC);
    ctx->gpr[3] = a ? (uint64_t)(int64_t)(int32_t)M::r32(a + 0x114) : 0;
}
template void d3_PawnActionKind<MemDirect>(ppu_context*);
template void d3_PawnActionKind<MemOverlay>(ppu_context*);
