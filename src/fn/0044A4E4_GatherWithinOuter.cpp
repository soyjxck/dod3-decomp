// D3FN 0044A4E4 GatherWithinOuter ret=none unused=r3 depth=2
// (owner, outer, &array) (4 callers): each object of the owner's list (0x40, count 0x44) added to the word array (data
// 0, count 4, max 8; TArray growth through 00010390 and APP_REALLOC) when no outer is given or the outer is on the
// object's outer chain (0x34, then each one's 0x40).
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_GatherWithinOuter(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], outer = (uint32_t)ctx->gpr[4], a = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(s + 0x44); i++) {
        const uint32_t o = M::r32(M::r32(s + 0x40) + i * 4u);
        if (outer) {
            uint32_t p = M::r32(o + 0x34);
            while (p && p != outer) p = M::r32(p + 0x40);
            if (!p) continue;
        }
        const uint32_t k = M::r32(a + 4), max = M::r32(a + 8);
        M::w32(a + 4, k + 1);
        if ((int32_t)(k + 1) > (int32_t)max) {
            ctx->gpr[1] = sp - 0xB0;
            ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(k + 1);
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
            ctx->gpr[5] = 4;
            D3_CALL(M, ctx, 00010390);
            const uint32_t nm = (uint32_t)ctx->gpr[3], d = M::r32(a);
            M::w32(a + 8, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm << 2;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(a, (uint32_t)ctx->gpr[3]);
            }
            ctx->gpr[1] = sp;
        }
        const uint32_t at = M::r32(a) + (k << 2);
        if (at) M::w32(at, o);
    }
}
template void d3_GatherWithinOuter<MemDirect>(ppu_context*);
template void d3_GatherWithinOuter<MemOverlay>(ppu_context*);
