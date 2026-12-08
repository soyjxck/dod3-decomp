// D3FN 0091BB94 PawnKind1236 ret=r3 state=wip
// (pawn) (3 callers): 1 when its kind byte (0x5E0) is 1, 2, 3 or 6, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnKind1236(ppu_context* ctx)
{
    const uint32_t k = M::r8((uint32_t)ctx->gpr[3] + 0x5E0);
    ctx->gpr[3] = k == 1 || k == 2 || k == 3 || k == 6 ? 1 : 0;
}
template void d3_PawnKind1236<MemDirect>(ppu_context*);
template void d3_PawnKind1236<MemOverlay>(ppu_context*);
