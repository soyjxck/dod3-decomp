// D3FN 00936DC0 PawnTargetInReach ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x5A8 (pawn) (21 classes): 0 without a form (0x5EC), a target (0x460 -> 0x414) or a positive
// slot 0x5A4; else a factor (the 1 at 00089B94, or for form kinds (0x114) 207 and 213 the form entry's 0x2C (0x460 ->
// 0x398 -> 0xC8, 196 bytes by byte 0x455) when the target's slot 0xB50 answers for 1 or 2); then 1 when (that + 0xFE8 +
// 0xFEC) * factor / slot 0x5B4 is below slot 0x5A0 (or not a number), else 0. Float steps as the lifted code's.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnTargetInReach(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    if (!M::r32(p + 0x5EC)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const auto vcall = [&](uint32_t obj, uint32_t slot, int arg) {
        const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
        ctx->gpr[3] = obj;
        if (arg >= 0) {
            ctx->gpr[4] = (uint32_t)arg;
            ctx->gpr[5] = code;
        } else ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    uint64_t r = 0;
    vcall(p, 0x5A4, -1);
    const double base = ctx->fpr[1];
    const uint32_t o = M::r32(p + 0x460);
    const uint32_t t = o ? M::r32(o + 0x414) : 0;
    // f1 is left as slot 0x5A4 leaves it, the constant at 00089B90 once compared with, else as slot 0x5A0 leaves it
    if (t && M::r32(p + 0x5EC)) {
        const double zero = f(0x00089B90);
        ctx->fpr[1] = zero;
        if (!(base < zero || base == zero)) {
            double k = f(0x00089B94);
            if (vcall(t, 0xB50, 1) || vcall(M::r32(M::r32(p + 0x460) + 0x414), 0xB50, 2)) {
                const int32_t kind = (int32_t)M::r32(M::r32(p + 0x5EC) + 0x114);
                if (kind == 207 || kind == 213)
                    k = f(M::r32(M::r32(M::r32(p + 0x460) + 0x398) + 0xC8) + (uint32_t)M::r8(p + 0x455) * 196u + 0x2C);
            }
            vcall(p, 0x5B4, -1);
            const double a = ctx->fpr[1], fec = f(p + 0xFEC);
            const double prod = muls(adds(adds(base, f(p + 0xFE8)), fec), k);
            const double q = divs(prod, a);
            ctx->fpr[2] = prod;
            ctx->fpr[3] = fec;
            vcall(p, 0x5A0, -1);
            const double b = ctx->fpr[1];
            r = (q > b || q == b) ? 0 : 1;
        }
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = r;
}
template void d3_PawnTargetInReach<MemDirect>(ppu_context*);
template void d3_PawnTargetInReach<MemOverlay>(ppu_context*);
