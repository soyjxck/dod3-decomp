// D3FN 00F1B8E0 FixedKeyValue1A20 ret=none state=wip
// (out, map) (1 caller): *out = the map's value for the key 01A11A20 (d3/map_fixed_key.h; a missing key reads the
// word at guest address 0, as the original does).
#include "d3/map_fixed_key.h"

template <class M> void d3_FixedKeyValue1A20(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01A11A20u)));
}
template void d3_FixedKeyValue1A20<MemDirect>(ppu_context*);
template void d3_FixedKeyValue1A20<MemOverlay>(ppu_context*);
