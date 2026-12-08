// D3FN 004182A0 AnyVolumeAtPoint ret=r3 depth=2 state=wip
// (world, point) (1 caller): 1 when a volume of the world's second list (0x388, count 0x38C; empty entries skipped)
// holds the point, asked through 004E1F54 as in 004181B0, else 0.
// D3ALSO 004E1F54
#include "cpu/decomp.h"

template <class M> void d3_AnyVolumeAtPoint(ppu_context* ctx)
{
    const uint32_t w = (uint32_t)ctx->gpr[3], pt = (uint32_t)ctx->gpr[4];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xA0);
    const uint32_t zero = M::r32(0x0008B6F0);
    for (int32_t i = 0; i < (int32_t)M::r32(w + 0x38C); i++) {
        const uint32_t v = M::r32(M::r32(w + 0x388) + (uint32_t)i * 4u);
        if (!v) continue;
        M::w32(sp + 0x38, M::r32(pt));
        M::w32(sp + 0x40, M::r32(pt + 8));
        M::w32(sp + 0x48, zero);
        M::w32(sp + 0x50, zero);
        M::w32(sp + 0x4C, zero);
        M::w32(sp + 0x3C, M::r32(pt + 4));
        ctx->fpr[1] = (double)d3_rf<M>(pt + 4);
        ctx->fpr[2] = (double)d3_rf<M>(pt + 8);
        ctx->gpr[1] = sp;
        ctx->gpr[3] = v;
        ctx->gpr[4] = M::r64(sp + 0x38);
        ctx->gpr[5] = M::r64(sp + 0x40);
        ctx->gpr[6] = M::r64(sp + 0x48);
        ctx->gpr[7] = M::r64(sp + 0x50);
        D3_CALL(M, ctx, 004E1F54);
        ctx->gpr[1] = entry;
        if ((int32_t)ctx->gpr[3]) {
            ctx->gpr[3] = 1;
            return;
        }
    }
    ctx->gpr[3] = 0;
}
template void d3_AnyVolumeAtPoint<MemDirect>(ppu_context*);
template void d3_AnyVolumeAtPoint<MemOverlay>(ppu_context*);
