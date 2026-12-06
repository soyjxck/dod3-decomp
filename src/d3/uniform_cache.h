/* All values of a material for this frame (00182F74), whatever the sizes of the cache's arrays. */
#pragma once
#include "d3/uniform_expr.h"

namespace uniform_cache {
/* An array (pointer, number, room) gets room for exactly n elements, and n elements. */
template <class M> void size_array(ppu_context* ctx, uint32_t array, uint32_t n, uint32_t bytes, uint64_t frame)
{
    M::w32(array + 4, 0);
    if (M::r32(array + 8) != n) {
        const uint32_t at = M::r32(array);
        M::w32(array + 8, n);
        if (at | n) {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = frame;
            ctx->gpr[3] = at;
            ctx->gpr[4] = n * bytes;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            ctx->gpr[1] = sp;
            M::w32(array, (uint32_t)ctx->gpr[3]);
        }
    }
    M::w32(array + 4, n);
}

/* 00182F74(cache, set, context, force). `sp`: the r1 it would be called with. False: a senseless number of values, and
 * nothing is done; let the lifted body do it. */
template <class M> inline bool run(ppu_context* ctx, uint32_t cache, uint32_t set, uint64_t context, bool force, uint64_t sp)
{
    if (__builtin_expect(uexpr::update<M>(ctx, cache, set, context, force, sp), 1)) return true;
    /* Working the values out allocates nothing, so the three arrays can be made first. */
    const uint32_t scalars = M::r32(set + 0x10), vectors = M::r32(set + 4), textures = M::r32(set + 0x1C);
    if (scalars > 0xFFFF || vectors > 0xFFFF || textures > 0xFFFF) return false;
    size_array<M>(ctx, cache + 4, (scalars + 3) >> 2, 16, sp - 0x130);
    size_array<M>(ctx, cache + 0x10, vectors, 16, sp - 0x130);
    size_array<M>(ctx, cache + 0x1C, textures, 4, sp - 0x130);
    return uexpr::update<M>(ctx, cache, set, context, true, sp);
}
}  // namespace uniform_cache
