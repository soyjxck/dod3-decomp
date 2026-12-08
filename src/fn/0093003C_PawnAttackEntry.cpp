// D3FN 0093003C PawnAttackEntry ret=r3 state=wip
// ASqex03GamePawn (pawn): the address of the current attack's data entry (168 bytes each): 0 without an action (0x5EC),
// with a slot index (byte 0x102F) not below the slot count (0x6EC), or an empty slot (0x6E8). Otherwise entry
// index (the action's word at 0x118) of the table at 0x134 of the slot's object, or of the override's object (0x6F4,
// its first word) when the override byte (0x102D) is set and that object exists.
#include "cpu/decomp.h"

template <class M> void d3_PawnAttackEntry(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t action = M::r32(p + 0x5EC);
    ctx->gpr[3] = 0;
    if (!action) return;
    const uint32_t slot = M::r8(p + 0x102F);
    if (!((int32_t)slot < (int32_t)M::r32(p + 0x6EC))) return;
    const uint32_t obj = M::r32(M::r32(p + 0x6E8) + (slot << 2 & 0x3FC));
    if (!obj) return;
    uint32_t from = obj;
    if (M::r8(p + 0x102D))
        if (const uint32_t alt = M::r32(M::r32(p + 0x6F4))) from = alt;
    ctx->gpr[3] = (uint32_t)(M::r32(from + 0x134) + M::r32(action + 0x118) * 168u);
}
template void d3_PawnAttackEntry<MemDirect>(ppu_context*);
template void d3_PawnAttackEntry<MemOverlay>(ppu_context*);
