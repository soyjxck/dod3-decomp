// D3FN 00182F74 UpdateUniformCache ret=none unused=r3,f1 depth=8
// All values of a material's shaders for this frame: (cache, the material's expressions, context, force). Nothing to do
// when the cache has this frame's and is not forced. See uniform_expr.h (the expressions) and uniform_cache.h (an array
// of another size).
// f1 stays unused=, not proven: the original leaves the last guest expression's f1; d3/uniform_expr.h evaluates them natively and does not track it. Its callers are virtual; none is known to read it.
#include "d3/uniform_cache.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(00182F74);

template <class M> void d3_UpdateUniformCache(ppu_context* ctx)
{
    if (!uniform_cache::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5], (uint32_t)ctx->gpr[6] != 0, ctx->gpr[1]))
        D3_LIFTED(M, ctx, 00182F74);
}
template void d3_UpdateUniformCache<MemDirect>(ppu_context*);
template void d3_UpdateUniformCache<MemOverlay>(ppu_context*);
