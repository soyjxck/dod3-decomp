// D3FN 0129EAC4 SetConditionalRehashPair ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (4 callers) for 24-byte elements keyed by two words
// (UE3's pointer hash of words 0 then 4; hash next 0x10, hash index 0x14): d3/tset.h's conditional_rehash in a 0xB0
// frame.
// D3ALSO 0001028C
#include "d3/pointer_hash.h"
#include "d3/tset.h"

template <class M> void d3_SetConditionalRehashPair(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return phash::pair(M::r32(e), M::r32(e + 4)); }, 0xB0, 24, 0x10, 0x14);
}
template void d3_SetConditionalRehashPair<MemDirect>(ppu_context*);
template void d3_SetConditionalRehashPair<MemOverlay>(ppu_context*);
