// D3FN 0141ADA0 LockedMalloc ret=r3 depth=2
// D3ALSO 00049D20 000C4800 008CDC20 008CD6A0 008CDA38 008C45F0 008CD5D8 008C1B78 008C38B4 008C425C 008C2768
// GMalloc's slot 8, Malloc(size, alignment): the lock, the allocator's Malloc, the lock given back.
#include "d3/locked_malloc.h"

template <class M> void d3_LockedMalloc(ppu_context* ctx)
{
    d3mem::locked_malloc<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
}
template void d3_LockedMalloc<MemDirect>(ppu_context*);
template void d3_LockedMalloc<MemOverlay>(ppu_context*);
