// The shadow of one object (00771D88): the objects attached to it (007717A8), and small sums.
#pragma once
#include "d3/shadow_gather.h"
#include "d3/vec3_exact.h"

namespace shadows {

// TArray::AddItem on the render thread's memory stack: the array is three words of guest memory.
template <class M> void push(ppu_context* ctx, uint32_t array, uint32_t value)
{
    const uint32_t n = M::r32(array + 4);
    M::w32(array + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)M::r32(array + 8)) {
        uint32_t data = M::r32(array);
        int32_t max = (int32_t)M::r32(array + 8);
        resize<M>(ctx, data, max, slack((int32_t)(n + 1), max, 4), (int32_t)n, 4, 8);
        M::w32(array + 8, (uint32_t)max);
        M::w32(array, data);
    }
    const uint32_t at = M::r32(array) + n * 4;
    if (at) M::w32(at, value);
}

// The engine's mixing of a word into a hash.
inline uint32_t mix(uint32_t key, uint32_t hash)
{
    uint32_t a = 0x9E3779B9u, b = key, c = hash;
    b -= c, b ^= c >> 13;           // the first three steps have their start values worked in
    a -= c, a -= b, a ^= b << 8;
    c -= b, c -= a, c ^= a >> 13;
    b -= a, b -= c, b ^= c >> 12;
    a -= c, a -= b, a ^= b << 16;
    c -= b, c -= a, c ^= a >> 5;
    b -= a, b -= c, b ^= c >> 3;
    a -= c, a -= b, a ^= b << 10;
    c -= b, c -= a;
    return c ^ a >> 15;
}
inline uint32_t pointer_hash(uint32_t p)
{
    uint32_t a = 0x9E3779B9u - p, c = 0u - p, b = p;
    a ^= p << 8;
    c -= a, c ^= a >> 13;
    b -= a, b -= c, b ^= c >> 12;
    a -= c, a -= b, a ^= b << 16;
    c -= b, c -= a, c ^= a >> 5;
    b -= a, b -= c, b ^= c >> 3;
    a -= c, a -= b, a ^= b << 10;
    c -= b, c -= a;
    return c ^ a >> 15;
}

// Entry of a TMap (24 bytes each, +10 the next with the same hash) whose key is at +0; 0 when there is none.
template <class M> uint32_t find(uint32_t size, uint32_t buckets, uint32_t entries_at, uint32_t key)
{
    if (!size) return 0;
    uint32_t i = M::r32(buckets + (pointer_hash(key) & (size - 1)) * 4);
    const uint32_t entries = i != 0xFFFFFFFFu ? M::r32(entries_at) : 0;
    while (i != 0xFFFFFFFFu) {
        const uint32_t e = entries + i * 24;
        if (M::r32(e) == key) return e;
        i = M::r32(e + 16);
    }
    return 0;
}

// 007717A8: the objects attached to one, and to those, that cast a shadow of the wanted kind, added to an array.
template <class M> void attached(ppu_context* ctx, uint32_t scene, uint32_t info, bool first_kind, uint32_t array)
{
    const uint32_t size = M::r32(scene + 0x4278), far_away = size ? M::r32(scene + 0x4274) : 0;
    const uint32_t e = find<M>(size, far_away ? far_away : scene + 0x4270, scene + 0x4240, M::r32(info + 8));
    if (!e) return;
    for (int32_t i = 0; i < (int32_t)M::r32(e + 8); i++) {
        const uint32_t child = M::r32(M::r32(e + 4) + i * 4), how = M::r32(M::r32(child + 4) + 0x74);
        if (!(how >> (first_kind ? 30 : 31) & 1) || (M::r32(child + 0x34) >> 25 & 1)) push<M>(ctx, array, child);
        attached<M>(ctx, scene, child, first_kind, array);
    }
}

// 1 << (the number of bits to hold x - 1), halved; 0 for 0 and 1.
inline uint32_t half_power(uint32_t x)
{
    const int n = x > 1 ? 32 - __builtin_clz(x - 1) : 0;
    return n ? 1u << (n - 1) : 0;
}
inline uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }
inline uint32_t most(uint32_t a, uint32_t b) { return a > b ? a : b; }
// fctiwz
inline int32_t whole(double d)
{
    if (!(d > -2147483648.0)) return (int32_t)0x80000000u;      // not a number too
    if (d >= 2147483647.0) return 0x7FFFFFFF;
    return (int32_t)d;
}

}  // namespace shadows
