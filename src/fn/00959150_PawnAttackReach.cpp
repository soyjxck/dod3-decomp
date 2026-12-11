// D3FN 00959150 PawnAttackReach ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x83C (pawn) (21 classes): the larger of 0093003C (pawn)'s 0x34 and the form entry's 0x8
// (009370CC (pawn, form's 0x11C); the larger asked again), times the 104-byte entry 0x4 of 0x460 -> 0x3A8 -> 0xF8 at
// slot 0x888's index, times slots 0x854 and 0x840 (fmuls, in the original's order).
// D3ALSO 0093003C 009370CC
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnAttackReach(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto base = [&] {
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 0093003C);
        return (double)d3_rf<M>((uint32_t)ctx->gpr[3] + 0x34);
    };
    const auto form = [&] {
        ctx->gpr[3] = p;
        ctx->gpr[4] = M::r8(M::r32(p + 0x5EC) + 0x11C);
        D3_CALL(M, ctx, 009370CC);
        return (double)d3_rf<M>((uint32_t)ctx->gpr[3] + 8);
    };
    const double a = base(), b = form();
    const double big = (a < b || a == b) ? form() : base();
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
    ctx->fpr[1] = muls(muls(muls(big, e), s1), ctx->fpr[1]);
}
template void d3_PawnAttackReach<MemDirect>(ppu_context*);
template void d3_PawnAttackReach<MemOverlay>(ppu_context*);
