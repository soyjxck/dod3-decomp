// D3FN 00A1D6C4 TargetGageReset ret=r3 depth=2 state=wip
// USqex03Kismet_TargetGage slot 0x174 (node): with entries in its index list (0xD4, count 0xD8, max 0xDC), each
// indexed 44-byte element of the array at 0x78 gets flag 0x40000000 of 0x18 cleared and 0x80000000 set; then the
// list emptied (TArray::Empty: slack through 00010390, APP_REALLOC). Returns 0.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_TargetGageReset(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if ((int32_t)M::r32(s + 0xD8) > 0) {
        for (int32_t i = 0; i < (int32_t)M::r32(s + 0xD8); i++) {
            const uint32_t e = M::r32(s + 0x78) + M::r32(M::r32(s + 0xD4) + (uint32_t)i * 4u) * 44u + 0x18;
            M::w32(e, (M::r32(e) & ~0x40000000u) | 0x80000000u);
        }
        const uint32_t max = M::r32(s + 0xDC);
        M::w32(s + 0xD8, 0);
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = 0;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        const uint32_t nm = (uint32_t)ctx->gpr[3];
        if (nm != M::r32(s + 0xDC)) {
            const uint32_t d = M::r32(s + 0xD4);
            M::w32(s + 0xDC, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm << 2;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(s + 0xD4, (uint32_t)ctx->gpr[3]);
            }
        }
        ctx->gpr[1] = sp;
    }
    ctx->gpr[3] = 0;
}
template void d3_TargetGageReset<MemDirect>(ppu_context*);
template void d3_TargetGageReset<MemOverlay>(ppu_context*);
