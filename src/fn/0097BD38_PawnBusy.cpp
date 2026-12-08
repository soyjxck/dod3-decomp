// D3FN 0097BD38 PawnBusy ret=r3 state=wip
// ASqex03GamePawn slot 0xA00: 1 when its flags (0x520) have bit 20, or its action (0x5EC) has bit 0 at 0x148; else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnBusy(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (M::r32(p + 0x520) >> 20 & 1) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t a = M::r32(p + 0x5EC);
    ctx->gpr[3] = a && (M::r32(a + 0x148) & 1) ? 1 : 0;
}
template void d3_PawnBusy<MemDirect>(ppu_context*);
template void d3_PawnBusy<MemOverlay>(ppu_context*);
