// D3FN 00F4D9A8 DispatchMaskedEntries36 ret=r3 depth=2 state=wip
// (list, arg, mask bits) (1 caller): d3/masked_dispatch.h with 100-byte records and 36-byte items, calling 00F4C5FC.
// D3ALSO 00F4C5FC
#include "d3/masked_dispatch.h"

template <class M> void d3_DispatchMaskedEntries36(ppu_context* ctx)
{
    ctx->gpr[3] = masked_dispatch::run<M>(ctx, 100, 0xD0, [](ppu_context* c) { D3_CALL(M, c, 00F4C5FC); }, 36);
}
template void d3_DispatchMaskedEntries36<MemDirect>(ppu_context*);
template void d3_DispatchMaskedEntries36<MemOverlay>(ppu_context*);
