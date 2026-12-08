// D3FN 0018E808 ProxyBounds ret=none state=wip
// (out, proxy) (6 callers): the seven words of the bounds at 0x3C of the proxy's primitive (4).
#include "cpu/decomp.h"

template <class M> void d3_ProxyBounds(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = M::r32((uint32_t)ctx->gpr[4] + 4);
    for (uint32_t k = 0; k < 28; k += 4) M::w32(out + k, M::r32(o + 0x3C + k));
}
template void d3_ProxyBounds<MemDirect>(ppu_context*);
template void d3_ProxyBounds<MemOverlay>(ppu_context*);
