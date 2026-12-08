/*
 * A static object the game makes on first use, as the original inlines it: with its flag (the object's 0x18) clear,
 * words 8, 0xC and 0x14 cleared, the top bit of 0x10 cleared, its vtable set, and 002684C4 called on it (with r4 / r5
 * as the original leaves them: halves of the addresses it used) in the caller's frame; then the flag set.
 */
#pragma once
#include "cpu/decomp.h"

namespace static_object {
template <class M> inline void make(ppu_context* ctx, uint32_t o, uint32_t vt, uint32_t r4, uint32_t r5, uint32_t frame)
{
    if (M::r8(o + 0x18)) return;
    const uint32_t w = M::r32(o + 0x10) & 0x7FFFFFFFu;
    M::w32(o + 8, 0);
    M::w32(o + 0xC, 0);
    M::w32(o + 0x14, 0);
    M::w32(o + 0x10, w);
    M::w32(o, vt);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - frame;
    ctx->gpr[3] = o;
    ctx->gpr[4] = r4;
    ctx->gpr[5] = r5;
    ctx->gpr[6] = vt;
    ctx->gpr[7] = w;
    D3_CALL(M, ctx, 002684C4);
    ctx->gpr[1] = sp;
    M::w8(o + 0x18, 1);
}
}  // namespace static_object
