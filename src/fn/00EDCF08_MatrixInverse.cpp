// D3FN 00EDCF08 MatrixInverse ret=none unused=f1,v2,r3 depth=1
// The inverse of a 4x4 matrix: (to, from). A matrix whose upper 3x3 is all but zero gives zeros with a 1 in the corner.
#include "d3/matrix4.h"

template <class M> void d3_MatrixInverse(ppu_context* ctx)
{
    const uint32_t to = (uint32_t)ctx->gpr[3], from = (uint32_t)ctx->gpr[4];
    const V4 one = v4_splat(M::overlay ? d3_rf<M>(0x00EDCF00) : 1.0f), eps = v4_splat(M::overlay ? d3_rf<M>(0x00EDCE90) : 1e-8f);
    const matrix4::M4 r = matrix4::inverse_or_nothing(matrix4::load<M>(from), one, eps);
    for (int i = 0; i < 4; i++) v4_st<M>(to + (uint32_t)i * 16, v4_fix(r.r[i]));
}
template void d3_MatrixInverse<MemDirect>(ppu_context*);
template void d3_MatrixInverse<MemOverlay>(ppu_context*);
