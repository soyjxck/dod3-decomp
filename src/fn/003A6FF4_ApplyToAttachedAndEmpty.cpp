// D3FN 003A6FF4 ApplyToAttachedAndEmpty ret=none unused=r3,f1 depth=2
// (owner, -, arg, f1 = scale) (6 callers): for each entry of the owner's list (0x13C, count 0x140) that is set, whose
// bit 0x4000000 of 0xAC differs from the owner's 0x14C, without bit 0x8000000 of 0xAC or bit 0x20000000 of 8: its slot
// 0x194 (entry, -, arg, f1 = scale * its 0x8C); when that answers 1, 003A6990 (entry, -, arg, 0, the same f1). Then the
// list is emptied: count 0, and with a capacity (0x144) the capacity 0 and the block resized to nothing (APP_REALLOC).
// D3ALSO 003A6990 0001028C
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_ApplyToAttachedAndEmpty(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    const uint64_t arg = ctx->gpr[5];
    const double scale = ctx->fpr[1];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xB0;
    for (int32_t i = 0; i < (int32_t)M::r32(o + 0x140); i++) {
        const uint32_t e = M::r32(M::r32(o + 0x13C) + (uint32_t)i * 4u);
        if (!e) continue;
        const uint32_t f = M::r32(e + 0xAC);
        if ((int32_t)(f >> 26 & 1) == (int32_t)M::r32(o + 0x14C) || (f >> 27 & 1) || (M::r32(e + 8) >> 29 & 1)) continue;
        const uint32_t code = M::r32(M::r32(M::r32(e) + 0x194));
        ctx->gpr[3] = e;
        ctx->gpr[4] = code;
        ctx->gpr[5] = arg;
        ctx->fpr[1] = ppud::muls(scale, (double)d3_rf<M>(e + 0x8C));
        d3_icall<M>(ctx, code);
        if ((int32_t)ctx->gpr[3] != 1) continue;
        ctx->gpr[3] = e;
        ctx->gpr[5] = arg;
        ctx->gpr[6] = 0;
        ctx->fpr[1] = ppud::muls(scale, (double)d3_rf<M>(e + 0x8C));
        D3_CALL(M, ctx, 003A6990);
    }
    const uint32_t cap = M::r32(o + 0x144);
    M::w32(o + 0x140, 0);
    if (cap) {
        const uint32_t p = M::r32(o + 0x13C);
        M::w32(o + 0x144, 0);
        if (p) {
            ctx->gpr[3] = p;
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(o + 0x13C, (uint32_t)ctx->gpr[3]);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_ApplyToAttachedAndEmpty<MemDirect>(ppu_context*);
template void d3_ApplyToAttachedAndEmpty<MemOverlay>(ppu_context*);
