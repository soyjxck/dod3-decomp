// D3FN 0060677C ForEachElementCall ret=none depth=2 state=wip
// (proxy) (5 callers): for each element of its mesh (4: 12-byte entries at 0x14, count 0xD4, read again each time)
// 008B593C is called with (index, the element's material's 0x14, its 0x18, 0, its 0x1C, the mesh's 0x1BC and 0x1C0).
// D3ALSO 008B593C
#include "cpu/decomp.h"

template <class M> void d3_ForEachElementCall(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 4);
    const uint64_t sp = ctx->gpr[1];
    for (uint32_t i = 0; i < M::r32(o + 0xD4); i++) {
        const uint32_t e = o + i * 12u, mat = M::r32(e + 0x14);
        ctx->gpr[8] = M::r32(o + 0x1BC);
        ctx->gpr[9] = M::r32(o + 0x1C0);
        ctx->gpr[6] = 0;
        ctx->gpr[3] = i;
        ctx->gpr[10] = mat;
        ctx->gpr[5] = M::r32(e + 0x18);
        ctx->gpr[7] = M::r32(e + 0x1C);
        ctx->gpr[4] = M::r32(mat + 0x14);
        ctx->gpr[1] = sp - 0x80;
        D3_CALL(M, ctx, 008B593C);
        ctx->gpr[1] = sp;
    }
}
template void d3_ForEachElementCall<MemDirect>(ppu_context*);
template void d3_ForEachElementCall<MemOverlay>(ppu_context*);
