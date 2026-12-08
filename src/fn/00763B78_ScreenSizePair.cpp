// D3FN 00763B78 ScreenSizePair ret=none state=wip
// (out pair, -, square) (2 callers): the 0076E89C sizes without its helpers: with square both halves the word at
// 01A13120 capped by 01991260, else the word at 01A1311C capped by 01991258 and by 0199125C (1 below 1).
#include "cpu/decomp.h"

template <class M> void d3_ScreenSizePair(ppu_context* ctx)
{
    const auto capped = [](uint32_t at, uint32_t cap) {
        const int32_t v = (int32_t)M::r32(at);
        if (v < 1) return 1u;
        const int32_t c = (int32_t)M::r32(cap);
        return (uint32_t)(c > v ? v : c);
    };
    const uint32_t out = (uint32_t)ctx->gpr[3];
    uint32_t x, y;
    if ((uint32_t)ctx->gpr[5]) {
        x = capped(0x01A13120, 0x01991260);
        y = capped(0x01A13120, 0x01991260);
    } else {
        x = capped(0x01A1311C, 0x01991258);
        y = capped(0x01A1311C, 0x0199125C);
    }
    M::w32(out, x);
    M::w32(out + 4, y);
}
template void d3_ScreenSizePair<MemDirect>(ppu_context*);
template void d3_ScreenSizePair<MemOverlay>(ppu_context*);
