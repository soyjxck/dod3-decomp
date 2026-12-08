// D3FN 00932CD4 PawnClearCurrentMove ret=none state=wip
// ASqex03GamePawn slot 0x538: the current move's words (0x678..0x680, 0x68C, 0x690) and byte 0x688 zero, and the top
// three bits of 0x684 cleared.
#include "cpu/decomp.h"

template <class M> void d3_PawnClearCurrentMove(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(p + 0x684) & 0x1FFFFFFFu;
    M::w32(p + 0x678, 0);
    M::w32(p + 0x67C, 0);
    M::w32(p + 0x680, 0);
    M::w8(p + 0x688, 0);
    M::w32(p + 0x68C, 0);
    M::w32(p + 0x690, 0);
    M::w32(p + 0x684, w);
}
template void d3_PawnClearCurrentMove<MemDirect>(ppu_context*);
template void d3_PawnClearCurrentMove<MemOverlay>(ppu_context*);
