// D3FN 001873A0 OwnerFlag20000 ret=r3 state=wip
// (slot 0xE4 of vtable 0163A2A8): 0 when its owner's (0xA8) mode byte (0x3CC) is 0, 1, 6 or 8; else bit 0x20000 of the
// owner's 0x624.
#include "cpu/decomp.h"

template <class M> void d3_OwnerFlag20000(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[3] + 0xA8);
    const uint32_t b = M::r8(p + 0x3CC);
    ctx->gpr[3] = b == 0 || b == 1 || b == 6 || b == 8 ? 0 : M::r32(p + 0x624) >> 17 & 1;
}
template void d3_OwnerFlag20000<MemDirect>(ppu_context*);
template void d3_OwnerFlag20000<MemOverlay>(ppu_context*);
