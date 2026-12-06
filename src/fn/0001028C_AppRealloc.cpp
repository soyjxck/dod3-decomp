// D3FN 0001028C AppRealloc ret=r3 depth=2
// D3ALSO 0141AE28 008CDC20 008CD6A0 008CDA38 008C45F0 008CD5D8 008C1B78 008C38B4 008C425C 008C2768
// appRealloc(block, size, alignment): GMalloc's Realloc, with the proxy that takes the lock (0141AE28) written into it.
#include "d3/locked_malloc.h"

D3_LIFTED_DECL(0001028C);

template <class M> void d3_AppRealloc(ppu_context* ctx)
{
    const uint32_t g = M::r32(d3mem::kGMalloc);
    if (!g) return D3_LIFTED(M, ctx, 0001028C);
    const uint64_t mem = ctx->gpr[3], size = ctx->gpr[4], align = ctx->gpr[5], sp = ctx->gpr[1];
    const uint32_t code = d3mem::slot<M>(g, 0xC);
    ctx->gpr[1] = sp - 0x90;
    if (__builtin_expect(code == d3mem::kReallocCode, 1)) d3mem::locked_realloc<M>(ctx, g, (uint32_t)mem, (uint32_t)size, (uint32_t)align);
    else {
        ctx->gpr[3] = g;
        ctx->gpr[4] = mem;
        ctx->gpr[5] = size;
        ctx->gpr[6] = align;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_AppRealloc<MemDirect>(ppu_context*);
template void d3_AppRealloc<MemOverlay>(ppu_context*);
