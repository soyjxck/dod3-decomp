/*
 * A primitive's convex volume (planes kept four at a time in SoA order: four x, four y, four z, four w, 64 bytes a
 * group; the groups at the volume's word 0x100, or kept in place at 0x80 when that is 0; the plane count at 0x110),
 * and the vector tests of a box or a sphere against it, lane for lane as the lifted VMX code computes them:
 * vmaddfp rounds once (fmaf), a product is vmaddfp with -0 added, vsubfp is a plain subtraction, |x| clears the bits of
 * the mask word the original loads (vandc), vcmpgtfp is >, false for NaN. Every lane of every group is tested, the
 * padding lanes of the last group too, as the original does.
 */
#pragma once
#include "cpu/decomp.h"
#include <math.h>
#include <string.h>

namespace convex {
template <class M> inline uint32_t planes(uint32_t volume)
{
    const uint32_t p = M::r32(volume + 0x100);
    return p ? p : volume + 0x80;
}
inline float clear(float x, uint32_t mask)
{
    uint32_t u;
    memcpy(&u, &x, 4);
    u &= ~mask;
    memcpy(&x, &u, 4);
    return x;
}
// Is the box (centre o, half extent e, already |e|) inside or crossing every plane? 0 as soon as a group has a plane
// the box is wholly beyond.
template <class M> inline bool box_meets(uint32_t volume, const float o[3], const float e[3], uint32_t mask)
{
    const int32_t n = (int32_t)M::r32(volume + 0x110);
    uint32_t g = planes<M>(volume);
    for (int32_t i = 0; i < n; i += 4, g += 64) {
        const uint32_t at = g & ~15u;
        for (uint32_t j = 0; j < 16; j += 4) {
            const float x = d3_rf<M>(at + j), y = d3_rf<M>(at + 16 + j), z = d3_rf<M>(at + 32 + j), w = d3_rf<M>(at + 48 + j);
            const float d = fmaf(o[2], z, fmaf(o[1], y, fmaf(o[0], x, -0.0f))) - w;
            const float push = fmaf(e[2], clear(z, mask), fmaf(e[1], clear(y, mask), fmaf(e[0], clear(x, mask), -0.0f)));
            if (d > push) return false;
        }
    }
    return true;
}
// The same for a sphere (centre o, radius r).
template <class M> inline bool sphere_meets(uint32_t volume, const float o[3], float r)
{
    const int32_t n = (int32_t)M::r32(volume + 0x110);
    uint32_t g = planes<M>(volume);
    for (int32_t i = 0; i < n; i += 4, g += 64) {
        const uint32_t at = g & ~15u;
        for (uint32_t j = 0; j < 16; j += 4) {
            const float x = d3_rf<M>(at + j), y = d3_rf<M>(at + 16 + j), z = d3_rf<M>(at + 32 + j), w = d3_rf<M>(at + 48 + j);
            if (fmaf(o[2], z, fmaf(o[1], y, fmaf(o[0], x, -0.0f))) - w > r) return false;
        }
    }
    return true;
}
}  // namespace convex
