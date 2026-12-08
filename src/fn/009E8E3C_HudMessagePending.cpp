// D3FN 009E8E3C HudMessagePending ret=r3 state=wip
// USqex03GameHUDComplicationMessage slot 0x154: 1 when its count at 0xB8 is above 0 or its byte at 0x121 is 1.
#include "cpu/decomp.h"

template <class M> void d3_HudMessagePending(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = (int32_t)M::r32(s + 0xB8) > 0 || M::r8(s + 0x121) == 1 ? 1 : 0;
}
template void d3_HudMessagePending<MemDirect>(ppu_context*);
template void d3_HudMessagePending<MemOverlay>(ppu_context*);
