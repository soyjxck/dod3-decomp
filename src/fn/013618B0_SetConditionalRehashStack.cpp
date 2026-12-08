// D3FN 013618B0 SetConditionalRehashStack ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (1 caller) for a set on the second memory stack
// (01A12A34: the hash is never freed, a larger one is a fresh block) with 16-byte elements whose key object carries its
// hash at 0x118: d3/tset.h's conditional_rehash.
// D3ALSO 0013D9C0
#include "d3/tset.h"

template <class M> void d3_SetConditionalRehashStack(ppu_context* ctx)
{
    tset::conditional_rehash<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0,
                                [](uint32_t e) { return M::r32(M::r32(e) + 0x118); }, 0xB0, 16, 8, 0xC, 0x01A12A34);
}
template void d3_SetConditionalRehashStack<MemDirect>(ppu_context*);
template void d3_SetConditionalRehashStack<MemOverlay>(ppu_context*);
