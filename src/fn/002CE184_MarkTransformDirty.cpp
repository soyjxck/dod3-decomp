// D3FN 002CE184 MarkTransformDirty ret=r3 depth=2
// (component) (24 callers: SetTranslation, SetRotation, SetScale ...): flag 0x10000000 of 0x50 set; with an owner
// (0x4C) whose 0xAC has 0x80000000 and 0x40000000, or 0x01000000, and not 0x08000000, and whose object flags (8, 64
// bits) have neither bit 61 nor 0x600: the owner's slot 0x330 (owner, 0); without an owner, with flag 0x80000000 of
// 0x50: the component's slot 0x130.
// r3 is left as the original leaves it: the slot's r3 when one is called, else the owner, or 0 with no owner.
#include "cpu/decomp.h"

template <class M> void d3_MarkTransformDirty(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t f = M::r32(c + 0x50) | 0x10000000u;
    M::w32(c + 0x50, f);
    const uint32_t o = M::r32(c + 0x4C);
    uint32_t t, slot;
    if (o) {
        ctx->gpr[3] = o;
        const uint32_t a = M::r32(o + 0xAC);
        if (!((a >> 31 & 1) && (a >> 30 & 1)) && !(a >> 24 & 1)) return;
        if (a >> 27 & 1) return;
        const uint64_t of = M::r64(o + 8);
        if ((of & 0x2000000000000000ull) || (of & 0x600)) return;
        t = o;
        slot = 0x330;
        ctx->gpr[4] = 0;
    } else {
        if (!(f >> 31)) {
            ctx->gpr[3] = 0;
            return;
        }
        t = c;
        slot = 0x130;
    }
    const uint32_t code = M::r32(M::r32(M::r32(t) + slot));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = t;
    if (o) ctx->gpr[5] = code;
    else {
        ctx->gpr[4] = code;
        ctx->gpr[5] = f;
    }
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_MarkTransformDirty<MemDirect>(ppu_context*);
template void d3_MarkTransformDirty<MemOverlay>(ppu_context*);
