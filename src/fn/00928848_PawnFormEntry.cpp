// D3FN 00928848 PawnFormEntry ret=r3 state=wip
// (pawn): the address of its current entry (byte 0x453) in the 100-byte table of its class data (0x460 -> 0x378 -> 0xA4).
#include "cpu/decomp.h"

template <class M> void d3_PawnFormEntry(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (uint32_t)(M::r32(M::r32(M::r32(p + 0x460) + 0x378) + 0xA4) + (uint32_t)M::r8(p + 0x453) * 100u);
}
template void d3_PawnFormEntry<MemDirect>(ppu_context*);
template void d3_PawnFormEntry<MemOverlay>(ppu_context*);
