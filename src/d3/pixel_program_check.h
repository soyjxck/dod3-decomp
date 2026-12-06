// A check inside the game (DOD3_PIXEL_CHECK=1): the lifted CommitDrawState and its SPU job run as ever, and the program
// the job left in the ring is compared with the one pixel_program.h makes of the same shader and constants. A line
// "[pixel-check]" every 20000 programs, and one for each of the first differences.
#pragma once
#include "d3/pixel_program.h"
#include <stdio.h>

namespace d3px {

inline bool checking()
{
    static const bool on = [] {
        const char* e = getenv("DOD3_PIXEL_CHECK");
        return e && *e && *e != '0';
    }();
    return on;
}

inline void checked_call(ppu_context* ctx, void (*lifted)(ppu_context*))
{
    typedef MemDirect M;
    static thread_local uint8_t want[0x10000];
    static thread_local unsigned long long seen, differ, left;
    bool have = false;
    uint32_t to = 0, next = 0, ring = 0, size = 0, shader = 0;
    if (M::r64(kDirty) & 8) {
        shader = M::r32(kShader);
        if (M::r32(shader + 0x24)) {
            const uint32_t header = M::r32(shader + 0x2C), full = M::r16(header + 0x1A), stored = M::r16(header + 0x10);
            const uint32_t n = M::r16(header + 0x16), counts = M::r32(shader + 0x34), places = M::r32(shader + 0x38), from = M::r32(shader + 0x20);
            size = full ? full : stored;
            ring = M::r32(M::r32(kDevice) + 0x248);
            to = ring_place<M>(ring, size, &next);
            if (to && size && places_ok<M>(n, counts, places, size)) {
                const uint8_t* b = full ? unpacked<M>(from, stored, full, n, counts, places) : vm_base + from;
                if (b) {
                    memcpy(want, b, size);
                    uint32_t at = places;
                    for (uint32_t i = 0; i < n; i++)
                        for (uint32_t t = M::r8(counts + i); t; t--, at += 2)
                            for (uint32_t k = 0; k < 16; k++) want[M::r16(at) + k] = M::r8(kConstants + i * 16 + (k ^ 2));
                    have = true;
                }
            }
        }
        if (!have) left++;
    }
    lifted(ctx);
    dod3_drain(ctx);
    if (!have) return;
    const bool place = M::r32(ring + 8) == next, bytes = !memcmp(vm_base + to, want, size);
    seen++;
    if (!place || !bytes) {
        uint32_t k = 0;
        while (k < size && vm_base[to + k] == want[k]) k++;
        if (differ++ < 12)
            fprintf(stderr, "[pixel-check] shader %08X, %u bytes at %08X: %s, first at +%X\n", shader, size, to, place ? "the bytes differ" : "another place in the ring", k);
    }
    if (seen % 20000 == 0)
        fprintf(stderr, "[pixel-check] %llu programs compared with the job's, %llu differ; %llu would be left to the lifted body\n", seen, differ, left);
}
}  // namespace d3px
