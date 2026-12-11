// D3FN 008CDA38 MallocFree ret=none unused=r3 depth=2
// The game's allocator object, slot 0x10: Free(block). Finds the heap by the block's size, and frees it there.
// r3: scratch of 008C1FDC/008C2768's free (void) on a free; inside heap.h's release, not reachable natively (Mac's liveness pass to prove unused)
#include "d3/heap.h"

D3_LIFTED_DECL(008CDA38);

template <class M> void d3_MallocFree(ppu_context* ctx)
{
    if (!heap::free_any<M>(ctx, (uint32_t)ctx->gpr[4])) D3_LIFTED(M, ctx, 008CDA38);
}
template void d3_MallocFree<MemDirect>(ppu_context*);
template void d3_MallocFree<MemOverlay>(ppu_context*);
