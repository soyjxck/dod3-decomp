// D3FN 0097C5B0 PawnActionKind134 ret=r3 state=wip
// ASqex03GamePawn slot 0xA30: 1 when its action (0x5EC) has kind (byte 0x138) 1, 3 or 4, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnActionKind134(ppu_context* ctx)
{
    const uint32_t a = M::r32((uint32_t)ctx->gpr[3] + 0x5EC);
    const uint32_t k = a ? M::r8(a + 0x138) : 0;
    ctx->gpr[3] = a && (k == 1 || k == 3 || k == 4) ? 1 : 0;
}
template void d3_PawnActionKind134<MemDirect>(ppu_context*);
template void d3_PawnActionKind134<MemOverlay>(ppu_context*);
