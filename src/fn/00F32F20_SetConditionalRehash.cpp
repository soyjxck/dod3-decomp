// D3FN 00F32F20 SetConditionalRehash ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (62 callers), d3/tset.h, the key hashed by UE3's
// pointer hash (d3/pointer_hash.h).
// D3ALSO 0001028C
#include "d3/tset.h"
#include "d3/pointer_hash.h"

template <class M> void d3_SetConditionalRehash(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return phash::round1(M::r32(e)); });
}
template void d3_SetConditionalRehash<MemDirect>(ppu_context*);
template void d3_SetConditionalRehash<MemOverlay>(ppu_context*);
