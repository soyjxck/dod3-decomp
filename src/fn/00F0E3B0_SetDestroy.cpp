// D3FN 00F0E3B0 SetDestroy ret=none depth=2 state=wip
// TSet's destructor (set) (131 callers), d3/tset.h: the hash freed; the original then walks every allocated element
// with the set-bit iterator to destroy it, but the destructor is empty and the walk stores nothing outside its own
// frame, so it is left out; then the rest destroyed.
// D3ALSO 00010230 0001028C
#include "d3/tset.h"

template <class M> void d3_SetDestroy(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    tset::free_hash<M>(ctx, s, 0x90);
    tset::destroy_rest<M>(ctx, s, 0x90);
}
template void d3_SetDestroy<MemDirect>(ppu_context*);
template void d3_SetDestroy<MemOverlay>(ppu_context*);
