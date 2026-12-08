// D3FN 008B6CB8 FenceReleaseSlots ret=r3 depth=2 state=wip
// (query, &out, wait) (3 callers, render thread): without a buffer (8) *out = 0x10 and 1. Else the buffer's fence
// (0xFA4) is still ahead of the last seen label (01A2A150, 64 bits) when it is above it, or below it by more than 2^30
// (wrapped); then the GPU's label (0199E594 -> 0x50 -> 0) is read and kept there, and if the fence is still ahead: with
// wait, 008B0BB0 (device, fence) waits for it; without, 0 is returned. Then the buffer's slots (0xC80, count 0xFA0) are
// let go (each slot's 8 and 0xC cleared, its 0x10 = the buffer's word at 8 + 16 i), 0xFA0 and 0xFA8 cleared, *out =
// 0x10, 1. The GPU's label moves on its own: a check may see the lifted copy and this body read different labels.
// D3ALSO 008B0BB0
#include "cpu/decomp.h"

template <class M> void d3_FenceReleaseSlots(ppu_context* ctx)
{
    const uint32_t q = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const bool wait = (int32_t)ctx->gpr[5] != 0;
    const uint32_t b = M::r32(q + 8);
    if (!b) {
        M::w32(out, M::r32(q + 0x10));
        ctx->gpr[3] = 1;
        return;
    }
    const auto ahead = [](int64_t x, int64_t y) {
        const int64_t d = x - y;
        const bool wrapped = (d < 0 ? -d : d) > 0x40000000;
        return x > y || (wrapped && x < y);
    };
    const int64_t fence = (int64_t)(uint64_t)M::r32(b + 0xFA4);
    const uint32_t dev = M::r32(0x0199E594);
    if (ahead(fence, (int64_t)M::r64(0x01A2A150))) {
        const uint64_t cur = M::r32(M::r32(dev + 0x50));
        M::w64(0x01A2A150, cur);
        if (ahead(fence, (int64_t)cur)) {
            if (!wait) {
                ctx->gpr[3] = 0;
                return;
            }
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0x90;
            ctx->gpr[3] = dev;
            ctx->gpr[4] = M::r32(b + 0xFA4);
            D3_CALL(M, ctx, 008B0BB0);
            ctx->gpr[1] = sp;
        }
    }
    for (uint32_t i = 0; i < M::r32(b + 0xFA0); i++) {
        const uint32_t s = M::r32(b + 0xC80 + i * 4u);
        if (!s) continue;
        M::w32(s + 8, 0);
        M::w32(s + 0xC, 0);
        M::w32(s + 0x10, M::r32(b + 8 + i * 16u));
        M::w32(b + 0xC80 + i * 4u, 0);
    }
    M::w32(b + 0xFA0, 0);
    M::w32(b + 0xFA8, 0);
    M::w32(out, M::r32(q + 0x10));
    ctx->gpr[3] = 1;
}
template void d3_FenceReleaseSlots<MemDirect>(ppu_context*);
template void d3_FenceReleaseSlots<MemOverlay>(ppu_context*);
