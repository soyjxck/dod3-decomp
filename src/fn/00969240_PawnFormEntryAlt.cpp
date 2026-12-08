// D3FN 00969240 PawnFormEntryAlt ret=r3 state=wip
// (pawn, alternate) (13 callers): the address of a 212-byte entry in the class data's (0x460) table 0x3E8 -> 0x50,
// indexed by the current form's entry (0x460 -> 0x398 -> 0xC8, 196 bytes by the byte 0x455) word 0xB0 when the
// alternate is 0 and flag 0x8000 of 0x844 is set, else its word 0xAC.
#include "cpu/decomp.h"

template <class M> void d3_PawnFormEntryAlt(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], c = M::r32(p + 0x460);
    const uint32_t form = M::r32(M::r32(c + 0x398) + 0xC8) + (uint32_t)M::r8(p + 0x455) * 196u;
    const bool b = !(uint32_t)ctx->gpr[4] && (M::r32(p + 0x844) >> 15 & 1);
    ctx->gpr[3] = M::r32(M::r32(c + 0x3E8) + 0x50) + M::r32(form + (b ? 0xB0 : 0xAC)) * 212u;
}
template void d3_PawnFormEntryAlt<MemDirect>(ppu_context*);
template void d3_PawnFormEntryAlt<MemOverlay>(ppu_context*);
