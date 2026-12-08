// D3FN 00779B98 AnyRelevantInViews ret=r3 state=wip
// (a, c, mode) (3 callers): 1 when some item of a's entry c->0x118 (36-byte entries at a->0x64: list 0xC, count 0x10)
// is relevant in some view of a's views (4,256 bytes each at 0x58, count 0x5C): the item belongs to no view or to that
// one (item 0x58), passes the mode's test (bit 25/24/23/22 of its flag word in the view's 156-byte entry c->0x118 at
// view->0x7E4, words at 0x90; mode 1 may pass instead through bit 23 of that word, the global at 01A13134 and bits 25
// and 26 of item 0x4E0 clear) and has its bit set in that entry's bit array (0x84, inline at 116). Else 0.
#include "cpu/decomp.h"

template <class M> void d3_AnyRelevantInViews(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], c = (uint32_t)ctx->gpr[4], mode = (uint32_t)ctx->gpr[5];
    const uint32_t idx = M::r32(c + 0x118);
    const uint32_t e = M::r32(a + 0x64) + idx * 36u;
    const int32_t views = (int32_t)M::r32(a + 0x5C), items = (int32_t)M::r32(e + 0x10);
    const uint32_t vbase = M::r32(a + 0x58);
    for (int32_t i = 0; i < items; i++) {
        const uint32_t p = M::r32(M::r32(e + 0xC) + (uint32_t)i * 4u);
        const uint32_t bit = 1u << (i & 31);
        bool any = false;
        for (int32_t j = 0; j < views; j++) {
            const uint32_t view = vbase + (uint32_t)j * 4256u;
            const uint32_t owner = M::r32(p + 0x58);
            if (owner && owner != view) continue;
            const uint32_t v = M::r32(view + 0x7E4) + idx * 156u;
            const uint32_t w = M::r32(M::r32(v + 0x90) + (uint32_t)i * 4u);
            bool pass = false;
            if (mode == 1 && (w >> 23 & 1) && M::r32(0x01A13134)) {
                const uint32_t f = M::r32(p + 0x4E0);
                pass = !(f >> 25 & 1) && !(f >> 26 & 1);
            }
            if (!pass) {
                uint32_t b;
                if (mode == 0) b = w >> 25;
                else if (mode == 1) b = w >> 24;
                else if (mode == 2) b = w >> 23;
                else if (mode == 3) b = w >> 22;
                else continue;
                if (!(b & 1)) continue;
            }
            uint32_t bits = M::r32(v + 0x84);
            if (!bits) bits = v + 116;
            if (M::r32(bits + ((uint32_t)(i / 32) << 2)) & bit) any = true;
        }
        if (any) {
            ctx->gpr[3] = 1;
            return;
        }
    }
    ctx->gpr[3] = 0;
}
template void d3_AnyRelevantInViews<MemDirect>(ppu_context*);
template void d3_AnyRelevantInViews<MemOverlay>(ppu_context*);
