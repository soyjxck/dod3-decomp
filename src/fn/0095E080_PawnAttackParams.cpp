// D3FN 0095E080 PawnAttackParams ret=r3 state=wip
// (pawn) (1 caller): the address of its 212-byte parameter entry in the class data's table (0x460 -> 0x3E8 -> 0x50):
// the override byte at 0x842 when set, else the current form's (0x455; 196-byte entries at 0x460 -> 0x398 -> 0xC8)
// index at 0xA4.
#include "cpu/decomp.h"

template <class M> void d3_PawnAttackParams(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], c = M::r32(p + 0x460);
    const uint32_t b = M::r8(p + 0x842);
    uint32_t i;
    if (b) i = b;
    else i = M::r32(M::r32(M::r32(c + 0x398) + 0xC8) + (uint32_t)M::r8(p + 0x455) * 196u + 0xA4);
    ctx->gpr[3] = (uint32_t)(M::r32(M::r32(c + 0x3E8) + 0x50) + i * 212u);
}
template void d3_PawnAttackParams<MemDirect>(ppu_context*);
template void d3_PawnAttackParams<MemOverlay>(ppu_context*);
