// D3FN 001951F8 ComponentShouldShow ret=r3 depth=2 state=wip
// UArrowComponent slot 0x250 (component): 0 unless its depth byte (0x122) is at most the limit at 01A12D8C and (with
// either 01A12ADC or 019BD78C set) bit 0x10 of its 0x12C is set; then, by whether 019BD6DC is set, one of two tests
// (flag 0x20000000 of 0x128 clear and the owner (0x4C) missing, without bit 0x20000000 of its 0xAC, or this one's
// 0x2000000 set; or flag 0x10000000 of 0x128 clear and the owner missing or 002DF320 (owner) answering 0) gives 1,
// else bit 0x10 of 0x128.
// D3ALSO 002DF320
#include "cpu/decomp.h"

template <class M> void d3_ComponentShouldShow(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    bool a = false;
    if (!(M::r32(c + 0x128) >> 28 & 1)) {
        const uint32_t o = M::r32(c + 0x4C);
        if (!o)
            a = true;
        else {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0x90;
            ctx->gpr[3] = o;
            D3_CALL(M, ctx, 002DF320);
            ctx->gpr[1] = sp;
            a = (int32_t)ctx->gpr[3] == 0;
        }
    }
    const uint32_t w = M::r32(c + 0x128);
    bool b = false;
    if (!(w >> 29 & 1)) {
        const uint32_t o = M::r32(c + 0x4C);
        b = !o || !(M::r32(o + 0xAC) >> 29 & 1) || (w >> 25 & 1);
    }
    const bool d = !((int32_t)M::r8(c + 0x122) > (int32_t)M::r32(0x01A12D8C));
    const bool e = (!M::r32(0x01A12ADC) && !M::r32(0x019BD78C)) || (M::r32(c + 0x12C) >> 4 & 1);
    if (!d || !e) {
        ctx->gpr[3] = 0;
        return;
    }
    const bool first = M::r32(0x019BD6DC) ? b : a;
    ctx->gpr[3] = first || (w >> 4 & 1) ? 1 : 0;
}
template void d3_ComponentShouldShow<MemDirect>(ppu_context*);
template void d3_ComponentShouldShow<MemOverlay>(ppu_context*);
