// D3FN 00187298 SortKeyOrDepth ret=r3 state=wip
// (slot 0xEC of vtable 0163A2A8): the word at 0x9C (sign-extended) when 0xA0 is set, else the byte at 0x3CC of 0xA8.
#include "cpu/decomp.h"

template <class M> void d3_SortKeyOrDepth(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0xA0)) ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)M::r32(s + 0x9C);
    else ctx->gpr[3] = M::r8(M::r32(s + 0xA8) + 0x3CC);
}
template void d3_SortKeyOrDepth<MemDirect>(ppu_context*);
template void d3_SortKeyOrDepth<MemOverlay>(ppu_context*);
