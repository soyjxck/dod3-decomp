// D3FN 008C31E4 HeapTreeMalloc ret=r3 depth=2
// dlmalloc's tmalloc_large(heap, size): called by malloc only, which takes it in; here for its recordings.
#include "d3/heap.h"

template <class M> void d3_HeapTreeMalloc(ppu_context* ctx)
{
    ctx->gpr[3] = heap::tree_malloc_large<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_HeapTreeMalloc<MemDirect>(ppu_context*);
template void d3_HeapTreeMalloc<MemOverlay>(ppu_context*);
