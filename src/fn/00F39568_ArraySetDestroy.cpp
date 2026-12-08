// D3FN 00F39568 ArraySetDestroy ret=none depth=2 state=wip
// The destructor of a TSet whose 28-byte elements hold a TArray at 8 (3 callers), d3/tset.h: the hash freed, each
// allocated element's array emptied (count 0xC, max 0x10) and its data freed, then the rest destroyed.
// D3ALSO 00010230 0001028C
#include "d3/tset.h"

template <class M> void d3_ArraySetDestroy(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    tset::free_hash<M>(ctx, s, 0xC0);
    tset::for_each_allocated<M>(s, [&](int32_t i) {
        const uint32_t e = M::r32(s) + (uint32_t)i * 28u;
        const uint32_t p = M::r32(e + 8);
        M::w32(e + 0x10, 0);
        M::w32(e + 0xC, 0);
        if (p) {
            tset::call<M>(ctx, false, p, 0xC0);
            M::w32(e + 8, 0);
        }
    });
    tset::destroy_rest<M>(ctx, s, 0xC0);
}
template void d3_ArraySetDestroy<MemDirect>(ppu_context*);
template void d3_ArraySetDestroy<MemOverlay>(ppu_context*);
