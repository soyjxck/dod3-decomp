// D3FN 00561788 SkelProxyMatrices ret=none unused=r3,v2 depth=1
// FSkeletalMeshSceneProxy's GetPrimitiveMatrices: its matrix and the inverse of it.
#include "d3/matrix_inverse.h"

template <class M> void d3_SkelProxyMatrices(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], to_world = (uint32_t)ctx->gpr[5], to_local = (uint32_t)ctx->gpr[6];
    const V4 m[4] = {v4_ld<M>(self + 16), v4_ld<M>(self + 32), v4_ld<M>(self + 48), v4_ld<M>(self + 64)};
    for (uint32_t i = 0; i < 4; i++) v4_st<M>(to_world + i * 16, m[i]);
    V4 inv[4];
    d3_matrix_inverse(m, v4_ldsplat<M>(0x000F76A0), inv);
    d3_st_rows<M>(to_local, inv);
}
template void d3_SkelProxyMatrices<MemDirect>(ppu_context*);
template void d3_SkelProxyMatrices<MemOverlay>(ppu_context*);
