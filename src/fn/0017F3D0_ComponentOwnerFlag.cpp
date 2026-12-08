// D3FN 0017F3D0 ComponentOwnerFlag ret=r3 state=wip
// (component): 0 unless its flags at 0x12C have bit 28; then 1 when it has no owner (0x4C) or the owner's flags at
// 0xB0 have bit 3, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ComponentOwnerFlag(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    if (!(M::r32(c + 0x12C) >> 28 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t o = M::r32(c + 0x4C);
    ctx->gpr[3] = !o || (M::r32(o + 0xB0) >> 3 & 1) ? 1 : 0;
}
template void d3_ComponentOwnerFlag<MemDirect>(ppu_context*);
template void d3_ComponentOwnerFlag<MemOverlay>(ppu_context*);
