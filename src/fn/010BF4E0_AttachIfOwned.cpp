// D3FN 010BF4E0 AttachIfOwned ret=none depth=2 state=wip
// (slot 0x30 of vtable 016771FC) (object, other): when the object has an owner (0x148) and other's component (0x10)
// has that owner at 0x80: the component takes the object at 0xBC and, as flag 0x1000 of its 0x34, the top bit of the
// object's 0xC70; then 006AF9F4 (component).
// D3ALSO 006AF9F4
#include "cpu/decomp.h"

template <class M> void d3_AttachIfOwned(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(s + 0x148);
    if (!a) return;
    const uint32_t c = M::r32((uint32_t)ctx->gpr[4] + 0x10);
    if (M::r32(c + 0x80) != a) return;
    M::w32(c + 0xBC, s);
    M::w32(c + 0x34, (M::r32(c + 0x34) & ~0x1000u) | (M::r32(s + 0xC70) >> 31) << 12);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = c;
    ctx->gpr[4] = c;
    D3_CALL(M, ctx, 006AF9F4);
    ctx->gpr[1] = sp;
}
template void d3_AttachIfOwned<MemDirect>(ppu_context*);
template void d3_AttachIfOwned<MemOverlay>(ppu_context*);
