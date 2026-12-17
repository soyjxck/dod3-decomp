#pragma once
#include <stdint.h>

// What ++x, --x, x++ and x-- store, and the value the expression leaves.
// `undo` is a decrement the port puts back (Infinite Items' upgrade materials):
// the count stays, and the expression leaves that same count.
struct D3CountStep {
    uint32_t stored;
    uint32_t result;
};

inline D3CountStep d3_count_step(uint32_t v, uint32_t by, bool before, int undo)
{
    const uint32_t n = v + by;
    if (by == 0xFFFFFFFFu && undo) return { v, v };
    return { n, before ? n : v };
}
