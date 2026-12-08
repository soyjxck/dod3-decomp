// D3FN 0093F170 PawnSetMoveTarget ret=none state=wip
// ASqex03GamePawn slot 0x690 (pawn, kind, f1..f7, three flags): kind to 0x47C, f1..f6 to 0x464..0x478, f7 to 0x518;
// in the word at 0x480 the top bit, 0x40000000 and 0x20000000 become bit 0 of the three flags (the caller's stack
// words at 0x7C, 0x84 and 0x8C: the 10th to 12th argument slots) and 0x10000000 is set.
#include "cpu/decomp.h"

template <class M> void d3_PawnSetMoveTarget(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], sp = (uint32_t)ctx->gpr[1];
    uint32_t w = M::r32(p + 0x480) & 0x7FFFFFFFu;
    M::w32(p + 0x47C, (uint32_t)ctx->gpr[4]);
    w |= (M::r32(sp + 0x7C) & 1) << 31;
    w = (w & ~0x40000000u) | (M::r32(sp + 0x84) & 1) << 30;
    for (uint32_t k = 0; k < 6; k++) d3_wf<M>(p + 0x464 + 4 * k, (float)ctx->fpr[1 + k]);
    w |= 0x10000000u;
    w = (w & ~0x20000000u) | (M::r32(sp + 0x8C) & 1) << 29;
    d3_wf<M>(p + 0x518, (float)ctx->fpr[7]);
    M::w32(p + 0x480, w);
}
template void d3_PawnSetMoveTarget<MemDirect>(ppu_context*);
template void d3_PawnSetMoveTarget<MemOverlay>(ppu_context*);
