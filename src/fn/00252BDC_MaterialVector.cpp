// D3FN 00252BDC MaterialVector ret=r3 unused=f1 depth=2
// A material instance proxy's vector parameter by name: (proxy, name, out, context). 1: found.
// f1 stays unused=, not proven: the last float the lookup copied, or a callee's, decided inside d3/material_lookup.h find_from. Its callers are virtual; none is known to read it.
#include "d3/material_lookup.h"

template <class M> void d3_MaterialVector(ppu_context* ctx)
{
    using namespace material_lookup;
    ctx->gpr[3] = find_from<M, Vector>(ctx, (uint32_t)ctx->gpr[3], true, ctx->gpr[4], ctx->gpr[5], ctx->gpr[6], ctx->gpr[1]);
}
template void d3_MaterialVector<MemDirect>(ppu_context*);
template void d3_MaterialVector<MemOverlay>(ppu_context*);
