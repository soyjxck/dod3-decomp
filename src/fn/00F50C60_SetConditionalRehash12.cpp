// D3FN 00F50C60 SetConditionalRehash12 ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (4 callers) for 12-byte elements { key, hash next 4,
// hash index 8 }, keys by UE3's pointer hash: d3/tset.h's conditional_rehash in a 0xC0-byte frame.
// D3ALSO 0001028C
#include "d3/pointer_hash.h"
#include "d3/tset.h"

template <class M> void d3_SetConditionalRehash12(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return phash::round1(M::r32(e)); }, 0xC0, 12, 4, 8);
}
template void d3_SetConditionalRehash12<MemDirect>(ppu_context*);
template void d3_SetConditionalRehash12<MemOverlay>(ppu_context*);
