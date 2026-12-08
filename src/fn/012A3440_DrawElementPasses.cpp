// D3FN 012A3440 DrawElementPasses ret=none depth=2 state=wip
// (-, a, mesh, policy, &ready) (render thread, from 012A365C): once per draw (ready) 01249690 (policy + 0x18, a,
// policy + 0x4C); then for the mesh's element (0x60) with one batch (0xC0 == 1), or for each batch index its 0xF0's
// slot 0x3C (a, element, &list) lists in a frame array at 0x70 (space for 0xC0 made first, APP_REALLOC; freed after,
// 00010230): one pass, two with 0x20000000 of the policy's 0x28, each 01249EA0 (policy + 0x18, a, element's 0x10C,
// element, batch, pass, mesh) then 00604B20 (policy + 0x18, element, batch).
// D3ALSO 01249690 01249EA0 00604B20 0001028C 00010230
#include "cpu/decomp.h"

template <class M> void d3_DrawElementPasses(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[4], mesh = (uint32_t)ctx->gpr[5], pol = (uint32_t)ctx->gpr[6];
    const uint32_t ready = (uint32_t)ctx->gpr[7];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xD0), arr = fr + 0x70;
    ctx->gpr[1] = fr;
    if (!M::r32(ready)) {
        ctx->gpr[3] = pol + 0x18;
        ctx->gpr[4] = a;
        ctx->gpr[5] = pol + 0x4C;
        D3_CALL(M, ctx, 01249690);
        M::w32(ready, 1);
    }
    const auto passes = [&](uint32_t batch) {
        for (uint32_t j = 0; (int32_t)j < ((M::r32(pol + 0x28) >> 29 & 1) ? 2 : 1); j++) {
            const uint32_t el = M::r32(mesh + 0x60);
            ctx->gpr[3] = pol + 0x18;
            ctx->gpr[4] = a;
            ctx->gpr[5] = M::r32(el + 0x10C);
            ctx->gpr[6] = el;
            ctx->gpr[7] = (uint64_t)(int64_t)(int32_t)batch;
            ctx->gpr[8] = j;
            ctx->gpr[9] = mesh;
            D3_CALL(M, ctx, 01249EA0);
            ctx->gpr[3] = pol + 0x18;
            ctx->gpr[4] = M::r32(mesh + 0x60);
            ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)batch;
            D3_CALL(M, ctx, 00604B20);
        }
    };
    uint32_t el = M::r32(mesh + 0x60);
    if (M::r32(el + 0xC0) == 1) passes(0);
    else {
        M::w32(arr, 0);
        M::w32(arr + 4, 0);
        M::w32(arr + 8, 0);
        const uint32_t n = M::r32(el + 0xC0);
        if (n) {
            M::w32(arr + 8, n);
            ctx->gpr[3] = 0;
            ctx->gpr[4] = n << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(arr, (uint32_t)ctx->gpr[3]);
            el = M::r32(mesh + 0x60);
        }
        const uint32_t obj = M::r32(el + 0xF0), code = M::r32(M::r32(M::r32(obj) + 0x3C));
        ctx->gpr[3] = obj;
        ctx->gpr[4] = a;
        ctx->gpr[5] = el;
        ctx->gpr[6] = arr;
        ctx->gpr[7] = code;
        d3_icall<M>(ctx, code);
        for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(arr + 4); i++) passes(M::r32(M::r32(arr) + i * 4u));
        const uint32_t d = M::r32(arr);
        if (d) {
            M::w32(arr + 4, 0);
            M::w32(arr + 8, 0);
            ctx->gpr[3] = d;
            D3_CALL(M, ctx, 00010230);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_DrawElementPasses<MemDirect>(ppu_context*);
template void d3_DrawElementPasses<MemOverlay>(ppu_context*);
