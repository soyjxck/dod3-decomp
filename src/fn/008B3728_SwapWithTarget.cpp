// D3FN 008B3728 SwapWithTarget ret=none state=wip
// (object) (3 callers): with a target (0x38): the target's 0xC and 0x34 take the object's 0xC, and the object's 0xC
// and 0x34 swap (0xC read again after the target's store, as in the original).
#include "cpu/decomp.h"

template <class M> void d3_SwapWithTarget(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t o = M::r32(s + 0x38);
    if (!o) return;
    const uint32_t a = M::r32(s + 0xC), b = M::r32(s + 0x34);
    M::w32(o + 0xC, a);
    M::w32(o + 0x34, a);
    const uint32_t t = M::r32(s + 0xC);
    M::w32(s + 0xC, b);
    M::w32(s + 0x34, t);
}
template void d3_SwapWithTarget<MemDirect>(ppu_context*);
template void d3_SwapWithTarget<MemOverlay>(ppu_context*);
