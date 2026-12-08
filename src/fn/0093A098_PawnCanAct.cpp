// D3FN 0093A098 PawnCanAct ret=r3 state=wip
// ASqex03GamePawn slot 0x630: 0 when its action (0x5EC) has bit 7 at 0x140, or its state word at 0x1070 has bit 23;
// else 1.
#include "cpu/decomp.h"

template <class M> void d3_PawnCanAct(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(p + 0x5EC);
    ctx->gpr[3] = (a && (M::r32(a + 0x140) >> 7 & 1)) || (M::r32(p + 0x1070) >> 23 & 1) ? 0 : 1;
}
template void d3_PawnCanAct<MemDirect>(ppu_context*);
template void d3_PawnCanAct<MemOverlay>(ppu_context*);
