// D3FN 012A4560 DispatchMaskedPasses96 ret=r3 depth=2 state=wip
// (set, a, masks) (3 callers, render thread; 012A14BC's sibling): d3/for_set_bits.h's loop with 96-byte groups and
// 12-byte entries in a 0xD0 frame, calling 012A3EE8 (set, a, the entry, the group, &word). Returns 1 when anything was
// called, else 0.
// D3ALSO 012A3EE8
#include "d3/for_set_bits.h"

template <class M> void d3_DispatchMaskedPasses96(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], m = (uint32_t)ctx->gpr[5];
    ctx->gpr[3] = for_set_bits::run<M>(ctx, s, a, m, 96, 12, 0xD0, [](ppu_context* c) { D3_CALL(M, c, 012A3EE8); });
}
template void d3_DispatchMaskedPasses96<MemDirect>(ppu_context*);
template void d3_DispatchMaskedPasses96<MemOverlay>(ppu_context*);
