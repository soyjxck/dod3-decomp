// D3FN 000B4410 RingAdvanceRead ret=none state=wip
// (ring, bytes): the reader's position (0x10) moved on by `bytes` rounded up to the ring's alignment (0x14).
#include "cpu/decomp.h"

template <class M> void d3_RingAdvanceRead(ppu_context* ctx)
{
    const uint32_t r = (uint32_t)ctx->gpr[3], align = M::r32(r + 0x14);
    M::w32(r + 0x10, M::r32(r + 0x10) + (((uint32_t)ctx->gpr[4] + align - 1) & ~(align - 1)));
}
template void d3_RingAdvanceRead<MemDirect>(ppu_context*);
template void d3_RingAdvanceRead<MemOverlay>(ppu_context*);
