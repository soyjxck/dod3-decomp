// D3FN 0120FDC0 MapFindFixedKey2 ret=none state=wip
// (out, map): as 0120EC38 for the key 01A22AEC.
#include "d3/map_fixed_key.h"

template <class M> void d3_MapFindFixedKey2(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01A22AEC)));
}
template void d3_MapFindFixedKey2<MemDirect>(ppu_context*);
template void d3_MapFindFixedKey2<MemOverlay>(ppu_context*);
