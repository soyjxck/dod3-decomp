// D3FN 00958F90 PawnAttackRange834 ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x834 (pawn) (21 classes): 0093003C (pawn)'s 0x38 times the 104-byte entry 0x4 of 0x460 ->
// 0x3A8 -> 0xF8 at slot 0x888's index, times slots 0x854 and 0x840 (fmuls, in the original's order); the pawn's
// 0x106C instead when that less the constant at 0008B6F0 is not below 0 (fsel).
// D3ALSO 0093003C
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnAttackRange834(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    D3_CALL(M, ctx, 0093003C);
    const double a = (double)d3_rf<M>((uint32_t)ctx->gpr[3] + 0x38);
    const uint32_t tab = M::r32(M::r32(p + 0x460) + 0x3A8);
    uint32_t code = M::r32(M::r32(M::r32(p) + 0x888));
    ctx->gpr[3] = p;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    const double e = (double)d3_rf<M>(M::r32(tab + 0xF8) + (uint32_t)ctx->gpr[3] * 104u + 4);
    const uint32_t desc = M::r32(M::r32(p) + 0x854);
    ctx->gpr[3] = p;
    ctx->gpr[4] = desc;
    d3_icall<M>(ctx, M::r32(desc));
    const double s1 = ctx->fpr[1];
    code = M::r32(M::r32(M::r32(p) + 0x840));
    ctx->gpr[3] = p;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);   // its r3 is handed back as it is
    ctx->gpr[1] = sp;
    const double v = muls(muls(muls(a, e), s1), ctx->fpr[1]);
    const double lim = (double)d3_rf<M>(p + 0x106C);
    ctx->fpr[1] = lim - (double)d3_rf<M>(0x0008B6F0) >= 0.0 ? lim : v;
}
template void d3_PawnAttackRange834<MemDirect>(ppu_context*);
template void d3_PawnAttackRange834<MemOverlay>(ppu_context*);
