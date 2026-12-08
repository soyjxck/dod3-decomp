// D3FN 00180680 SphereMeetsVolume ret=r3 state=wip
// (convex volume, centre, &radius): 1 when the sphere is not wholly beyond any of the volume's planes, else 0.
#include "d3/convex_volume.h"

template <class M> void d3_SphereMeetsVolume(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[3], c = (uint32_t)ctx->gpr[4];
    const float o[3] = { d3_rf<M>(c), d3_rf<M>(c + 4), d3_rf<M>(c + 8) };
    ctx->gpr[3] = convex::sphere_meets<M>(v, o, d3_rf<M>((uint32_t)ctx->gpr[5])) ? 1 : 0;
}
template void d3_SphereMeetsVolume<MemDirect>(ppu_context*);
template void d3_SphereMeetsVolume<MemOverlay>(ppu_context*);
