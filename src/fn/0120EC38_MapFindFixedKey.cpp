// D3FN 0120EC38 MapFindFixedKey ret=none state=wip
// (out, map): *out = the value of the map's pair whose key is 01A22E34 (d3/map_fixed_key.h). As in the original, a
// missing key reads the word at guest address 0.
#include "d3/map_fixed_key.h"

template <class M> void d3_MapFindFixedKey(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01A22E34)));
}
template void d3_MapFindFixedKey<MemDirect>(ppu_context*);
template void d3_MapFindFixedKey<MemOverlay>(ppu_context*);
