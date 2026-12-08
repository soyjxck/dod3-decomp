// D3FN 01190DB4 IntMapFindRef ret=r3 state=wip
// TMap<word, word>::FindRef (map, key) (1 caller): the value for the key (its own hash; d3/map_fixed_key.h), or 0.
#include "d3/map_fixed_key.h"

template <class M> void d3_IntMapFindRef(ppu_context* ctx)
{
    const uint32_t a = mapkey::value_at<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
    ctx->gpr[3] = a ? M::r32(a) : 0;
}
template void d3_IntMapFindRef<MemDirect>(ppu_context*);
template void d3_IntMapFindRef<MemOverlay>(ppu_context*);
