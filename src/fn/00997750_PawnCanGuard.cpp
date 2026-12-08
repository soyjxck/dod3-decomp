// D3FN 00997750 PawnCanGuard ret=r3 state=wip
// ASqex03GamePawn slot 0xD64: 1 when the word at 0x2C84 is set and none of these is: bit 8 of 0x524, the top bit of
// 0x1328, bit 10 of its action's (0x5EC) 0x140, bit 18 of 0x520; else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnCanGuard(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t w520 = M::r32(p + 0x520);
    ctx->gpr[3] = 0;
    if (!M::r32(p + 0x2C84) || (M::r32(p + 0x524) >> 8 & 1) || M::r32(p + 0x1328) >> 31) return;
    const uint32_t a = M::r32(p + 0x5EC);
    if ((a && (M::r32(a + 0x140) >> 10 & 1)) || (w520 >> 18 & 1)) return;
    ctx->gpr[3] = 1;
}
template void d3_PawnCanGuard<MemDirect>(ppu_context*);
template void d3_PawnCanGuard<MemOverlay>(ppu_context*);
