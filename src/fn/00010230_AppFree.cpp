// D3FN 00010230 AppFree ret=r3 depth=2
// D3ALSO 0141AEC0 008CDA38 008C2768 008C1B78 008C1FDC
// appFree(block): GMalloc's Free, with the proxy that takes the lock (0141AEC0) written into it.
#include "d3/locked_malloc.h"

D3_LIFTED_DECL(00010230);

template <class M> void d3_AppFree(ppu_context* ctx)
{
    const uint32_t g = M::r32(d3mem::kGMalloc);
    if (!g) return D3_LIFTED(M, ctx, 00010230);
    const uint64_t mem = ctx->gpr[3], sp = ctx->gpr[1];
    const uint32_t code = d3mem::slot<M>(g, 0x10);
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = g;        // r3 as the original leaves it: the allocator when the block is null, else what Free returns
    if (__builtin_expect(code == d3mem::kFreeCode, 1)) d3mem::locked_free<M>(ctx, g, (uint32_t)mem);
    else {
        ctx->gpr[3] = g;
        ctx->gpr[4] = mem;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_AppFree<MemDirect>(ppu_context*);
template void d3_AppFree<MemOverlay>(ppu_context*);
