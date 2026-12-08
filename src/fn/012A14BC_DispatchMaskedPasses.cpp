// D3FN 012A14BC DispatchMaskedPasses ret=r3 depth=2 state=wip
// (set, a, masks) (3 callers, render thread): d3/for_set_bits.h's loop with 100-byte groups and 20-byte entries in a
// 0xD0 frame, calling 012A0D58 (set, a, the entry, the group, &word). Returns 1 when anything was called, else 0.
// D3ALSO 012A0D58
#include "d3/for_set_bits.h"

template <class M> void d3_DispatchMaskedPasses(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], m = (uint32_t)ctx->gpr[5];
    ctx->gpr[3] = for_set_bits::run<M>(ctx, s, a, m, 100, 20, 0xD0, [](ppu_context* c) { D3_CALL(M, c, 012A0D58); });
}
template void d3_DispatchMaskedPasses<MemDirect>(ppu_context*);
template void d3_DispatchMaskedPasses<MemOverlay>(ppu_context*);
