// D3FN 00A8C07C atan2f ret=f1 depth=2
// atan2f (y in f1, x in f2); with an infinity or a NaN the lifted body.
#include "d3/angle.h"

D3_LIFTED_DECL(00A8C07C);

template <class M> void d3_atan2f(ppu_context* ctx)
{
    const float y = (float)ctx->fpr[1], x = (float)ctx->fpr[2];
    if (angle::ordinary(x) && angle::ordinary(y)) ctx->fpr[1] = (double)angle::atan2<M>(y, x);
    else D3_LIFTED(M, ctx, 00A8C07C);
}
template void d3_atan2f<MemDirect>(ppu_context*);
template void d3_atan2f<MemOverlay>(ppu_context*);
