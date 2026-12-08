// D3FN 00E1C874 SetWaitLabel ret=none state=wip
// cellGcmSetWaitLabel (context, index, value) (9 callers): methods 0x64 (index * 16, masked to 0xFF0) and 0x68 (the
// value). Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1C874);

template <class M> void d3_SetWaitLabel(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 16)) return D3_LIFTED(M, ctx, 00E1C874);
    M::w32(cur + 4, (uint32_t)ctx->gpr[4] << 4 & 0xFF0u);
    M::w32(cur, 0x00040064u);
    M::w32(c + gcm::kCurrent, cur + 16);
    M::w32(cur + 12, (uint32_t)ctx->gpr[5]);
    M::w32(cur + 8, 0x00040068u);
}
template void d3_SetWaitLabel<MemDirect>(ppu_context*);
template void d3_SetWaitLabel<MemOverlay>(ppu_context*);
