// D3FN 00766BD4 DrawWithShaderRef ret=none depth=2 state=wip
// (a, object, b) (2 callers, render thread): 00606528 (object, &ref, &word) fills a ref-counted pointer and a word in
// the frame at 0x70/0x74 (the word replaced by b when given); then 008B88DC (a, the pointer, &word, the object's 0x18
// -> 0x2C, its 0x20's 0x30 or 0, 0) and the pointer released (its count at 4; slot 1 at 0). The original's calls of the
// empty 00018EF0 are left out.
// D3ALSO 00606528 008B88DC
#include "cpu/decomp.h"

template <class M> void d3_DrawWithShaderRef(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4], b = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xE0);
    ctx->gpr[1] = fr;
    M::w32(fr + 0x70, 0);
    ctx->gpr[3] = o;
    ctx->gpr[4] = fr + 0x70;
    ctx->gpr[5] = fr + 0x74;
    ctx->gpr[6] = 0;
    D3_CALL(M, ctx, 00606528);
    const uint32_t ref = M::r32(fr + 0x70), s18 = M::r32(o + 0x18);
    if (b) M::w32(fr + 0x74, b);
    const uint32_t s20 = M::r32(o + 0x20);
    ctx->gpr[3] = a;
    ctx->gpr[4] = ref;
    ctx->gpr[5] = fr + 0x74;
    ctx->gpr[6] = M::r32(s18 + 0x2C);
    ctx->gpr[7] = s20 ? M::r32(s20 + 0x30) : 0;
    ctx->gpr[8] = 0;
    D3_CALL(M, ctx, 008B88DC);
    const uint32_t p = M::r32(fr + 0x70);
    if (p) {
        const uint32_t n = M::r32(p + 4) - 1;
        M::w32(p + 4, n);
        if (!n) {
            const uint32_t code = M::r32(M::r32(M::r32(p) + 4));
            ctx->gpr[3] = p;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_DrawWithShaderRef<MemDirect>(ppu_context*);
template void d3_DrawWithShaderRef<MemOverlay>(ppu_context*);
