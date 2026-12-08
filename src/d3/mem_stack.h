/*
 * FMemStack::PushBytes on the game thread's memory stack (GMainThreadMemStack: Top at 019AD5E4, End at 019AD5E8),
 * as the original inlines it: Top rounded up to 8, and when the bytes do not fit, AllocateNewChunk (0013D9C0) called
 * with (the stack, bytes + 8) in the caller's frame and the rounding done again on the new Top. Returns the block.
 */
#pragma once
#include "cpu/decomp.h"

namespace memstack {
enum : uint32_t { kStack = 0x019AD5E4, kTop = 0x019AD5E4, kEnd = 0x019AD5E8 };

// `frame`: the caller's frame size, by which r1 is lowered around the call.
template <class M> inline uint32_t push(ppu_context* ctx, uint32_t bytes, uint32_t frame)
{
    uint32_t at = (M::r32(kTop) + 7) & ~7u;
    if (at + bytes > M::r32(kEnd)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - frame;
        ctx->gpr[3] = kStack;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(bytes + 8);
        D3_CALL(M, ctx, 0013D9C0);
        ctx->gpr[1] = sp;
        at = (M::r32(kTop) + 7) & ~7u;
    }
    M::w32(kTop, at + bytes);
    return at;
}
}  // namespace memstack
