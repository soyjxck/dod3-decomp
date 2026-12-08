// D3FN 00F484F0 SetConditionalRehash100 ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (32 callers) for 100-byte elements keyed by two
// words (UE3's pointer hash of words 0x20 then 0x1C, as 00F47F78 finds them; hash next 0x5C, hash index 0x60):
// d3/tset.h's conditional_rehash in a 0xC0 frame.
// D3ALSO 0001028C
#include "d3/pointer_hash.h"
#include "d3/tset.h"

template <class M> void d3_SetConditionalRehash100(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return phash::pair(M::r32(e + 0x20), M::r32(e + 0x1C)); }, 0xC0, 100,
                                0x5C, 0x60);
}
template void d3_SetConditionalRehash100<MemDirect>(ppu_context*);
template void d3_SetConditionalRehash100<MemOverlay>(ppu_context*);
