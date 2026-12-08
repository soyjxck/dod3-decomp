// D3FN 0017E178 BoxMeetsVolume ret=r3 state=wip
// (convex volume, centre, extent): 1 when the box is not wholly beyond any of the volume's planes, else 0. The
// absolute values clear the bits of the word at 0017E170. (12 callers; d3/convex_volume.h.)
#include "d3/convex_volume.h"

template <class M> void d3_BoxMeetsVolume(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[3], c = (uint32_t)ctx->gpr[4], x = (uint32_t)ctx->gpr[5];
    const uint32_t mask = M::r32(0x0017E170);
    const float o[3] = { d3_rf<M>(c), d3_rf<M>(c + 4), d3_rf<M>(c + 8) };
    const float e[3] = { convex::clear(d3_rf<M>(x), mask), convex::clear(d3_rf<M>(x + 4), mask), convex::clear(d3_rf<M>(x + 8), mask) };
    ctx->gpr[3] = convex::box_meets<M>(v, o, e, mask) ? 1 : 0;
}
template void d3_BoxMeetsVolume<MemDirect>(ppu_context*);
template void d3_BoxMeetsVolume<MemOverlay>(ppu_context*);
