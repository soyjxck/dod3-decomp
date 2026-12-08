// D3FN 01299E80 FixedKeyValue8DB8 ret=none state=wip
// (out, map) (1 caller): *out = the map's value for the key 01AE8DB8 (d3/map_fixed_key.h; a missing key reads the
// word at guest address 0, as the original does; instruction text compared with 00F1C210).
#include "d3/map_fixed_key.h"

template <class M> void d3_FixedKeyValue8DB8(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01AE8DB8u)));
}
template void d3_FixedKeyValue8DB8<MemDirect>(ppu_context*);
template void d3_FixedKeyValue8DB8<MemOverlay>(ppu_context*);
