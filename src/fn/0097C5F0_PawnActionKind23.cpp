// D3FN 0097C5F0 PawnActionKind23 ret=r3 state=wip
// ASqex03GamePawn slot 0xA34: 1 when its action (0x5EC) has kind (byte 0x138) 2 or 3, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnActionKind23(ppu_context* ctx)
{
    const uint32_t a = M::r32((uint32_t)ctx->gpr[3] + 0x5EC);
    const uint32_t k = a ? M::r8(a + 0x138) : 0;
    ctx->gpr[3] = a && (k == 2 || k == 3) ? 1 : 0;
}
template void d3_PawnActionKind23<MemDirect>(ppu_context*);
template void d3_PawnActionKind23<MemOverlay>(ppu_context*);
