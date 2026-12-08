// D3FN 010BF4E0 AttachIfOwned ret=none state=wip
// (slot 0x30 of vtable 016771FC) (object, other): when the object has an owner (0x148) and other's component (0x10)
// has that owner at 0x80: the component takes the object at 0xBC and, as flag 0x1000 of its 0x34, the top bit of the
// object's 0xC70; then 006AF9F4 (component), inlined: flag 0x2000 of 0x34 set. (Dropped once as slower on arm64,
// 72 to 88 ns, the time being the call through the dispatcher; back with the call inlined.)
#include "cpu/decomp.h"

template <class M> void d3_AttachIfOwned(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t a = M::r32(s + 0x148);
    if (!a) return;
    const uint32_t c = M::r32((uint32_t)ctx->gpr[4] + 0x10);
    if (M::r32(c + 0x80) != a) return;
    M::w32(c + 0xBC, s);
    const uint32_t f = (M::r32(c + 0x34) & ~0x1000u) | (M::r32(s + 0xC70) >> 31) << 12 | 0x2000;
    M::w32(c + 0x34, f);
    ctx->gpr[3] = c;
    ctx->gpr[4] = f;
}
template void d3_AttachIfOwned<MemDirect>(ppu_context*);
template void d3_AttachIfOwned<MemOverlay>(ppu_context*);
