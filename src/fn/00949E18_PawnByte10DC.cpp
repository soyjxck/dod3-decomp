// D3FN 00949E18 PawnByte10DC ret=r3 state=wip
// ASqex03GamePawn slot 0x748: 1 when the byte at 0x10DC is set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnByte10DC(ppu_context* ctx)
{
    ctx->gpr[3] = M::r8((uint32_t)ctx->gpr[3] + 0x10DC) ? 1 : 0;
}
template void d3_PawnByte10DC<MemDirect>(ppu_context*);
template void d3_PawnByte10DC<MemOverlay>(ppu_context*);
