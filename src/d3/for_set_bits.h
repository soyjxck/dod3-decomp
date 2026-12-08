/*
 * A loop the game has twice (012A3D78, 0103F8FC): for each index in a's list (words at 0, count at 4 read each time),
 * its group in a's table at 0xC (`group` bytes each): a word in the caller's frame at 0x70 is set to 0, then for each
 * of the group's entries (count at 0x10; 8-byte { bit index, bit mask } pairs at 0, the entries themselves `entry`
 * bytes each at 0xC) whose bit is set in the mask's words (0x10, or inline at the mask itself), `call` is made with
 * (a, b, the entry, the group, &word). Returns 1 when a call was made, else 0.
 */
#pragma once
#include "cpu/decomp.h"

namespace for_set_bits {
template <class M, class Call> inline uint64_t run(ppu_context* ctx, uint32_t a, uint32_t b, uint32_t mask, uint32_t group,
                                                  uint32_t entry_size, uint32_t frame, Call call)
{
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - frame);
    uint64_t ret = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(a + 4); i++) {
        const uint32_t g = M::r32(a + 0xC) + M::r32(M::r32(a) + (uint32_t)i * 4u) * group;
        M::w32(sp + 0x70, 0);
        uint32_t pair = M::r32(g);
        const int32_t n = (int32_t)M::r32(g + 0x10);
        for (int32_t j = 0; j < n; j++, pair += 8) {
            uint32_t bits = M::r32(mask + 0x10);
            if (!bits) bits = mask;
            if (!(M::r32(bits + (M::r32(pair) << 2)) & M::r32(pair + 4))) continue;
            ctx->gpr[1] = sp;
            ctx->gpr[3] = a;
            ctx->gpr[4] = b;
            ctx->gpr[5] = M::r32(g + 0xC) + (uint32_t)j * entry_size;
            ctx->gpr[6] = g;
            ctx->gpr[7] = (uint64_t)sp + 0x70;
            call(ctx);
            ctx->gpr[1] = entry;
            ret = 1;
        }
    }
    return ret;
}
}  // namespace for_set_bits
