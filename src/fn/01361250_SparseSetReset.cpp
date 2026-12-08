// D3FN 01361250 SparseSetReset ret=none state=wip
// (set) (1 caller): a reset that frees nothing: 0x38 cleared; the original then walks the allocated elements with the
// set-bit iterator to destroy them, but the destructor is empty and the walk only reads (and writes its own frame), so
// it is left out; then the free list (0x28, 0x2C), the bit count (0x20), the bit max (0x24, when set) and the
// element count and max (4, 8) cleared.
#include "cpu/decomp.h"

template <class M> void d3_SparseSetReset(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    M::w32(s + 0x38, 0);
    M::w32(s + 0x28, 0);
    const uint32_t bmax = M::r32(s + 0x24);
    M::w32(s + 0x2C, 0);
    M::w32(s + 0x20, 0);
    if (bmax) M::w32(s + 0x24, 0);
    M::w32(s + 8, 0);
    M::w32(s + 4, 0);
}
template void d3_SparseSetReset<MemDirect>(ppu_context*);
template void d3_SparseSetReset<MemOverlay>(ppu_context*);
