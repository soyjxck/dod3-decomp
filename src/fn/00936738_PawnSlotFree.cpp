// D3FN 00936738 PawnSlotFree ret=r3 state=wip
// ASqex03GamePawn: is the object in the current slot (the slot's index at 0x60C, the objects from 0x604) free to use?
// 0 when there is none or the pawn's flag word at 0x610 has bit 30; else 1 when the object's word at 0xC0 has its top
// bit clear.
#include "cpu/decomp.h"

template <class M> void d3_PawnSlotFree(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint32_t obj = M::r32(self + (M::r32(self + 0x60C) << 2) + 0x604);
    if (!obj || (M::r32(self + 0x610) >> 30 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    ctx->gpr[3] = M::r32(obj + 0xC0) >> 31 ? 0 : 1;
}
template void d3_PawnSlotFree<MemDirect>(ppu_context*);
template void d3_PawnSlotFree<MemOverlay>(ppu_context*);
