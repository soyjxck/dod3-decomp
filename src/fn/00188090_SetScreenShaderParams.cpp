// D3FN 00188090 SetScreenShaderParams ret=f1 unused=r3 depth=2
// (parameter, shader, values) (83 callers): two pixel shader parameter blocks set through 008B4E20 on the shader's
// 0x2C, at the register in the parameter's halfwords 0 and 4 for the counts (at most 16) in 2 and 6. Nothing when
// both counts are 0. The blocks, built in the frame at 0x70 and 0x80: { v0, k/v1, v2, v4 clamped to [k0, k] },
// { v3 and v5 at most k, k / the screen width and height (the words at 01A248C8 and 01A248CC) }, k and k0 the
// constants at 00089B94 and 00089B90. Before the first, 00018EF0 (shader) unless the top bit of its 0x10 is set.
// f1 is left with v5 at most k (the word at 0x84; 00018EF0 and 008B4E20 hand it back as it went in), or as it came
// when both counts are 0.
// D3ALSO 008B4E20
#include "d3/ppc_fp.h"

template <class M> void d3_SetScreenShaderParams(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], sh = (uint32_t)ctx->gpr[4], v = (uint32_t)ctx->gpr[5];
    if (!M::r16(p + 2) && !M::r16(p + 6)) return;
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xC0);
    const float k = d3_rf<M>(0x00089B94), k0 = d3_rf<M>(0x00089B90);
    const float w = (float)(double)M::r32(0x01A248C8), h = (float)(double)M::r32(0x01A248CC);
    const float v4 = d3_rf<M>(v + 0x10), v3 = d3_rf<M>(v + 0xC), v5 = d3_rf<M>(v + 0x14);
    const float lo = (double)v4 - (double)k >= 0.0 ? k : v4;
    M::w32(sp + 0x70, M::r32(v));
    M::w32(sp + 0x78, M::r32(v + 8));
    d3_wf<M>(sp + 0x7C, (double)v4 - (double)k0 >= 0.0 ? lo : k0);
    d3_wf<M>(sp + 0x74, fp::Ppc::div(k, d3_rf<M>(v + 4)));
    d3_wf<M>(sp + 0x80, fp::sel(fp::Ppc::sub(v3, k), k, v3));
    d3_wf<M>(sp + 0x84, fp::sel(fp::Ppc::sub(v5, k), k, v5));
    d3_wf<M>(sp + 0x88, fp::Ppc::div(k, w));
    d3_wf<M>(sp + 0x8C, fp::Ppc::div(k, h));
    ctx->fpr[1] = fp::sel(fp::Ppc::sub(v5, k), k, v5);   // the original's f1 from here to the end
    ctx->gpr[1] = sp;
    // (the original calls 00018EF0 (shader) here unless the top bit of its 0x10 is set: an empty function)
    const uint32_t target = M::r32(sh + 0x2C);
    for (uint32_t b = 0; b < 2; b++) {
        const uint32_t n = M::r16(p + 2 + 4 * b);
        if (!n) continue;
        ctx->gpr[3] = target;
        ctx->gpr[4] = 0;
        ctx->gpr[5] = M::r16(p + 4 * b);
        ctx->gpr[6] = n < 16 ? n : 16;
        ctx->gpr[7] = (uint64_t)sp + 0x70 + 0x10 * b;
        ctx->gpr[8] = ~0ull;
        D3_CALL(M, ctx, 008B4E20);
    }
    ctx->gpr[1] = entry;
}
template void d3_SetScreenShaderParams<MemDirect>(ppu_context*);
template void d3_SetScreenShaderParams<MemOverlay>(ppu_context*);
