// D3FN 008CD6A0 MallocMalloc ret=r3 depth=2
// The game's allocator object, slot 8: Malloc(size, alignment). Finds the heap by the size.
#include "d3/heap.h"

template <class M> void d3_MallocMalloc(ppu_context* ctx)
{
    ctx->gpr[3] = heap::malloc_any<M>(ctx, ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
}
template void d3_MallocMalloc<MemDirect>(ppu_context*);
template void d3_MallocMalloc<MemOverlay>(ppu_context*);
