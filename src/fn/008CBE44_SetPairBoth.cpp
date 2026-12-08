// D3FN 008CBE44 SetPairBoth ret=none state=wip
// (object, pair a, pair b) (1 caller; the pairs come packed in 64-bit registers): with a target (0x38), the object's
// 0xC and 0x34 take a's two words, and the target's 0xC and 0x34 both take b's first word.
#include "cpu/decomp.h"

template <class M> void d3_SetPairBoth(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t a = ctx->gpr[4], b = ctx->gpr[5];
    const uint32_t o = M::r32(s + 0x38);
    if (!o) return;
    M::w32(s + 0xC, (uint32_t)(a >> 32));
    M::w32(s + 0x34, (uint32_t)a);
    M::w32(o + 0xC, (uint32_t)(b >> 32));
    M::w32(o + 0x34, (uint32_t)(b >> 32));
}
template void d3_SetPairBoth<MemDirect>(ppu_context*);
template void d3_SetPairBoth<MemOverlay>(ppu_context*);
