// D3FN 0077BC90 NearestRelevantDistance ret=r3 state=wip
// (a, view, c, mode, out) (1 caller): *out = FLT_MAX; then over the items of a's entry c->0x118 (36-byte entries at
// a->0x64: list 0xC, count 0x10 read once) that belong to no view or to this one (item 0x58), pass the mode's test
// (bit 25/24/23/22 of the item's flag word in the view's 156-byte entry c->0x118 at view->0x7E4, words at 0x90; mode 1
// may pass instead through bit 23 of that word, the global at 01A13134 and bits 25 and 26 of item 0x4E0 clear) and
// whose bit is set in the entry's bit array (0x84, inline at 116): the distance from the view's point (0x370) to the
// item's sphere (0x4A4, radius 0x4B0), not below the constant at 0077BC8C, kept as a running minimum from the
// constant at 0077BC88 and stored to *out each time. Returns 1 when an item was taken, else 0.
#include "d3/vec3_exact.h"
#include <math.h>

template <class M> void d3_NearestRelevantDistance(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4], c = (uint32_t)ctx->gpr[5];
    const uint32_t mode = (uint32_t)ctx->gpr[6], out = (uint32_t)ctx->gpr[7];
    uint32_t idx = M::r32(c + 0x118);
    const uint32_t e = M::r32(a + 0x64) + idx * 36u;
    float best = d3_rf<M>(0x0077BC88);
    const float floor_ = d3_rf<M>(0x0077BC8C);
    M::w32(out, 0x7F7FFFFFu);
    uint32_t took = 0;
    const int32_t n = (int32_t)M::r32(e + 0x10);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t p = M::r32(M::r32(e + 0xC) + (uint32_t)i * 4u);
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
            uint32_t bit;
            if (mode == 0) bit = w >> 25;
            else if (mode == 1) bit = w >> 24;
            else if (mode == 2) bit = w >> 23;
            else if (mode == 3) bit = w >> 22;
            else continue;
            if (!(bit & 1)) continue;
        }
        const uint32_t bits = M::r32(v + 0x84);
        const uint32_t word = (bits ? bits : v + 116) + ((uint32_t)(i / 32) << 2);
        if (!(M::r32(word) & (1u << (i & 31)))) continue;
        const float dy = d3_rf<M>(p + 0x4A8) - d3_rf<M>(view + 0x374);
        const float dx = d3_rf<M>(p + 0x4A4) - d3_rf<M>(view + 0x370);
        const float dz = d3_rf<M>(p + 0x4AC) - d3_rf<M>(view + 0x378);
        took = 1;
        const float r = d3_rf<M>(p + 0x4B0);
        idx = M::r32(c + 0x118);
        float d = sqrtf(d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy))) - r;
        d = d >= 0.0f ? d : floor_;
        best = best - d >= 0.0f ? d : best;
        d3_wf<M>(out, best);
    }
    ctx->fpr[1] = (double)best;
    ctx->gpr[3] = took;
}
template void d3_NearestRelevantDistance<MemDirect>(ppu_context*);
template void d3_NearestRelevantDistance<MemOverlay>(ppu_context*);
