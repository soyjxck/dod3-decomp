// D3FN 00953DE8 PawnMoveRate ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x7B4 (pawn): with a form (0x5EC) whose kind byte (0x12B) is below 18: 0x1228 = slot 0x834; a
// pending speed (0x1268) above 0 is taken into 0x5A4 (and cleared) unless the form entry (009370CC (pawn, form's
// 0x11C)) 0x14 is above slot 0x5BC; the kind's handler from the table at 01611F94 ({ function, this adjust }, an odd
// function a virtual slot + 1); unless 0x100 of the form's 0x140, 0x5A4 moves toward slot 0x83C (scaled by 0x13B4 when
// above it); capped at 0x2AA0 (fsel) when that is above 0; times a factor (1, or with 0x00100000 of 0x140 in mode 2 of
// byte 0x840 the 00950D14 entry's 0x10 + (0x14 - 0x10) * 0x13D0); 00953C58 with 0x00040000; 0x1224 = the result.
// Steps as the lifted code's.
// D3ALSO 009370CC 00950D14 00953C58
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnMoveRate(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t form = M::r32(p + 0x5EC);
    // ASqex03GamePawn slot 0x7B4 (virtual: not every caller is known), so it hands back what the original leaves: r3 =
    // the pawn with no form, the form's byte 0x12B when that is 18 or more (f1 as it came in, both); at the end r3 = 0,
    // or 00953C58's r3 when that is called, and f1 = the value stored at 0x1224
    if (!form) return;
    if (const uint32_t kind = M::r8(form + 0x12B); kind >= 18) {
        ctx->gpr[3] = kind;
        return;
    }
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const auto vcall = [&](uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(p) + slot));
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return ctx->fpr[1];
    };
    d3_wf<M>(p + 0x1228, (float)vcall(0x834));
    const double zero = f(0x00089B90);
    double f1 = f(p + 0x1268);   // what f1 holds when the kind's handler is called
    if (!(f1 < zero || f1 == zero)) {
        ctx->gpr[3] = p;
        ctx->gpr[4] = M::r8(M::r32(p + 0x5EC) + 0x11C);
        D3_CALL(M, ctx, 009370CC);
        const double lim = f((uint32_t)ctx->gpr[3] + 0x14);
        f1 = vcall(0x5BC);
        if (!(lim > f1)) {
            const float old = d3_rf<M>(p + 0x1268);
            f1 = (double)old;
            M::w32(p + 0x1268, 0);
            d3_wf<M>(p + 0x5A4, old);
        }
    }
    {
        const uint32_t k = M::r8(M::r32(p + 0x5EC) + 0x12B) * 8u;
        uint32_t fn = M::r32(0x01611F94 + k);
        const uint32_t self = p + M::r32(0x01611F98 + k);
        if (fn & 1) fn = M::r32(M::r32(self) + fn - 1);
        ctx->gpr[3] = self;
        ctx->gpr[5] = fn;
        ctx->gpr[4] = M::r32(fn);
        ctx->fpr[1] = f1;
        d3_icall<M>(ctx, M::r32(fn));
    }
    if (!(M::r32(M::r32(p + 0x5EC) + 0x140) >> 8 & 1)) {
        const double t = vcall(0x83C);
        if (!(t < zero)) {
            const double cur = f(p + 0x5A4);
            // fcmpu: with a NaN on either side neither branch is taken and 0x5A4 is left as it is
            if (cur > t) {
                const double v = muls(cur, f(p + 0x13B4));
                d3_wf<M>(p + 0x5A4, (float)v);
                if (!(v > t || v == t)) d3_wf<M>(p + 0x5A4, (float)t);
            } else if (cur < t) d3_wf<M>(p + 0x5A4, (float)t);
        }
    }
    const double cap = f(p + 0x2AA0);
    if (!(cap < zero || cap == zero)) {
        const double cur = f(p + 0x5A4);
        d3_wf<M>(p + 0x5A4, (float)(subs(cur, cap) >= 0.0 ? cap : cur));
    }
    double factor = f(0x00089B94);
    if ((M::r32(M::r32(p + 0x5EC) + 0x140) >> 20 & 1) && M::r8(p + 0x840) == 2) {
        const auto entry = [&] {
            ctx->gpr[3] = p;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 00950D14);
            return (uint32_t)ctx->gpr[3];
        };
        const double a = f(entry() + 0x10), b = f(entry() + 0x14), c = f(entry() + 0x10);
        factor = madds(subs(b, c), f(p + 0x13D0), a);
    }
    double v = muls(f(p + 0x5A4), factor);
    d3_wf<M>(p + 0x5A4, (float)v);
    if (M::r32(M::r32(p + 0x5EC) + 0x140) >> 18 & 1) {
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 00953C58);   // its r3 is handed back as it is
        v = f(p + 0x5A4);
    } else
        ctx->gpr[3] = 0;             // the bit test's result
    ctx->gpr[1] = sp;
    d3_wf<M>(p + 0x1224, (float)v);
    ctx->fpr[1] = v;
}
template void d3_PawnMoveRate<MemDirect>(ppu_context*);
template void d3_PawnMoveRate<MemOverlay>(ppu_context*);
