// D3FN 00F11400 SetConditionalRehashOwn ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (32 callers), d3/tset.h, the key hashed as itself
// (GetTypeHash of a word).
// D3ALSO 0001028C
#include "d3/tset.h"

template <class M> void d3_SetConditionalRehashOwn(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return M::r32(e); });
}
template void d3_SetConditionalRehashOwn<MemDirect>(ppu_context*);
template void d3_SetConditionalRehashOwn<MemOverlay>(ppu_context*);
