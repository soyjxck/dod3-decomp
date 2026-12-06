// All of CommitDrawState (0140E6A0): the vertex streams (draw.h), the alpha and stencil references, the pixel shader
// (pixel_program.h).
#pragma once
#include "d3/draw.h"
#include "d3/pixel_program.h"

namespace d3px {

// The alpha reference as a half float, when the render target holds half floats (float scale 1/255 at 00102830).
inline uint32_t half_of(float v)
{
    uint32_t b;
    memcpy(&b, &v, 4);
    const int32_t e = (int32_t)(b >> 23 & 0xFF);
    const uint32_t sign = b >> 16 & 0x8000;
    if (e <= 112) return sign;
    if (e >= 143) return sign | 30u << 10 | 0x3FF;
    return sign | (uint32_t)(e - 112) << 10 | (b >> 13 & 0x3FF);
}

// False: the lifted body is to finish the call. What was done by then is marked as done in kDirty.
template <class M> inline bool commit_draw_state()
{
    uint64_t dirty = M::r64(draw::kDirty);
    if (!dirty) return true;
    if ((dirty & 3) && !draw::streams<M>(dirty)) return false;
    if (dirty & 4) {
        const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent);
        if (!gcm::room<M>(c, at, 20)) return false;
        const uint32_t byte = M::r8(0x01A2A7D4);
        const uint32_t reference = M::r32(M::r32(kDevice) + 0x3C) ? half_of((float)byte * d3_rf<M>(0x00102830)) : byte;
        M::w32(at, 0x00080308);
        M::w32(at + 4, M::r16(0x0199E760));
        M::w32(at + 8, reference);
        M::w32(at + 12, 0x00040304);
        M::w32(at + 16, M::r32(0x01A2A7D0));
        M::w32(c + gcm::kCurrent, at + 20);
        dirty &= ~4ull;
        M::w64(draw::kDirty, dirty);
    }
    if (dirty & 8) {
        Plan p;
        if (!plan<M>(p, 0) || !commit<M>(p, p.at)) return false;
        M::w64(draw::kDirty, dirty & ~8ull);
    }
    return true;
}
}  // namespace d3px
