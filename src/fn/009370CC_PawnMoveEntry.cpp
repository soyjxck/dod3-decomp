// D3FN 009370CC PawnMoveEntry ret=r3 state=wip
// ASqex03GamePawn (pawn, move): the address of a move's 172-byte entry. Moves 0..99 are in the pawn's class data
// (0x460 -> 0x39C -> 0x1F4); from 100 on, in the current slot's table (0x730, slot byte 0x102F; its object's 0x200),
// or the override's (0x73C) when the override byte (0x102D) is set and its object (0x6F4) exists.
#include "cpu/decomp.h"

template <class M> void d3_PawnMoveEntry(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4];
    if (!((int32_t)m > 99)) {
        ctx->gpr[3] = (uint32_t)(M::r32(M::r32(M::r32(p + 0x460) + 0x39C) + 0x1F4) + m * 172u);
        return;
    }
    const uint32_t k = (m - 100) * 172u;
    uint32_t table;
    if (M::r8(p + 0x102D) && M::r32(M::r32(p + 0x6F4))) table = M::r32(M::r32(M::r32(p + 0x73C)) + 0x200);
    else table = M::r32(M::r32(M::r32(p + 0x730) + ((uint32_t)M::r8(p + 0x102F) << 2)) + 0x200);
    ctx->gpr[3] = (uint32_t)(table + k);
}
template void d3_PawnMoveEntry<MemDirect>(ppu_context*);
template void d3_PawnMoveEntry<MemOverlay>(ppu_context*);
