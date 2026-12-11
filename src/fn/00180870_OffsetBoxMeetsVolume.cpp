// D3FN 00180870 OffsetBoxMeetsVolume ret=r3 unused=v2
// (convex volume, a, b, extent): as 0017E178 for the box centred at a + b (vaddfp).
#include "d3/convex_volume.h"

template <class M> void d3_OffsetBoxMeetsVolume(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], b = (uint32_t)ctx->gpr[5], x = (uint32_t)ctx->gpr[6];
    const uint32_t mask = M::r32(0x0017E170);
    const float o[3] = { d3_rf<M>(a) + d3_rf<M>(b), d3_rf<M>(a + 4) + d3_rf<M>(b + 4), d3_rf<M>(a + 8) + d3_rf<M>(b + 8) };
    const float e[3] = { convex::clear(d3_rf<M>(x), mask), convex::clear(d3_rf<M>(x + 4), mask), convex::clear(d3_rf<M>(x + 8), mask) };
    ctx->gpr[3] = convex::box_meets<M>(v, o, e, mask) ? 1 : 0;
}
template void d3_OffsetBoxMeetsVolume<MemDirect>(ppu_context*);
template void d3_OffsetBoxMeetsVolume<MemOverlay>(ppu_context*);
