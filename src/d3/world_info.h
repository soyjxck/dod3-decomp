/*
 * 005E54E8 (world, 0): the world's information without making it, three loads (world -> 0x50, its persistent
 * level -> 0x3C, the first actor). The original leaves r3 the result and r4 0; with 1 it may make it, so those
 * calls stay calls.
 */
#pragma once
#include "cpu/decomp.h"

template <class M> inline uint32_t world_info(uint32_t world) { return M::r32(M::r32(M::r32(world + 0x50) + 0x3C)); }

// 00645288 (world): whether play has begun, the world info's flag 0x00800000 of 0x330; 0 without a persistent level
// holding actors (0x50 -> 0x40) or without a world info.
template <class M> inline uint32_t world_begun_play(uint32_t world)
{
    const uint32_t l = M::r32(world + 0x50);
    if (!l || !M::r32(l + 0x40)) return 0;
    const uint32_t info = world_info<M>(world);
    return info ? (M::r32(info + 0x330) >> 23 & 1) : 0;
}
