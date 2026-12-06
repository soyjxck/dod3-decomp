/*
 * UE3's TMap with pointers as keys: a sparse array with a hash table.
 *
 * The map: +00 elements, +04 how many, +08 room, +0C 16 bytes of flags "in
 * use" (or +1C a block of them), +20 flags, +24 room for flags, +28 first free
 * element, +2C free ones, +30 a hash table of one (or +34 a block), +38 its
 * size. An element: the key, the value, and in its last 8 bytes the next one
 * of the same slot and the slot.
 */
#pragma once
#include "cpu/decomp.h"

namespace ptr_map {
inline uint32_t hash(uint32_t key)
{
    uint32_t a = 0x9E3779B9u - key, b = 0u - key, c;
    a ^= key << 8;
    b = (b - a) ^ (a >> 13);
    c = key - a;
    c = (c - b) ^ (b >> 12);
    a = (a - b - c) ^ (c << 16);
    b = (b - c - a) ^ (a >> 5);
    c = (c - a - b) ^ (b >> 3);
    a = (a - b - c) ^ (c << 10);
    return (b - c - a) ^ (a >> 15);
}

template <class M> inline uint32_t slot(uint32_t map, uint32_t h, uint32_t size)
{
    const uint32_t heap = M::r32(map + 0x34);
    return (heap ? heap : map + 0x30) + (h & (size - 1)) * 4;
}

/* The index of the key's element, or FFFFFFFF. */
template <class M, uint32_t Stride> inline uint32_t find(uint32_t map, uint32_t key, uint32_t h)
{
    const uint32_t size = M::r32(map + 0x38);
    if (!size) return 0xFFFFFFFFu;
    uint32_t i = M::r32(slot<M>(map, h, size));
    if (i == 0xFFFFFFFFu) return i;
    const uint32_t data = M::r32(map);
    while (M::r32(data + i * Stride) != key) {
        i = M::r32(data + i * Stride + Stride - 8);
        if (i == 0xFFFFFFFFu) break;
    }
    return i;
}

struct Place { uint32_t index, at; };

/* A place for one more element. grow() is the engine's own function, for when there is no room. */
template <class M, uint32_t Stride, class Grow> inline Place add(uint32_t map, Grow&& grow)
{
    const int32_t frees = (int32_t)M::r32(map + 0x2C);
    const auto flag = [&](uint32_t bit) {
        const uint32_t w = M::r32(map + 0x1C), at = (w ? w : map + 12) + (uint32_t)((int32_t)bit / 32) * 4;
        M::w32(at, M::r32(at) | 1u << (bit & 31));
    };
    if (frees > 0) {
        const uint32_t index = M::r32(map + 0x28), e = M::r32(map) + index * Stride, next = M::r32(e);
        M::w32(map + 0x2C, frees - 1);
        M::w32(map + 0x28, next);
        flag(index);
        return { index, e };
    }
    const uint32_t num = M::r32(map + 4), bits = M::r32(map + 0x20);
    if ((int32_t)(num + 1) <= (int32_t)M::r32(map + 8) && (int32_t)(bits + 1) <= (int32_t)M::r32(map + 0x24)) {
        M::w32(map + 4, num + 1);
        M::w32(map + 0x20, bits + 1);
        flag(bits);
        flag(num);
        return { num, M::r32(map) + num * Stride };
    }
    return grow();
}

/* The new element into the hash table. rehash(n) is the engine's own function, for a larger table; it answers whether
 * it made one (the element is in it then). */
template <class M, uint32_t Stride, class Rehash> inline void link(uint32_t map, Place p, uint32_t h, Rehash&& rehash)
{
    const uint32_t n = M::r32(map + 4) - M::r32(map + 0x2C);
    const uint32_t want = n >= 4 ? 1u << (32 - __builtin_clz((n >> 1) + 7)) : 1;
    uint32_t size = M::r32(map + 0x38);
    if ((int32_t)n > 0 && (size == 0 || (int32_t)size < (int32_t)want)) {
        if (rehash(n)) return;
        size = M::r32(map + 0x38);
    }
    const uint32_t at = slot<M>(map, h, size);
    M::w32(p.at + Stride - 4, h & (size - 1));
    M::w32(p.at + Stride - 8, M::r32(at));
    M::w32(at, p.index);
}
}  // namespace ptr_map
