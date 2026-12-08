// D3FN 00F5E33C CopyLocalToWorld ret=none state=wip
// UArrowComponent slot 0x204 (59 classes) (out, component): the component's matrix at 0x90 to out, as four aligned
// quadwords, all read before any is written.
#include "cpu/decomp.h"

template <class M> void d3_CopyLocalToWorld(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], c = (uint32_t)ctx->gpr[4];
    uint32_t q[16];
    for (uint32_t k = 0; k < 16; k++) q[k] = M::r32(((c + 0x90 + (k >> 2) * 16) & ~15u) + (k & 3) * 4);
    for (uint32_t k = 0; k < 16; k++) M::w32(((out + (k >> 2) * 16) & ~15u) + (k & 3) * 4, q[k]);
}
template void d3_CopyLocalToWorld<MemDirect>(ppu_context*);
template void d3_CopyLocalToWorld<MemOverlay>(ppu_context*);
