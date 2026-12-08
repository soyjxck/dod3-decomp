// D3FN 0129A270 MapFindFixedKey4 ret=none state=wip
// (out, map) (1 caller): as 0120EC38 for the key 01AE8F08 (d3/map_fixed_key.h).
#include "d3/map_fixed_key.h"

template <class M> void d3_MapFindFixedKey4(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01AE8F08)));
}
template void d3_MapFindFixedKey4<MemDirect>(ppu_context*);
template void d3_MapFindFixedKey4<MemOverlay>(ppu_context*);
