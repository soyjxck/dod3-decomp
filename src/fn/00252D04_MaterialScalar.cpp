// D3FN 00252D04 MaterialScalar ret=r3 unused=f1 depth=2
// A material instance proxy's scalar parameter by name: (proxy, name, out, context). 1: found.
// f1 stays unused=, not proven: the float found, or a callee's, decided inside d3/material_lookup.h find_from. Its callers are virtual; none is known to read it.
#include "d3/material_lookup.h"

template <class M> void d3_MaterialScalar(ppu_context* ctx)
{
    using namespace material_lookup;
    ctx->gpr[3] = find_from<M, Scalar>(ctx, (uint32_t)ctx->gpr[3], true, ctx->gpr[4], ctx->gpr[5], ctx->gpr[6], ctx->gpr[1]);
}
template void d3_MaterialScalar<MemDirect>(ppu_context*);
template void d3_MaterialScalar<MemOverlay>(ppu_context*);
