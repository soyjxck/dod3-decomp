// D3FN 00938048 PawnApproachValue ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x5E4: the value at 0x108C approaches its target (0x1090). While they are at least the constant
// at 0093803C apart: with the top bit of 0x10A4 it moves by speed (0x1094) * time step (0x51C), fused, and stops at the
// target; without it, it becomes the target. Once close: that bit is cleared, and a timer (0x109C) above the constant
// at 00938040 counts down by the time step; when it reaches it, it is cleared and the pawn's virtual 0x5E8 is called
// (f1 = 0x1098, f2 = 0x10A0, f3 and f4 the constants at 00938040 and 00938044). PPC NaN steps.
#include "d3/ppc_fp.h"

template <class M> void d3_PawnApproachValue(ppu_context* ctx)
{
    using P = fp::Ppc;
    // r3 stays the pawn (slot 0x5E8's r3 after it is called); f1 is the old value when it becomes the target, the new
    // one when it moves, the timer as read (or as counted down) when close, else what slot 0x5E8 leaves
    const uint32_t p = (uint32_t)ctx->gpr[3], k = 0x0093803C;
    const float target = d3_rf<M>(p + 0x1090), cur = d3_rf<M>(p + 0x108C);
    const float diff = fabsf(P::sub(target, cur));
    if (diff > d3_rf<M>(k) || diff == d3_rf<M>(k)) {
        if (!(M::r32(p + 0x10A4) >> 31)) {
            d3_wf<M>(p + 0x108C, target);
            ctx->fpr[1] = (double)cur;
            return;
        }
        const float speed = d3_rf<M>(p + 0x1094), dt = d3_rf<M>(p + 0x51C);
        float v;
        if (cur < target) {
            v = P::madd(speed, dt, cur);
            v = fp::sel(P::sub(v, target), target, v);
        } else {
            v = P::nmsub(speed, dt, cur);
            v = fp::sel(P::sub(v, target), v, target);
        }
        d3_wf<M>(p + 0x108C, v);
        ctx->fpr[1] = (double)v;
        return;
    }
    M::w32(p + 0x10A4, M::r32(p + 0x10A4) & 0x7FFFFFFFu);
    const float k1 = d3_rf<M>(k + 4);
    float t = d3_rf<M>(p + 0x109C);
    ctx->fpr[1] = (double)t;
    if (t < k1 || t == k1) return;
    t = P::sub(t, d3_rf<M>(p + 0x51C));
    d3_wf<M>(p + 0x109C, t);
    ctx->fpr[1] = (double)t;
    if (t > k1 || t == k1) return;
    M::w32(p + 0x109C, 0);
    ctx->fpr[1] = (double)d3_rf<M>(p + 0x1098);
    ctx->fpr[2] = (double)d3_rf<M>(p + 0x10A0);
    ctx->fpr[3] = (double)k1;
    ctx->fpr[4] = (double)d3_rf<M>(k + 8);
    const uint32_t code = M::r32(M::r32(M::r32(p) + 0x5E8));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = p;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_PawnApproachValue<MemDirect>(ppu_context*);
template void d3_PawnApproachValue<MemOverlay>(ppu_context*);
