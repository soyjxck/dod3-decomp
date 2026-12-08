// D3FN 0120F548 FixedKeyValue2C3C ret=none state=wip
// (out, map) (1 caller): *out = the map's value for the key 01A22C3C (d3/map_fixed_key.h; a missing key reads the
// word at guest address 0, as the original does; instruction text compared with 00F1C210).
#include "d3/map_fixed_key.h"

template <class M> void d3_FixedKeyValue2C3C(ppu_context* ctx)
{
    M::w32((uint32_t)ctx->gpr[3], M::r32(mapkey::value_at<M>((uint32_t)ctx->gpr[4], 0x01A22C3Cu)));
}
template void d3_FixedKeyValue2C3C<MemDirect>(ppu_context*);
template void d3_FixedKeyValue2C3C<MemOverlay>(ppu_context*);
