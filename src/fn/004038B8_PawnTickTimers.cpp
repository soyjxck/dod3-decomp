// D3FN 004038B8 PawnTickTimers ret=r3 depth=2
// APawn slot 0x1DC (pawn, f1 = time) (APawn and 27 more classes): in physics 3 (byte 0x92) a timer at 0x2E4 above the
// constant at 004038B0 counts down (fsubs) and, below the one at 004038B4, is cleared and fires the event named at
// 01A15DD4 (000C8ED4, then ProcessEvent: slot 0x100, no parameters); without 0x90, the 0x1E8's 0x1FC counts down;
// 0052F7F8 (pawn, time); then with flag 0x80000000 of 0x1FC the event named at 01A16C2C with the time. r3 is 0
// without that flag (the original's tested bit), else what ProcessEvent left.
// D3ALSO 000C8ED4 0052F7F8
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnTickTimers(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const double dt = ctx->fpr[1];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x90);
    ctx->gpr[1] = fr;
    const auto event = [&](uint32_t name, uint32_t parms) {
        const uint32_t hi = M::r32(name), lo = M::r32(name + 4);
        M::w32(fr + 0x38, hi);
        M::w32(fr + 0x3C, lo);
        ctx->gpr[3] = p;
        ctx->gpr[4] = (uint64_t)hi << 32 | lo;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 000C8ED4);
        const uint64_t fn = ctx->gpr[3];
        const uint32_t code = M::r32(M::r32(M::r32(p) + 0x100));
        ctx->gpr[3] = p;
        ctx->gpr[4] = fn;
        ctx->gpr[5] = parms;
        ctx->gpr[6] = 0;
        ctx->gpr[7] = code;
        d3_icall<M>(ctx, code);
    };
    if (M::r8(p + 0x92) == 3) {
        const double t = (double)d3_rf<M>(p + 0x2E4), lo = (double)d3_rf<M>(0x004038B0);
        if (!(t < lo || t == lo)) {
            const double v = subs(t, dt);
            d3_wf<M>(p + 0x2E4, (float)v);
            const double c1 = (double)d3_rf<M>(0x004038B4);
            if (!(v > c1 || v == c1)) {
                M::w32(p + 0x2E4, 0);
                event(0x01A15DD4, 0);
            }
        }
    }
    if (!M::r8(p + 0x90)) {
        const uint32_t o = M::r32(p + 0x1E8);
        if (o) d3_wf<M>(o + 0x1FC, (float)subs((double)d3_rf<M>(o + 0x1FC), dt));
    }
    ctx->gpr[3] = p;
    ctx->fpr[1] = dt;
    D3_CALL(M, ctx, 0052F7F8);
    if (M::r32(p + 0x1FC) >> 31) {
        d3_wf<M>(fr + 0x70, (float)dt);
        event(0x01A16C2C, fr + 0x70);
    } else {
        ctx->gpr[3] = 0;
    }
    ctx->gpr[1] = sp;
}
template void d3_PawnTickTimers<MemDirect>(ppu_context*);
template void d3_PawnTickTimers<MemOverlay>(ppu_context*);
