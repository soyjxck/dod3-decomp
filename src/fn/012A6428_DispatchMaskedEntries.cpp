// D3FN 012A6428 DispatchMaskedEntries ret=r3 depth=2 state=wip
// (list, arg, mask bits) (2 callers): d3/masked_dispatch.h with 96-byte records, calling 012A5CC4.
// D3ALSO 012A5CC4
#include "d3/masked_dispatch.h"

template <class M> void d3_DispatchMaskedEntries(ppu_context* ctx)
{
    ctx->gpr[3] = masked_dispatch::run<M>(ctx, 96, 0xD0, [](ppu_context* c) { D3_CALL(M, c, 012A5CC4); });
}
template void d3_DispatchMaskedEntries<MemDirect>(ppu_context*);
template void d3_DispatchMaskedEntries<MemOverlay>(ppu_context*);
