// D3FN 01295B58 OctreeRemove ret=none unused=r3 depth=3
// Takes element `index` out of a node of the scene's octree: (octree, {node, index} in one register). When fewer than
// 7 elements are left at or under a node, all of them move into that node and its children go (the highest such node).
// The collapse builds the node's new contents beside it, as the original does on its stack, whose stale bytes end up
// in the unused places; they are read from there.
#include "d3/scene_octree.h"

D3_LIFTED_DECL(01295B58);

namespace {
using namespace octree;

// 01295A28: a node's destructor
template <class M> void destroy(ppu_context* ctx, uint32_t sp, uint32_t node)
{
    for (uint32_t i = 0; i < 8; i++)
        if (const uint32_t child = M::r32(node + kChildren + i * 4)) {
            destroy<M>(ctx, sp - 0xA0, child);
            free_block<M>(ctx, sp, child);
        }
    const int32_t n = (int32_t)M::r32(node + kNum);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = elements<M>(node) + i * kElement, p = M::r32(e + 0x48);
        M::w32(e + 0x50, 0);
        M::w32(e + 0x4C, 0);
        if (p) {
            free_block<M>(ctx, sp, p);
            M::w32(e + 0x48, 0);
        }
    }
    const uint32_t p = M::r32(node + kHeap);
    M::w32(node + kMax, 0);
    M::w32(node + kNum, 0);
    if (p) {
        free_block<M>(ctx, sp, p);
        M::w32(node + kHeap, 0);
    }
}

inline uint32_t get(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return __builtin_bswap32(v); }
inline void put(uint8_t* p, uint32_t v) { v = __builtin_bswap32(v); memcpy(p, &v, 4); }
}  // namespace

template <class M> void d3_OctreeRemove(ppu_context* ctx)
{
    const uint32_t tree = (uint32_t)ctx->gpr[3], node = (uint32_t)(ctx->gpr[4] >> 32);
    const int32_t index = (int32_t)ctx->gpr[4];
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t sp = (uint32_t)r1 - 0x1FA0;
    if (index < 0 || index == 0x7FFFFFFF || index >= (int32_t)M::r32(node + kNum)) return D3_LIFTED(M, ctx, 01295B58);
    // a node to collapse with more elements than the box on the stack holds: never seen
    {
        uint32_t top = 0;
        for (uint32_t n = node; n; n = M::r32(n + kParent))
            if (((M::r32(n + kCount) >> 1) - 1 & 0x7FFFFFFF) < 7) top = n;
        if (top) {
            uint32_t stack[kInNode * 8], depth = 1, all = 0, most = (M::r32(top + kCount) >> 1) - 1;
            stack[0] = top;
            while (depth) {
                const uint32_t n = stack[--depth], num = M::r32(n + kNum);
                all += num - (n == node);
                if (num > kInNode * 4 || all > most) return D3_LIFTED(M, ctx, 01295B58);
                for (uint32_t i = 0; i < 8; i++)
                    if (const uint32_t child = M::r32(n + kChildren + i * 4))
                        if ((int32_t)(M::r32(child + kCount) >> 1) - (child == node) > 0) {
                            if (depth == kInNode * 8) return D3_LIFTED(M, ctx, 01295B58);
                            stack[depth++] = child;
                        }
            }
        }
    }

    {   // the element's own array
        const uint32_t e = elements<M>(node) + index * kElement, p = M::r32(e + 0x48);
        M::w32(e + 0x50, 0);
        M::w32(e + 0x4C, 0);
        if (p) {
            free_block<M>(ctx, sp, p);
            M::w32(e + 0x48, 0);
        }
    }
    {   // the last one takes its place
        const int32_t num = (int32_t)M::r32(node + kNum);
        if (num - index - 1 > 0) {
            const uint32_t base = elements<M>(node);
            M::move(base + index * kElement, base + (num - 1) * kElement, kElement);
        }
        const int32_t left = num - 1, max = (int32_t)M::r32(node + kMax);
        M::w32(node + kNum, left);
        const int32_t want = (uint32_t)left <= kInNode ? (int32_t)kInNode : slack(left, max, kElement);
        if (want != max) {
            M::w32(node + kMax, want);
            uint32_t p = M::r32(node + kHeap);
            if ((uint32_t)want <= kInNode) {
                if (p) {
                    M::move(node, p, (uint32_t)left * kElement);
                    M::w32(node + kHeap, realloc_block<M>(ctx, sp, M::r32(node + kHeap), 0));
                }
            } else if (!p) {
                p = realloc_block<M>(ctx, sp, 0, (uint32_t)want * kElement);
                M::w32(node + kHeap, p);
                M::move(p, node, (uint32_t)left * kElement);
            } else M::w32(node + kHeap, realloc_block<M>(ctx, sp, p, (uint32_t)want * kElement));
        }
        M::w32(tree + kBytes, M::r32(tree + kBytes) - kElement);
        if (index < (int32_t)M::r32(node + kNum))
            place<M>(ctx, sp - 0xB0, M::r32(elements<M>(node) + index * kElement), node, (uint32_t)index);
    }
    uint32_t top = 0;
    for (uint32_t n = node; n; n = M::r32(n + kParent)) {
        const uint32_t w = M::r32(n + kCount), count = (w >> 1) - 1;
        M::w32(n + kCount, count << 1 | (w & 1));
        if ((count & 0x7FFFFFFF) < 7) top = n;
    }
    if (top) {
        // the node's new contents: 16 places, then the heap block (none), how many, room
        uint8_t fresh[kNodeSize], old[kNodeSize];
        const uint32_t here = sp + 0x19C0;
        const uint32_t most = M::r32(top + kCount) >> 1;
        uint32_t num = 0, room = most;
        uint32_t stack[kInNode * 8], depth = 1;
        stack[0] = top;
        while (depth) {
            const uint32_t n = stack[--depth];
            for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(n + kNum); i++) {
                const uint32_t from = elements<M>(n) + i * kElement;
                if ((int32_t)(num + 1) > (int32_t)room) room = kInNode;
                uint8_t* to = fresh + num * kElement;
                const uint32_t flags = M::r32(here + num * kElement + 0x44) & 0x1FFFF;
                M::rd(from, to, 0x48);
                const uint32_t primitive = get(to);
                put(to + 0x44, flags | (get(to + 0x44) & 0xFFFE0000));
                put(to + 0x48, 0);
                put(to + 0x4C, 0);
                put(to + 0x50, 0);
                const uint32_t words = M::r32(from + 0x4C);
                if ((int32_t)words > 0) {
                    put(to + 0x50, words);
                    const uint32_t p = realloc_block<M>(ctx, sp - 0x90, 0, words << 2);
                    put(to + 0x48, p);
                    M::move(p, M::r32(from + 0x48), M::r32(from + 0x4C) << 2);
                    put(to + 0x4C, M::r32(from + 0x4C));
                }
                place<M>(ctx, sp - 0xB0, primitive, top, num);
                num++;
            }
            for (uint32_t i = 0; i < 8; i++)
                if (const uint32_t child = M::r32(n + kChildren + i * 4))
                    if ((int32_t)(M::r32(child + kCount) >> 1) > 0) stack[depth++] = child;
        }
        M::rd(here + num * kElement, fresh + num * kElement, kHeap - num * kElement);
        put(fresh + kHeap, 0);
        put(fresh + kNum, num);
        put(fresh + kMax, room);
        M::rd(top, old, kMax + 4);
        M::wr(top, fresh, kMax + 4);
        const uint32_t w = M::r32(top + kCount) | 1;
        M::w32(top + kCount, w);
        for (uint32_t i = 0; i < 8; i++) {
            const uint32_t at = top + kChildren + i * 4;
            if (M::r32(at)) M::w32(tree + kBytes, M::r32(tree + kBytes) - kNodeSize);
            if (const uint32_t child = M::r32(at)) {
                destroy<M>(ctx, sp - 0xA0, child);
                free_block<M>(ctx, sp, child);
            }
            M::w32(at, 0);
        }
        // the old contents
        const uint32_t block = get(old + kHeap);
        const int32_t n = (int32_t)get(old + kNum);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t e = block + i * kElement;
            const uint32_t p = block ? M::r32(e + 0x48) : get(old + i * kElement + 0x48);
            if (block) {
                M::w32(e + 0x50, 0);
                M::w32(e + 0x4C, 0);
            }
            if (p) {
                free_block<M>(ctx, sp, p);
                if (block) M::w32(e + 0x48, 0);
            }
        }
        if (block) free_block<M>(ctx, sp, block);
    }
    ctx->gpr[1] = r1;
}
template void d3_OctreeRemove<MemDirect>(ppu_context*);
template void d3_OctreeRemove<MemOverlay>(ppu_context*);
