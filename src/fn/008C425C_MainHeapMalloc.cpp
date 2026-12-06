// D3FN 008C425C MainHeapMalloc ret=r3 depth=2
// dlmalloc's malloc(size), from the main heap.
#include "d3/heap.h"

template <class M> void d3_MainHeapMalloc(ppu_context* ctx)
{
    ctx->gpr[3] = heap::alloc<M>(ctx, heap::kMain, (uint32_t)ctx->gpr[3]);
}
template void d3_MainHeapMalloc<MemDirect>(ppu_context*);
template void d3_MainHeapMalloc<MemOverlay>(ppu_context*);
