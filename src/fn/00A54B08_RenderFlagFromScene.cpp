// D3FN 00A54B08 RenderFlagFromScene ret=r3 state=wip
// ASqex03GameRender slot 0x3C4: the global at 01A12DC0 becomes 1 when the word at 0x1EC is set or the top bit of
// 0x1F0 is, else 0. r3 is left as the original leaves it (that value).
#include "cpu/decomp.h"

template <class M> void d3_RenderFlagFromScene(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(s + 0x1EC);
    M::w32(0x01A12DC0, 0);
    const uint32_t f = a || M::r32(s + 0x1F0) >> 31 ? 1 : 0;
    if (f) M::w32(0x01A12DC0, 1);
    ctx->gpr[3] = f;
}
template void d3_RenderFlagFromScene<MemDirect>(ppu_context*);
template void d3_RenderFlagFromScene<MemOverlay>(ppu_context*);
