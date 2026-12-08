// D3FN 0016D6E4 PrimitiveRelevant ret=r3 state=wip
// (primitive's scene info, view): is the primitive drawn in this view? (slot 0x2C of 22 scene-proxy vtables.)
// Not unless its component's flags (word 0x34) have bit 26 or 30. A proxy whose flags at 0x74 have the top bit, or one
// limited to (bit 28) or hidden from (bit 27) the views listed at 0x78 (count 0x7C) that this one (its key at 0x14) is
// not in or is in, answers with the component's bit 25. Otherwise: within its draw distance (0x84) of the view origin
// (0x370), the squared distance scaled by the view's factor (0x4F4).
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
}

template <class M> void d3_PrimitiveRelevant(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4];
    const uint32_t comp = M::r32(self + 4), flags = M::r32(comp + 0x34);
    if (!(flags >> 26 & 1) && !(flags >> 30 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t own = M::r32(self + 0x74), bit25 = flags >> 25 & 1;
    if (own >> 31) {
        ctx->gpr[3] = bit25;
        return;
    }
    const uint32_t data = M::r32(self + 0x78), end = data + (M::r32(self + 0x7C) << 2);
    bool listed = false;
    for (uint32_t p = data; p < end; p += 4)
        if (M::r32(p) == M::r32(view + 0x14)) {
            listed = true;
            break;
        }
    if (((own >> 28 & 1) && !listed) || ((own >> 27 & 1) && listed)) {
        ctx->gpr[3] = bit25;
        return;
    }
    const float dy = d3_rf<M>(comp + 0x40) - d3_rf<M>(view + 0x374);
    const float dx = d3_rf<M>(comp + 0x3C) - d3_rf<M>(view + 0x370);
    const float dz = d3_rf<M>(comp + 0x44) - d3_rf<M>(view + 0x378);
    const float d = fma1(dz, dz, fma1(dx, dx, dy * dy)) * d3_rf<M>(view + 0x4F4);
    ctx->gpr[3] = d <= d3_rf<M>(self + 0x84) ? 1 : 0;
}
template void d3_PrimitiveRelevant<MemDirect>(ppu_context*);
template void d3_PrimitiveRelevant<MemOverlay>(ppu_context*);
