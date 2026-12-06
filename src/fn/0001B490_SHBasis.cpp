// D3FN 0001B490 SHBasis ret=none unused=r3,f1,v2 depth=2
// SHBasisFunction for three bands: nine numbers (and three zeros) from a direction. The work is d3_sh_basis
// (d3/light_volume.h), which 00170340 has in it; this is for the other callers. When the tables of bands and orders are
// not the known ones, the lifted body does it.
//   D3_CALL(M, ctx, 00A8C07C)
#include "d3/light_volume.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(0001B490);

template <class M> void d3_SHBasis(ppu_context* ctx)
{
    static const uint8_t kL[32] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2};
    static const uint8_t kM[32] = {255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 255, 255, 255, 254, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2};
    uint8_t l[32], m[32];
    M::rd(0x019BD90C, l, 32);
    M::rd(0x019BD930, m, 32);
    if (memcmp(l, kL, 32) || memcmp(m, kM, 32)) return D3_LIFTED(M, ctx, 0001B490);
    const uint32_t out = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    V4 b[3];
    ctx->gpr[1] = sp - 0x150;           // (atan2f is called at the original's depth: 1D0 in all)
    d3_sh_basis<M>(ctx, d3_rf<M>(v), d3_rf<M>(v + 4), d3_rf<M>(v + 8), b);
    ctx->gpr[1] = sp;
    for (uint32_t i = 0; i < 3; i++) v4_st<M>(out + i * 16, b[i]);
}
template void d3_SHBasis<MemDirect>(ppu_context*);
template void d3_SHBasis<MemOverlay>(ppu_context*);
