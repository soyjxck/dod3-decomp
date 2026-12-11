// D3FN 008B08F4 RenderBufferPoolTrim ret=none unused=r3 depth=2
// (20 callers, render thread): unless 01A2A158 is set: the current buffer (01A54CBC) with slots in use (0xFA0) and not
// yet fenced (0xFA8) is fenced (0xFA8 = 1, 00E210C4 (the GCM context, its label 0xFAC, 0), fence 0xFA4 = the device's
// (0199E594) 0x4C + 1); the pool's buffers (01A54CB0, count 0x4, max 0x8) from the 7th on that are neither fenced nor
// in use are given back (slot 1 of the device's 0x2C) and removed (memmove's bytes; TArray shrinking: 00010390,
// APP_REALLOC); then 01A54CC0 = 0 and the current buffer = the pool's first.
// D3ALSO 00E210C4 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_RenderBufferPoolTrim(ppu_context* ctx)
{
    if (M::r32(0x01A2A158)) return;
    const uint32_t pool = 0x01A54CB0;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const uint32_t cur = M::r32(pool + 0xC);
    if (M::r32(cur + 0xFA0) && !M::r32(cur + 0xFA8)) {
        M::w32(cur + 0xFA8, 1);
        ctx->gpr[3] = M::r32(0x01AC3E38);
        ctx->gpr[4] = M::r32(cur + 0xFAC);
        ctx->gpr[5] = 0;
        ctx->gpr[6] = M::r32(cur + 0xFA0);   // as the original leaves r6 and r7 (00E210C4 keeps r6)
        ctx->gpr[7] = M::r32(cur + 0xFAC);
        D3_CALL(M, ctx, 00E210C4);
        M::w32(cur + 0xFA4, M::r32(M::r32(0x0199E594) + 0x4C) + 1);
    }
    for (int32_t i = 6; i < (int32_t)M::r32(pool + 4); i++) {
        const uint32_t b = M::r32(M::r32(pool) + (uint32_t)i * 4u);
        if (M::r32(b + 0xFA8) || M::r32(b + 0xFA0)) continue;
        const uint32_t alloc = M::r32(M::r32(0x0199E594) + 0x2C), code = M::r32(M::r32(M::r32(alloc) + 4));
        ctx->gpr[3] = alloc;
        ctx->gpr[4] = b;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        const uint32_t n = M::r32(pool + 4), rest = n - (uint32_t)i - 1;
        if (rest) M::move(M::r32(pool) + (uint32_t)i * 4u, M::r32(pool) + (uint32_t)i * 4u + 4, rest << 2);
        const uint32_t nc = M::r32(pool + 4) - 1, max = M::r32(pool + 8);
        M::w32(pool + 4, nc);
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)nc;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        const uint32_t nm = (uint32_t)ctx->gpr[3];
        if (nm != M::r32(pool + 8)) {
            const uint32_t d = M::r32(pool);
            M::w32(pool + 8, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm << 2;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(pool, (uint32_t)ctx->gpr[3]);
            }
        }
        i--;
    }
    ctx->gpr[1] = sp;
    M::w32(pool + 0x10, 0);
    M::w32(pool + 0xC, M::r32(M::r32(pool)));
}
template void d3_RenderBufferPoolTrim<MemDirect>(ppu_context*);
template void d3_RenderBufferPoolTrim<MemOverlay>(ppu_context*);
