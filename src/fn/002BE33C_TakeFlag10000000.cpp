// D3FN 002BE33C TakeFlag10000000 ret=r3 state=wip
// (slot 0x1C of vtable 0165E800): returns bit 0x10000000 of its 0x68 and clears it.
#include "cpu/decomp.h"

template <class M> void d3_TakeFlag10000000(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(s + 0x68);
    M::w32(s + 0x68, w & ~0x10000000u);
    ctx->gpr[3] = w >> 28 & 1;
}
template void d3_TakeFlag10000000<MemDirect>(ppu_context*);
template void d3_TakeFlag10000000<MemOverlay>(ppu_context*);
