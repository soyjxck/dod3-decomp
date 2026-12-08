// D3FN 006059A8 ElementResources ret=r3 state=wip
// (mesh, out, fill) (14 callers): out[i] = each element's word at 0x18 (12-byte elements, count 0xD4 read each time);
// with fill, the rest of out's 16 words zero. Returns how many words were written.
#include "cpu/decomp.h"

template <class M> void d3_ElementResources(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const bool fill = (uint32_t)ctx->gpr[5] != 0;
    uint32_t i = 0;
    for (; i < M::r32(m + 0xD4); i++) M::w32(out + 4 * i, M::r32(m + 12 * i + 0x18));
    if (fill)
        for (; i < 16; i++) M::w32(out + 4 * i, 0);
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)i;
}
template void d3_ElementResources<MemDirect>(ppu_context*);
template void d3_ElementResources<MemOverlay>(ppu_context*);
