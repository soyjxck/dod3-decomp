// D3FN 00419084 ExecHasSecondaryScreen ret=r3 depth=2
// UGameEngine::execHasSecondaryScreenActive (-, stack, result): P_FINISH; *result = 1 when GEngine (01999164) casts
// to UGameEngine (the class at 019994BC, filled on first use by 00261AA8 ('Engine') and 002618F8; d3/cast.h) and its
// 0x75C is above 0, else 0. r3 as the original leaves it: the stack's 0x18 plus one (a 64-bit add) without GEngine,
// GEngine's 0x75C when the cast holds, else the class.
// D3ALSO 00261AA8 002618F8
#include "d3/cast.h"

template <class M> void d3_ExecHasSecondaryScreen(ppu_context* ctx)
{
    const uint32_t st = (uint32_t)ctx->gpr[4], res = (uint32_t)ctx->gpr[5];
    const uint64_t n = (uint64_t)M::r32(st + 0x18) + 1;
    M::w32(st + 0x18, (uint32_t)n);
    ctx->gpr[3] = n;
    const uint32_t g = M::r32(0x01999164);
    uint32_t r = 0;
    if (g) {
        uint32_t cls = M::r32(0x019994BC);
        if (!cls) {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0x90;
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 00261AA8);
            M::w32(0x019994BC, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 002618F8);
            ctx->gpr[1] = sp;
            cls = M::r32(0x019994BC);
        }
        if (d3cast::to<M>(g, cls)) {
            const uint32_t v = M::r32(g + 0x75C);
            ctx->gpr[3] = v;
            if ((int32_t)v > 0) r = 1;
        } else {
            ctx->gpr[3] = cls;
        }
    }
    M::w32(res, r);
}
template void d3_ExecHasSecondaryScreen<MemDirect>(ppu_context*);
template void d3_ExecHasSecondaryScreen<MemOverlay>(ppu_context*);
