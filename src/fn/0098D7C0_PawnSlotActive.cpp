// D3FN 0098D7C0 PawnSlotActive ret=r3 state=wip
// ASqex03GamePawn slot 0xC44 (pawn, index): 1 when the 20-byte slot `index` at 0x2288 has the top bit of its first word
// set; 0 otherwise (and, as the original tests it, when the slot's address is 0).
#include "cpu/decomp.h"

template <class M> void d3_PawnSlotActive(ppu_context* ctx)
{
    const uint32_t e = (uint32_t)ctx->gpr[3] + (uint32_t)ctx->gpr[4] * 20u + 0x2288;
    ctx->gpr[3] = e && M::r32(e) >> 31 ? 1 : 0;
}
template void d3_PawnSlotActive<MemDirect>(ppu_context*);
template void d3_PawnSlotActive<MemOverlay>(ppu_context*);
