// D3FN 00932B8C PawnTakePendingMove ret=none state=wip
// ASqex03GamePawn slot 0x530: when no move is current (0x678), one is pending (0x694) and the top bit of the flags
// at 0x610 is clear, the pending move's seven words (0x694) become the current ones (0x678).
#include "cpu/decomp.h"

template <class M> void d3_PawnTakePendingMove(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (M::r32(p + 0x678) || !M::r32(p + 0x694) || M::r32(p + 0x610) >> 31) return;
    for (uint32_t k = 0; k < 28; k += 4) M::w32(p + 0x678 + k, M::r32(p + 0x694 + k));
}
template void d3_PawnTakePendingMove<MemDirect>(ppu_context*);
template void d3_PawnTakePendingMove<MemOverlay>(ppu_context*);
