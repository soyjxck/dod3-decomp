// D3FN 00E1DF8C SetTextureControl ret=none state=wip
// cellGcmSetTextureControl (context, index, enable, min lod, max lod, max aniso) (5 callers): method 0x1A0C + 32 *
// index with enable << 31 | min lod << 19 | max lod << 7 | aniso << 4, each field masked as the original's inserts.
// Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1DF8C);

template <class M> void d3_SetTextureControl(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 8)) return D3_LIFTED(M, ctx, 00E1DF8C);
    const uint32_t i = (uint32_t)ctx->gpr[4], en = (uint32_t)ctx->gpr[5], mn = (uint32_t)ctx->gpr[6];
    const uint32_t mx = (uint32_t)ctx->gpr[7], an = (uint32_t)ctx->gpr[8];
    const uint32_t v = (en & 1) << 31 | ((mn << 19) & 0x7FF80000u) | ((mx << 7) & 0x0007FF80u) | ((an << 4) & 0xFF0u);
    M::w32(cur + 4, v);
    M::w32(c + gcm::kCurrent, cur + 8);
    M::w32(cur, 0x00040000u | (0x1A0C + ((i << 5) & 0x1FE0)));
}
template void d3_SetTextureControl<MemDirect>(ppu_context*);
template void d3_SetTextureControl<MemOverlay>(ppu_context*);
