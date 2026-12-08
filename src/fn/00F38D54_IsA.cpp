// D3FN 00F38D54 IsA ret=r3 state=wip
// UObject::IsA (object, class) (5 callers): 1 when the class is 0, or the object's class (0x34) or one of its supers
// (0x40) is it; else 0.
#include "cpu/decomp.h"

template <class M> void d3_IsA(ppu_context* ctx)
{
    const uint32_t cls = (uint32_t)ctx->gpr[4];
    if (!cls) {
        ctx->gpr[3] = 1;
        return;
    }
    for (uint32_t c = M::r32((uint32_t)ctx->gpr[3] + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) {
            ctx->gpr[3] = 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_IsA<MemDirect>(ppu_context*);
template void d3_IsA<MemOverlay>(ppu_context*);
