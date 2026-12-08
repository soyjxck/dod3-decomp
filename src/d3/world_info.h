/*
 * 005E54E8 (world, 0): the world's information without making it, three loads (world -> 0x50, its persistent
 * level -> 0x3C, the first actor). The original leaves r3 the result and r4 0; with 1 it may make it, so those
 * calls stay calls.
 */
#pragma once
#include "cpu/decomp.h"

template <class M> inline uint32_t world_info(uint32_t world) { return M::r32(M::r32(M::r32(world + 0x50) + 0x3C)); }
