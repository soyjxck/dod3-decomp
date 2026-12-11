// D3FN 008C2768 MainHeapFree ret=none unused=r3 depth=2
// dlmalloc's free(block), to the main heap.
// r3: scratch of dlmalloc's free on each of its paths, inside heap.h's release; not reachable natively (Mac's liveness pass
// to prove unused)
#include "d3/heap.h"

D3_LIFTED_DECL(008C2768);

template <class M> void d3_MainHeapFree(ppu_context* ctx)
{
    if (!heap::release<M>(ctx, heap::kMain, (uint32_t)ctx->gpr[3])) D3_LIFTED(M, ctx, 008C2768);
}
template void d3_MainHeapFree<MemDirect>(ppu_context*);
template void d3_MainHeapFree<MemOverlay>(ppu_context*);
