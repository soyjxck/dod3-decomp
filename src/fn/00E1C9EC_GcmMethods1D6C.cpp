// D3FN 00E1C9EC GcmMethods1D6C ret=none state=wip
// Two one-word GCM states (context, a, b) (22 callers): method 0x1D6C with (a << 4) & 0xFF0, and 0x1D70 with b's
// bytes 0 and 2 swapped. Not enough room for both before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1C9EC);

template <class M> void d3_GcmMethods1D6C(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1C9EC);
    const uint32_t a = (uint32_t)ctx->gpr[4], b = (uint32_t)ctx->gpr[5];
    M::w32(cur + 4, (a << 4) & 0xFF0u);
    M::w32(cur, 0x00041D6Cu);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 12, (b & 0xFF00FF00u) | (b >> 16 & 0xFF) | (b & 0xFF) << 16);
    M::w32(cur + 8, 0x00041D70u);
}
template void d3_GcmMethods1D6C<MemDirect>(ppu_context*);
template void d3_GcmMethods1D6C<MemOverlay>(ppu_context*);
