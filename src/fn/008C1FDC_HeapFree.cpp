// D3FN 008C1FDC HeapFree ret=none unused=r3 depth=2
// dlmalloc's mspace_free(heap, block).
// r3: scratch of dlmalloc's free on each of its paths, inside heap.h's release; not reachable natively (Mac's liveness pass
// to prove unused)
#include "d3/heap.h"

D3_LIFTED_DECL(008C1FDC);

template <class M> void d3_HeapFree(ppu_context* ctx)
{
    if (!heap::release<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4])) D3_LIFTED(M, ctx, 008C1FDC);
}
template void d3_HeapFree<MemDirect>(ppu_context*);
template void d3_HeapFree<MemOverlay>(ppu_context*);
