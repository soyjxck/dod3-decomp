// D3FN 00A8BE80 powf ret=f1 depth=2
// powf (x in f1, y in f2); see d3/powf.h.
#include "d3/powf.h"

template <class M> void d3_powf(ppu_context* ctx)
{
    ctx->fpr[1] = (double)game_powf::powf<M>((float)ctx->fpr[1], ctx->fpr[2]);
}
template void d3_powf<MemDirect>(ppu_context*);
template void d3_powf<MemOverlay>(ppu_context*);
