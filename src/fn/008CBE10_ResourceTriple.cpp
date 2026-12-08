// D3FN 008CBE10 ResourceTriple ret=none state=wip
// (out, object): { the object's words at 0xC and 0x34, its resource's (0x38) word at 0xC }, or zeros without a resource.
#include "cpu/decomp.h"

template <class M> void d3_ResourceTriple(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const uint32_t r = M::r32(o + 0x38);
    const uint32_t a = r ? M::r32(o + 0xC) : 0, b = r ? M::r32(o + 0x34) : 0, c = r ? M::r32(r + 0xC) : 0;
    M::w32(out, a);
    M::w32(out + 4, b);
    M::w32(out + 8, c);
}
template void d3_ResourceTriple<MemDirect>(ppu_context*);
template void d3_ResourceTriple<MemOverlay>(ppu_context*);
