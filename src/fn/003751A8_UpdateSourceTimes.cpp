// D3FN 003751A8 UpdateSourceTimes ret=none unused=r3,f1
// UAudioDevice (device, wave instances, first): for each wave instance from `first` on, the source playing it (the
// device's map at 0xA0, buckets at 0xD4 or kept at 0xD0, size 0xD8; pairs of 16 bytes { key, value, next }) is marked
// with the current tick (0xF0, 64-bit; its low word at 0x24, and at 0x28 too when the instance's volume at 0x14 is above
// the constant at 000EE920). Then every source (0x88, count 0x8C) with a wave that was not marked this tick, or whose
// mark at 0x28 is 60 ticks old, or whose wave has its word at 0x3C set, is stopped (vtable slot 0x14). Last, each of the
// first `first` instances gets at 0x30 whether it is to be heard: 0 when its state (0x28) is 2 or its sound's flags
// (0x8, 0x6C) have bit 27, else 1.
#include "cpu/decomp.h"
#include <string.h>

template <class M> void d3_UpdateSourceTimes(ppu_context* ctx)
{
    const uint32_t dev = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[4];
    const int32_t first = (int32_t)ctx->gpr[5];
    const uint64_t limit_bits = M::r64(0x000EE920);
    double limit;
    memcpy(&limit, &limit_bits, 8);
    const int32_t count = (int32_t)M::r32(list + 4);
    const uint32_t data = M::r32(list);
    for (int32_t i = first; i < count; i++) {
        const uint32_t wave = M::r32(data + 4u * (uint32_t)i);
        uint32_t found = 0xFFFFFFFFu;
        if (const uint32_t size = M::r32(dev + 0xD8)) {
            const uint32_t b = M::r32(dev + 0xD4);
            for (uint32_t k = M::r32((b ? b : dev + 0xD0) + ((wave & (size - 1)) << 2)); k != 0xFFFFFFFFu;) {
                const uint32_t e = M::r32(dev + 0xA0) + (k << 4);
                if (M::r32(e) == wave) {
                    found = k;
                    break;
                }
                k = M::r32(e + 8);
            }
        }
        if (found == 0xFFFFFFFFu) continue;
        const uint32_t e = M::r32(dev + 0xA0) + (found << 4);
        if (!e) continue;
        const uint32_t src = M::r32(e + 4);
        if (!src) continue;
        const uint32_t tick = (uint32_t)M::r64(dev + 0xF0);
        M::w32(src + 0x24, tick);
        if (!((double)d3_rf<M>(wave + 0x14) <= limit)) M::w32(src + 0x28, tick);
    }
    const uint64_t entry = ctx->gpr[1];
    const auto stop = [&](uint32_t src) {
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = src;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(src) + 0x14)));
        ctx->gpr[1] = entry;
    };
    for (int32_t j = 0; j < (int32_t)M::r32(dev + 0x8C); j++) {
        const uint32_t src = M::r32(M::r32(dev + 0x88) + 4u * (uint32_t)j);
        const uint32_t wave = M::r32(src + 8);
        if (!wave) continue;
        const uint64_t tick = M::r64(dev + 0xF0);
        if ((uint64_t)(int64_t)(int32_t)M::r32(src + 0x24) != tick) stop(src);
        else if ((uint64_t)(int64_t)(int32_t)(M::r32(src + 0x28) + 60) < tick) stop(src);
        else if (M::r32(wave + 0x3C)) stop(src);
    }
    for (int32_t k = 0; k < first; k++) {
        const uint32_t w = M::r32(M::r32(list) + 4u * (uint32_t)k);
        uint32_t heard = 0;
        if (M::r32(w + 0x28) != 2) {
            const uint32_t snd = M::r32(w + 8);
            if (!snd || !(M::r32(snd + 0x6C) >> 27 & 1)) heard = 1;
        }
        M::w32(w + 0x30, heard);
    }
}
template void d3_UpdateSourceTimes<MemDirect>(ppu_context*);
template void d3_UpdateSourceTimes<MemOverlay>(ppu_context*);
