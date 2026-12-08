// D3FN 0099291C PawnModeByte ret=r3 state=wip
// ASqex03GamePawn (pawn): its mode byte at 0x1037, or for mode 3 the byte at 0x451.
#include "cpu/decomp.h"

template <class M> void d3_PawnModeByte(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t m = M::r8(p + 0x1037);
    ctx->gpr[3] = m == 3 ? M::r8(p + 0x451) : m;
}
template void d3_PawnModeByte<MemDirect>(ppu_context*);
template void d3_PawnModeByte<MemOverlay>(ppu_context*);
