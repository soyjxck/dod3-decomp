// D3FN 00A6E770 AttachmentFade ret=f1 depth=2
// ASqex03Attachment slot 0x38C (attachment, f1 = time): while fading (top bit of 0x2F4), the value at 0x2F0 moves by
// rate (0x2FC) * time * the constant at 00A6AB90 (fused); on reaching the target (0x2F8: from below when the rate is
// above the constant at 00A6AB94, else from above) it is set to it, the fade bit and the rate cleared. Then its
// component (0x294), when set, takes the value at 0x1B8 and is updated (002CE184).
// f1 is left with the scaled time, the new value or what 002CE184 left, as the original leaves it (a virtual slot:
// its callers are not all known).
// D3ALSO 002CE184
#include "d3/ppc_fp.h"

template <class M> void d3_AttachmentFade(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    float t = fp::Ppc::mul((float)ctx->fpr[1], d3_rf<M>(0x00A6AB90));
    ctx->fpr[1] = (double)t;
    uint32_t w = M::r32(s + 0x2F4);
    if (!(w >> 31)) return;
    const float rate = d3_rf<M>(s + 0x2FC);
    float v = fp::Ppc::madd(rate, t, d3_rf<M>(s + 0x2F0));
    d3_wf<M>(s + 0x2F0, v);
    const float target = d3_rf<M>(s + 0x2F8);
    const bool clamp = rate <= d3_rf<M>(0x00A6AB94) ? !(v > target) : target <= v;
    if (clamp) {
        w &= 0x7FFFFFFFu;
        M::w32(s + 0x2F4, w);
        M::w32(s + 0x2FC, 0);
        v = target;
        d3_wf<M>(s + 0x2F0, v);
        w = 0;
    }
    ctx->fpr[1] = (double)v;
    const uint32_t c = M::r32(s + 0x294);
    if (!c) return;
    d3_wf<M>(c + 0x1B8, v);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = c;
    ctx->gpr[4] = c;
    ctx->gpr[5] = w;
    D3_CALL(M, ctx, 002CE184);
    ctx->gpr[1] = sp;
}
template void d3_AttachmentFade<MemDirect>(ppu_context*);
template void d3_AttachmentFade<MemOverlay>(ppu_context*);
