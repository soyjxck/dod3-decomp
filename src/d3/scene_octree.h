/*
 * The octree of the scene's primitives, and the map that says where each
 * primitive is in it. Shared by 0128EE28 (the map), 0128F188 (add) and
 * 01295B58 (remove).
 *
 * The octree: the root node at +0, the root's box at +580 (centre 16 bytes,
 * extent 16, child extent, child offset), +5B0 the smallest leaf's extent,
 * +5B4 a count of bytes.
 * A node (574 bytes): an array of elements of 84 bytes, 16 of them inside it
 * (+540 its block on the heap or 0, +544 how many, +548 room), +54C parent,
 * +550 eight children, +570 elements at or under it << 1 | is a leaf.
 * An element: +0 the primitive (+8 its component, +20 +24 where it is),
 * +10 +1C its box, +44 flags in the upper 15 bits, +48 an array of words.
 */
#pragma once
#include "d3/gcm.h"
#include "d3/ptr_map.h"
#include "d3/v4.h"

namespace octree {
enum : uint32_t {
    kMap = 0x01A221F0,          /* component -> node, index, 0 */
    kSigns = 0x0199B960,        /* -1, 1: the side of a child */
    kLoose = 0x00F29668,        /* 0.5 and the factor of the loose boxes */
    kElement = 84,
    kInNode = 16,
    kHeap = 0x540, kNum = 0x544, kMax = 0x548, kParent = 0x54C, kChildren = 0x550, kCount = 0x570, kNodeSize = 1396,
    kRootBox = 0x580, kLeastExtent = 0x5B0, kBytes = 0x5B4,
};

/* TArray's "how much room for num": 00010390 (num, room now, bytes an element). */
inline int32_t slack(int32_t num, int32_t max, int32_t size)
{
    if (max > num) {
        const uint32_t more = (uint32_t)max - (uint32_t)num;
        const bool much = more * (uint32_t)size >= 0x4000u || (int32_t)(3u * (uint32_t)num) < (int32_t)(2u * (uint32_t)max);
        return much && (more > 64 || num == 0) ? num : max;
    }
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int32_t r = (int32_t)((uint32_t)num + (uint32_t)((int32_t)(3u * (uint32_t)num) / 8) + 16);
    return num > r ? 0x7FFFFFFF : r;
}

template <class M> inline void free_block(ppu_context* ctx, uint32_t sp, uint32_t p)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
    D3_CALL(M, ctx, 00010230);
}
template <class M> inline uint32_t realloc_block(ppu_context* ctx, uint32_t sp, uint32_t p, uint32_t size)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
    ctx->gpr[4] = size;
    ctx->gpr[5] = 8;
    D3_CALL(M, ctx, 0001028C);
    return (uint32_t)ctx->gpr[3];
}

/* TMap::Set(component, where it is). sp: the stack pointer in 0128EE28 (its caller's less B0). Leaves it in r1.
 * Returns the index of the entry. */
template <class M> inline uint32_t map_set(ppu_context* ctx, uint32_t sp, uint32_t map, uint32_t key, uint32_t v0, uint32_t v1, uint32_t v2)
{
    const uint32_t h = ptr_map::hash(key);
    const uint32_t index = ptr_map::find<M, 24>(map, key, h);
    if (index != 0xFFFFFFFFu) {
        if (const uint32_t e = M::r32(map) + index * 24) {
            M::w32(e, key);
            M::w32(e + 4, v0);
            M::w32(e + 8, v1);
            M::w32(e + 12, v2);
        }
        return index;
    }
    const ptr_map::Place p = ptr_map::add<M, 24>(map, [&] {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = sp + 0x70;
        ctx->gpr[4] = map;
        D3_CALL(M, ctx, 00F2C2B8);
        return ptr_map::Place{ M::r32(sp + 0x70), M::r32(sp + 0x74) };
    });
    if (p.at) {
        M::w32(p.at, key);
        M::w32(p.at + 4, v0);
        M::w32(p.at + 8, v1);
        M::w32(p.at + 12, v2);
        M::w32(p.at + 16, 0xFFFFFFFFu);
    }
    ptr_map::link<M, 24>(map, p, h, [&](uint32_t n) {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = map;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)n;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 00F2BE70);
        return (uint32_t)ctx->gpr[3] != 0;
    });
    return p.index;
}

/* "This primitive is element `index` of `node`": in the primitive, and in the map. */
template <class M> inline void place(ppu_context* ctx, uint32_t sp, uint32_t primitive, uint32_t node, uint32_t index)
{
    M::w32(primitive + 0x20, node);
    M::w32(primitive + 0x24, index);
    map_set<M>(ctx, sp, kMap, M::r32(primitive + 8), node, index, 0);
}

template <class M> inline uint32_t elements(uint32_t node)
{
    const uint32_t heap = M::r32(node + kHeap);
    return heap ? heap : node;
}
}  // namespace octree
