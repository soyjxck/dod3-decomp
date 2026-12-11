// D3FN 009531B0 PawnSubsteps ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x79C (pawn): when its slot 0xA10 allows: 0x574..0x57C cleared; slot 0xCA0 (step, the constant
// at 009531A8) asked twice for the time to cover; its whole steps (fctiwz) each run slots 0x7A0 and 0x7B8 (step),
// counted in 0x12C8 (from 0); the rest (the second answer less fctidz of the first, as float) above the constant at
// 009531AC runs them once more with it; slot 0xDC0 when 0x460 -> 0x424's slot 0x3D8 says so; slot 0x7BC; then 0x1164
// = the location (0x54) less 0x1170 (fsubs).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnSubsteps(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const auto vcall = [&](uint32_t obj, uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
        ctx->gpr[3] = obj;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    ctx->gpr[1] = sp - 0xB0;
    // r3 and f1 as slot 0xA10 leaves them when it says no; else r3 as slot 0x7BC leaves it, f1 = 0x1164 as stored
    if (!vcall(p, 0xA10)) {
        ctx->gpr[1] = sp;
        return;
    }
    M::w32(p + 0x57C, 0);
    M::w32(p + 0x578, 0);
    M::w32(p + 0x574, 0);
    const double step = (double)d3_rf<M>(0x009531A8);
    ctx->fpr[1] = step;
    vcall(p, 0xCA0);
    const double first = ctx->fpr[1];
    const int32_t n = f2i32(first);
    const int64_t whole = f2i64(first);
    M::w32(p + 0x12C8, 0);
    ctx->fpr[1] = step;
    vcall(p, 0xCA0);
    const double rest = subs(ctx->fpr[1], single((double)whole));
    for (int32_t i = 0; i < n; i++) {
        vcall(p, 0x7A0);
        ctx->fpr[1] = step;
        vcall(p, 0x7B8);
        M::w32(p + 0x12C8, M::r32(p + 0x12C8) + 1);
    }
    const double lim = (double)d3_rf<M>(0x009531AC);
    if (!(rest < lim || rest == lim)) {
        vcall(p, 0x7A0);
        ctx->fpr[1] = rest;
        vcall(p, 0x7B8);
    }
    const uint32_t a = M::r32(p + 0x460);
    if (a) {
        const uint32_t b = M::r32(a + 0x424);
        if (b && vcall(b, 0x3D8)) vcall(p, 0xDC0);
    }
    vcall(p, 0x7BC);
    ctx->gpr[1] = sp;
    for (uint32_t k = 0; k < 12; k += 4) {
        const double d = subs((double)d3_rf<M>(p + 0x54 + k), (double)d3_rf<M>(p + 0x1170 + k));
        d3_wf<M>(p + 0x1164 + k, (float)d);
        if (!k) ctx->fpr[1] = d;
    }
}
template void d3_PawnSubsteps<MemDirect>(ppu_context*);
template void d3_PawnSubsteps<MemOverlay>(ppu_context*);
