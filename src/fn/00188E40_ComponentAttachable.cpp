// D3FN 00188E40 ComponentAttachable ret=r3 state=wip
// (component) (3 callers): 1 when its owner (0x4C), if any, has both top bits of 0xAC, and it has no 0x108, no flag
// 0x400000 of 0x10C and no 0x110; else 0.
#include "cpu/decomp.h"

template <class M> void d3_ComponentAttachable(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], o = M::r32(c + 0x4C);
    if (o && (M::r32(o + 0xAC) >> 30) != 3) {
        ctx->gpr[3] = 0;
        return;
    }
    ctx->gpr[3] = !M::r32(c + 0x108) && !(M::r32(c + 0x10C) >> 22 & 1) && !M::r32(c + 0x110) ? 1 : 0;
}
template void d3_ComponentAttachable<MemDirect>(ppu_context*);
template void d3_ComponentAttachable<MemOverlay>(ppu_context*);
