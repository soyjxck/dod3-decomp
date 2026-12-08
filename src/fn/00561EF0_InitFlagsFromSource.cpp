// D3FN 00561EF0 InitFlagsFromSource ret=none state=wip
// (object, source) (4 callers): the object's vtable set to 0164D818, and in its flags at 4: the top three bits from the
// source's byte at 0x60, 0x10000000 cleared, and 0x08000000 from bit 28 of the source's 0x3C (stored twice, as in the
// original).
#include "cpu/decomp.h"

template <class M> void d3_InitFlagsFromSource(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], src = (uint32_t)ctx->gpr[4];
    const uint32_t w0 = M::r32(o + 4);
    M::w32(o, 0x0164D818u);
    uint32_t w = (w0 & 0x0FFFFFFFu) | ((uint32_t)M::r8(src + 0x60) << 29);
    M::w32(o + 4, w);
    w = (w & ~0x08000000u) | ((M::r32(src + 0x3C) >> 1) & 0x08000000u);
    M::w32(o + 4, w);
}
template void d3_InitFlagsFromSource<MemDirect>(ppu_context*);
template void d3_InitFlagsFromSource<MemOverlay>(ppu_context*);
