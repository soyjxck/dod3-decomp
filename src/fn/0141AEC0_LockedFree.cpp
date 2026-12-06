// D3FN 0141AEC0 LockedFree ret=none unused=r3 depth=2
// D3ALSO 00049D20 000C4800 008CDC20 008CD6A0 008CDA38 008C45F0 008CD5D8 008C1B78 008C38B4 008C425C 008C2768
// GMalloc's slot 0x10, Free(block): the lock, the allocator's Free, the lock given back. No block: nothing.
#include "d3/locked_malloc.h"

template <class M> void d3_LockedFree(ppu_context* ctx)
{
    d3mem::locked_free<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_LockedFree<MemDirect>(ppu_context*);
template void d3_LockedFree<MemOverlay>(ppu_context*);
