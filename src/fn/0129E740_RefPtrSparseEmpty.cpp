// D3FN 0129E740 RefPtrSparseEmpty ret=none depth=2 state=wip
// TSparseArray::Empty (array, expected) (9 callers) for 24-byte elements holding a ref-counted pointer at 0xC: each
// allocated element (d3/tset.h's set-bit walk) releases it (count at 4 down by one; at 0 the object's slot 0x4), then
// the array is emptied as tset::sparse_empty does, in this function's 0xC0 frame.
// D3ALSO 0001028C 00EA3AD8
#include "d3/tset.h"

template <class M> void d3_RefPtrSparseEmpty(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], expected = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    tset::for_each_allocated<M>(s, [&](int32_t i) {
        const uint32_t p = M::r32(M::r32(s) + (uint32_t)i * 24u + 0xC);
        if (!p) return;
        const uint32_t n = M::r32(p + 4) - 1;
        M::w32(p + 4, n);
        if (n) return;
        const uint32_t code = M::r32(M::r32(M::r32(p) + 4));
        ctx->gpr[1] = sp - 0xC0;
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
    });
    tset::sparse_empty<M>(ctx, s, expected, 24, 0xC0);
}
template void d3_RefPtrSparseEmpty<MemDirect>(ppu_context*);
template void d3_RefPtrSparseEmpty<MemOverlay>(ppu_context*);
