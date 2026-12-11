// D3FN 0076E89C ResolutionPair ret=none unused=r3 depth=2
// (out pair, object, alternate) (51 callers): with flag 0x20000000 of the object's 0x4E0 the pair from 00764414, else
// with the alternate set the one from 007644F8 (both given 01A247F0 and a frame buffer, copied out); else for an object
// without 0x4DC, with flag 0x4000000 of 0x4E0 and its 8 -> 0x158 byte 3: both halves the word at 01A13120 capped by
// 01991260 (1 below 1); otherwise the word at 01A1311C capped by 01991258 and by 0199125C (1 below 1).
// D3ALSO 00764414 007644F8
#include "cpu/decomp.h"

template <class M> void d3_ResolutionPair(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const uint32_t alt = (uint32_t)ctx->gpr[5], w = M::r32(o + 0x4E0);
    if ((w >> 29 & 1) || alt) {
        const uint64_t sp = ctx->gpr[1];
        const uint32_t buf = (uint32_t)(sp - 0x90) + ((w >> 29 & 1) ? 0x70 : 0x78);
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = buf;
        ctx->gpr[4] = 0x01A247F0;
        if (w >> 29 & 1) D3_CALL(M, ctx, 00764414);
        else D3_CALL(M, ctx, 007644F8);
        ctx->gpr[1] = sp;
        M::w32(out, M::r32(buf));
        M::w32(out + 4, M::r32(buf + 4));
        return;
    }
    const auto capped = [](uint32_t at, uint32_t cap) {
        const int32_t v = (int32_t)M::r32(at);
        if (v < 1) return 1u;
        const int32_t c = (int32_t)M::r32(cap);
        return (uint32_t)(c > v ? v : c);
    };
    uint32_t x, y;
    if (!M::r32(o + 0x4DC) && (w >> 26 & 1) && M::r8(M::r32(o + 8) + 0x158) == 3) {
        x = capped(0x01A13120, 0x01991260);
        y = capped(0x01A13120, 0x01991260);
    } else {
        x = capped(0x01A1311C, 0x01991258);
        y = capped(0x01A1311C, 0x0199125C);
    }
    M::w32(out, x);
    M::w32(out + 4, y);
}
template void d3_ResolutionPair<MemDirect>(ppu_context*);
template void d3_ResolutionPair<MemOverlay>(ppu_context*);
