// D3FN 00BF2580 SetVectorDirty ret=none state=wip
// (object, vector): the vector to 0x68 and 1 to the word at 0x74.
#include "cpu/decomp.h"

template <class M> void d3_SetVectorDirty(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    M::w32(o + 0x68, M::r32(v));
    M::w32(o + 0x70, M::r32(v + 8));
    M::w32(o + 0x6C, M::r32(v + 4));
    M::w32(o + 0x74, 1);
}
template void d3_SetVectorDirty<MemDirect>(ppu_context*);
template void d3_SetVectorDirty<MemOverlay>(ppu_context*);
