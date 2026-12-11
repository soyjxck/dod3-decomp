// D3FN 01028014 RehashOwnedSet ret=none unused=r3 depth=2
// (owner) (4 callers): with 0x24 and 0x28 set, the set at 0x20 rehashed for its live elements (count 4 less the free
// count 0x2C), shrinking allowed, keys by UE3's pointer hash: d3/tset.h's conditional_rehash, inlined here by the
// original in a 0xA0-byte frame.
// D3ALSO 0001028C
#include "d3/pointer_hash.h"
#include "d3/tset.h"

template <class M> void d3_RehashOwnedSet(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    if (!M::r32(o + 0x24) || !M::r32(o + 0x28)) return;
    const uint32_t s = M::r32(o + 0x20);
    tset::conditional_rehash<M>(ctx, s, M::r32(s + 4) - M::r32(s + 0x2C), true,
                                [](uint32_t e) { return phash::round1(M::r32(e)); }, 0xA0);
}
template void d3_RehashOwnedSet<MemDirect>(ppu_context*);
template void d3_RehashOwnedSet<MemOverlay>(ppu_context*);
