// D3FN 0135E09C MapFindFixedKey3 ret=none state=wip
// (out, map) (1 caller): as 0120EC38 for the key 01A2547C (d3/map_fixed_key.h).
#include "d3/map_fixed_key.h"

template <class M> void d3_MapFindFixedKey3(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01A2547C)));
}
template void d3_MapFindFixedKey3<MemDirect>(ppu_context*);
template void d3_MapFindFixedKey3<MemOverlay>(ppu_context*);
