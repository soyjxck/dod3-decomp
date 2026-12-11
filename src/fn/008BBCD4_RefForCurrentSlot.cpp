// D3FN 008BBCD4 RefForCurrentSlot ret=none unused=r3
// (out, table) (4 callers): *out = the table's ref-counted object (words from 0x10) for the current slot (the byte
// the global at 0199E594 points at), its count at 4 up by one when there is one.
#include "cpu/decomp.h"

template <class M> void d3_RefForCurrentSlot(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], t = (uint32_t)ctx->gpr[4];
    const uint32_t v = M::r32(t + ((uint32_t)M::r8(M::r32(0x0199E594)) << 2) + 0x10);
    M::w32(out, v);
    if (v) M::w32(v + 4, M::r32(v + 4) + 1);
}
template void d3_RefForCurrentSlot<MemDirect>(ppu_context*);
template void d3_RefForCurrentSlot<MemOverlay>(ppu_context*);
