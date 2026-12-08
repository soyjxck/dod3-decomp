// D3FN 0076B058 FindRelevantView ret=none state=wip
// (item, views, mode, index, -, &view, &result) (1 caller): over the views (4,256 bytes each; data 0, count 4), the
// first where the item's flag word (its index 0x5C into the view's 156-byte entry `index` at 0x7E4, words at 0x90)
// has the mode's bit (25/24/23/22 for mode 0..3): *view = it, and *result = 1 when also bit 25 of the item's 0x4E0 is
// set and mode is 2. Failing that, a view where bit 24 of 0x4E0 and bit 23 of the word are set: *view and *result = 2.
#include "cpu/decomp.h"

template <class M> void d3_FindRelevantView(ppu_context* ctx)
{
    const uint32_t item = (uint32_t)ctx->gpr[3], views = (uint32_t)ctx->gpr[4], mode = (uint32_t)ctx->gpr[5];
    const uint32_t idx = (uint32_t)ctx->gpr[6], outv = (uint32_t)ctx->gpr[8], outr = (uint32_t)ctx->gpr[9];
    const int32_t n = (int32_t)M::r32(views + 4);
    uint32_t view = M::r32(views);
    for (int32_t j = 0; j < n; j++, view += 4256) {
        const uint32_t v = M::r32(view + 0x7E4) + idx * 156u;
        const uint32_t w = M::r32(M::r32(v + 0x90) + (M::r32(item + 0x5C) << 2));
        if (mode <= 3 && (w >> (25 - mode) & 1)) {
            M::w32(outv, view);
            const uint32_t f = M::r32(item + 0x4E0) >> 25 & 1;
            ctx->gpr[3] = f;
            if (f && mode == 2) {
                M::w32(outr, 1);
                ctx->gpr[3] = 1;
            }
            return;
        }
        if ((M::r32(item + 0x4E0) >> 24 & 1) && (w >> 23 & 1)) {
            M::w32(outv, view);
            M::w32(outr, 2);
            ctx->gpr[3] = 2;
            return;
        }
    }
}
template void d3_FindRelevantView<MemDirect>(ppu_context*);
template void d3_FindRelevantView<MemOverlay>(ppu_context*);
