/* The rasterizer state into the command buffer: what 008B5718 does (see src/fn/008B5718_SetRasterizerState.cpp), from
 * values held here. */
#pragma once
#include "d3/gcm.h"

namespace rasterizer {
enum : uint32_t {
    kFill = 0x0199E71C,
    kCull = 0x0199E728,
    kCulls = 0x01A2A7D8,        // is anything culled; then (16 bits) which side
    kBias = 0x01A12AF8,         // added to every depth bias
    kSmall = 0x008B266C,        // in the code: the smallest bias that counts, and what it is multiplied with
};

/* False: no room; nothing is written. `slope` is the float's bits, stored as they are. */
template <class M> inline bool set(uint32_t fill_mode, uint32_t cull, float bias, uint32_t slope_bits)
{
    const uint32_t c = M::r32(gcm::kContext);
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 52)) return false;
    const uint32_t side = M::r32(kCull + cull * 4), fill = M::r32(kFill + fill_mode * 4);
    M::w32(kCulls, cull != 0);
    M::w16(kCulls + 4, (uint16_t)side);
    M::w32(at, 0x0004183C);
    M::w32(at + 4, cull != 0);
    M::w32(at + 8, 0x00041834);
    M::w32(at + 12, side);
    M::w32(at + 16, 0x00041828);
    M::w32(at + 20, fill);
    M::w32(at + 24, 0x0004182C);
    M::w32(at + 28, fill);
    float slope;
    memcpy(&slope, &slope_bits, 4);
    const float small = d3_rf<M>(kSmall);
    const bool any = __builtin_fabsf(slope) > small || !(__builtin_fabsf(bias) <= small);
    at += 32;
    if (any) {
        M::w32(at, 0x00080A78);
        M::w32(at + 4, slope_bits);
        d3_wf<M>(at + 8, (bias + d3_rf<M>(kBias)) * d3_rf<M>(kSmall + 4));
        at += 12;
    }
    M::w32(at, 0x00040A68);
    M::w32(at + 4, any);
    M::w32(c + gcm::kCurrent, at + 8);
    return true;
}
}  // namespace rasterizer
