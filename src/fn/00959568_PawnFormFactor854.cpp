// D3FN 00959568 PawnFormFactor854 ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x854 (pawn) (21 classes): 1 (the constant at 0008C3F0) unless in forms 1, 2, 3 or 6 (byte
// 0x5E0); then, unless the owner's (0x460 -> 0x43C) 0x3C slot 0x3DC answers, its 0x9C for the form's (0x5EC) kind
// 0x114 in 55..143 or 274..282, else its 0xA0.
#include "cpu/decomp.h"

template <class M> void d3_PawnFormFactor854(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    double v = (double)d3_rf<M>(0x0008C3F0);
    const uint32_t b = M::r8(p + 0x5E0);
    if (b == 1 || b == 2 || b == 3 || b == 6) {
        const int32_t k = (int32_t)M::r32(M::r32(p + 0x5EC) + 0x114);
        const bool a = (k >= 55 && k <= 143) || (k >= 274 && k <= 282);
        const uint32_t o = M::r32(M::r32(p + 0x460) + 0x43C);
        const uint32_t t = M::r32(o + 0x3C), code = M::r32(M::r32(M::r32(t) + 0x3DC));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = t;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);   // its r3 is handed back as it is (the pawn when not called)
        ctx->gpr[1] = sp;
        if (!(uint32_t)ctx->gpr[3]) v = (double)d3_rf<M>(o + (a ? 0x9C : 0xA0));
    }
    ctx->fpr[1] = v;
}
template void d3_PawnFormFactor854<MemDirect>(ppu_context*);
template void d3_PawnFormFactor854<MemOverlay>(ppu_context*);
