/*
 * FMemStack::PushBytes on a memory stack (the game thread's GMainThreadMemStack: Top at 019AD5E4, End at 019AD5E8),
 * as the original inlines it: Top rounded up to the alignment (8 unless given), and when the bytes do not fit,
 * AllocateNewChunk (0013D9C0) called with (the stack, bytes + alignment) in the caller's frame and the rounding done
 * again on the new Top. Returns the block.
 */
#pragma once
#include "cpu/decomp.h"

namespace memstack {
enum : uint32_t { kStack = 0x019AD5E4, kTop = 0x019AD5E4, kEnd = 0x019AD5E8 };

// Push `bytes` on the memory stack whose FMemStack object is at `stack` (Top at 0, End at 4). `frame`: the caller's
// frame size, by which r1 is lowered around the call. `align`: a power of two.
template <class M> inline uint32_t push_on(ppu_context* ctx, uint32_t stack, uint32_t bytes, uint32_t frame, uint32_t align = 8)
{
    uint32_t at = (M::r32(stack) + align - 1) & ~(align - 1);
    if (at + bytes > M::r32(stack + 4)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - frame;
        ctx->gpr[3] = stack;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(bytes + align);
        D3_CALL(M, ctx, 0013D9C0);
        ctx->gpr[1] = sp;
        at = (M::r32(stack) + align - 1) & ~(align - 1);
    }
    M::w32(stack, at + bytes);
    return at;
}
// The game thread's stack.
template <class M> inline uint32_t push(ppu_context* ctx, uint32_t bytes, uint32_t frame, uint32_t align = 8)
{
    return push_on<M>(ctx, kStack, bytes, frame, align);
}
}  // namespace memstack
