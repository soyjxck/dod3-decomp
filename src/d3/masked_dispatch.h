/*
 * A loop the renderer's batching inlines in several places: (list, arg, mask bits); for each index of the list (0,
 * count 4) its record (0xC + index * record size); for each of the record's pairs (0, count 0x10; { word, mask }) whose
 * word of the bits (0x10, or inline at 0) shares a bit with the mask, a call (list, arg, the record's 0xC + j * item
 * size (24 unless given), record, a frame word cleared per record) in the caller's frame. Returns 1 when anything was
 * called, else 0.
 */
#pragma once
#include "cpu/decomp.h"

namespace masked_dispatch {
template <class M, class F>
inline uint32_t run(ppu_context* ctx, uint32_t rec_size, uint32_t frame, F&& call, uint32_t item_size = 24)
{
    const uint32_t l = (uint32_t)ctx->gpr[3], arg = (uint32_t)ctx->gpr[4], bits = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - frame);
    uint32_t any = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(l + 4); i++) {
        const uint32_t rec = M::r32(l + 0xC) + M::r32(M::r32(l) + (uint32_t)i * 4u) * rec_size;
        M::w32(fr + 0x70, 0);
        uint32_t pr = M::r32(rec);
        const int32_t n = (int32_t)M::r32(rec + 0x10);
        for (int32_t j = 0; j < n; j++, pr += 8) {
            const uint32_t b = M::r32(bits + 0x10);
            if (!(M::r32((b ? b : bits) + (M::r32(pr) << 2)) & M::r32(pr + 4))) continue;
            ctx->gpr[1] = fr;
            ctx->gpr[3] = l;
            ctx->gpr[4] = arg;
            ctx->gpr[5] = M::r32(rec + 0xC) + (uint32_t)j * item_size;
            ctx->gpr[6] = rec;
            ctx->gpr[7] = fr + 0x70;
            call(ctx);
            ctx->gpr[1] = sp;
            any = 1;
        }
    }
    return any;
}
}  // namespace masked_dispatch
