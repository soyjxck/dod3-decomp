// D3FN 008C3EE0 HeapMalloc ret=r3 depth=2
// dlmalloc's mspace_malloc(heap, size).
#include "d3/heap.h"

template <class M> void d3_HeapMalloc(ppu_context* ctx)
{
    ctx->gpr[3] = heap::alloc<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_HeapMalloc<MemDirect>(ppu_context*);
template void d3_HeapMalloc<MemOverlay>(ppu_context*);
