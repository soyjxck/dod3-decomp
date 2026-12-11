// D3FN 002CD564 ComponentAttachToOwner ret=r3 depth=2
// UActorComponent slot 0x12C (11 classes) (component): its top flag bit of 0x50 set; with an owner (0x4C), the
// component added to the owner's word array (0x48, count 0x4C, max 0x50; TArray growth through 00010390 and
// APP_REALLOC).
// r3 is left as the original leaves it: the new flag word (sign-extended) with no owner, else the old count * 4.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_ComponentAttachToOwner(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t fl = M::r32(c + 0x50) | 0x80000000u;
    M::w32(c + 0x50, fl);
    const uint32_t o = M::r32(c + 0x4C);
    if (!o) {
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)fl;
        return;
    }
    const uint32_t i = M::r32(o + 0x4C), max = M::r32(o + 0x50);
    uint32_t d = M::r32(o + 0x48);
    M::w32(o + 0x4C, i + 1);
    if ((int32_t)(i + 1) > (int32_t)max) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(i + 1);
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        const uint32_t nm = (uint32_t)ctx->gpr[3];
        d = M::r32(o + 0x48);
        M::w32(o + 0x50, nm);
        if (d | nm) {
            ctx->gpr[3] = d;
            ctx->gpr[4] = nm << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            d = (uint32_t)ctx->gpr[3];
            M::w32(o + 0x48, d);
        }
        ctx->gpr[1] = sp;
    }
    const uint32_t at = d + (i << 2);
    if (at) M::w32(at, c);
    ctx->gpr[3] = (uint32_t)(i << 2);
}
template void d3_ComponentAttachToOwner<MemDirect>(ppu_context*);
template void d3_ComponentAttachToOwner<MemOverlay>(ppu_context*);
