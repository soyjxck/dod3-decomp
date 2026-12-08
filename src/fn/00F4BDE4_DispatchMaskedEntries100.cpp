// D3FN 00F4BDE4 DispatchMaskedEntries100 ret=r3 depth=2 state=wip
// (list, arg, mask bits) (1 caller): d3/masked_dispatch.h with 100-byte records, calling 00F4A340.
// D3ALSO 00F4A340
#include "d3/masked_dispatch.h"

template <class M> void d3_DispatchMaskedEntries100(ppu_context* ctx)
{
    ctx->gpr[3] = masked_dispatch::run<M>(ctx, 100, 0xD0, [](ppu_context* c) { D3_CALL(M, c, 00F4A340); });
}
template void d3_DispatchMaskedEntries100<MemDirect>(ppu_context*);
template void d3_DispatchMaskedEntries100<MemOverlay>(ppu_context*);
