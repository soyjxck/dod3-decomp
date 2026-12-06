// D3FN 0128F188 OctreeAdd ret=none unused=r3 depth=3
// Adds a primitive to the scene's octree: (octree, element, node, the node's box). Goes down to the node first without
// writing, then counts it in every node passed. A leaf that has to be split is left to the lifted body.
#include "d3/scene_octree.h"

D3_LIFTED_DECL(0128F188);

namespace {
inline float fma2(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
enum { kDeepest = 64 };
}

template <class M> void d3_OctreeAdd(ppu_context* ctx)
{
    using namespace octree;
    const uint32_t tree = (uint32_t)ctx->gpr[3], el = (uint32_t)ctx->gpr[4], box = (uint32_t)ctx->gpr[6] & ~15u;
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t sp = (uint32_t)r1 - 0x6E0;
    uint32_t node = (uint32_t)ctx->gpr[5];
    if (!node) return D3_LIFTED(M, ctx, 0128F188);
    const V4 c = {d3_rf<M>(el + 0x10), d3_rf<M>(el + 0x14), d3_rf<M>(el + 0x18), 0.0f};
    const V4 x = {d3_rf<M>(el + 0x1C), d3_rf<M>(el + 0x20), d3_rf<M>(el + 0x24), 0.0f};
    V4 at = v4_ld<M>(box);
    float extent = d3_rf<M>(box + 0x10), child_extent = d3_rf<M>(box + 0x20), offset = d3_rf<M>(box + 0x24);

    uint32_t path[kDeepest], count[kDeepest], depth = 0, room = 0;
    bool make = false;
    for (;;) {
        if (depth == kDeepest) return D3_LIFTED(M, ctx, 0128F188);
        const uint32_t w = M::r32(node + kCount);
        path[depth] = node;
        count[depth++] = w;
        if (w & 1) {
            if ((int32_t)(M::r32(node + kNum) + 1) > (int32_t)kInNode && !(extent <= d3_rf<M>(tree + kLeastExtent)))
                return D3_LIFTED(M, ctx, 0128F188);     // split
            break;
        }
        // does it fit into the loose box of the child its centre is in?
        const V4 off = v4_splat(offset), ce = v4_splat(child_extent);
        const V4 a = (at + off) - c, b = c - (at - off);
        if (v4_bits((V4u)(x + a > ce) & (V4u)(x + b > ce))) break;
        const uint32_t side = (uint32_t)(c[0] > at[0]) << 2 | (uint32_t)(c[1] > at[1]) << 1 | (uint32_t)(c[2] > at[2]);
        room = node + kChildren + side * 4;
        const uint32_t child = M::r32(room);
        if (!child) {
            make = true;
            break;
        }
        at = (V4){fma2(offset, d3_rf<M>(kSigns + (side & 4)), at[0]), fma2(offset, d3_rf<M>(kSigns + (side << 1 & 4)), at[1]),
                  fma2(offset, d3_rf<M>(kSigns + (side << 2 & 4)), at[2]), 0.0f};
        extent = child_extent;
        child_extent = child_extent * d3_rf<M>(kLoose) * d3_rf<M>(kLoose + 4);
        offset = extent - child_extent;
        node = child;
    }
    for (uint32_t i = 0; i < depth; i++) M::w32(path[i] + kCount, count[i] + 2);
    if (make) {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = kNodeSize;
        ctx->gpr[4] = 8;
        D3_CALL(M, ctx, 000107DC);
        const uint32_t child = (uint32_t)ctx->gpr[3];
        if (child) {
            M::w32(child + kHeap, 0);
            M::w32(child + kNum, 0);
            M::w32(child + kMax, 0);
            M::w32(child + kParent, node);
            M::fill(child + kChildren, 0, 32);
            M::w32(child + kCount, 3);
        }
        M::w32(room, child);
        M::w32(tree + kBytes, M::r32(tree + kBytes) + kNodeSize);
        node = child;
    }

    // one more element in the node: 0128ECA8
    const uint32_t num = M::r32(node + kNum);
    uint32_t e;
    if ((int32_t)(num + 1) <= (int32_t)M::r32(node + kMax)) {
        M::w32(node + kNum, num + 1);
        e = elements<M>(node) + num * kElement;
    } else {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = kElement;
        ctx->gpr[4] = node;
        D3_CALL(M, ctx, 0128ECA8);
        e = (uint32_t)ctx->gpr[3];
    }
    if (e) {
        M::move(e, el, 0x44);
        M::w32(e + 0x44, (M::r32(e + 0x44) & 0x1FFFF) | (M::r32(el + 0x44) & 0xFFFE0000));
        M::w32(e + 0x48, 0);
        M::w32(e + 0x4C, 0);
        M::w32(e + 0x50, 0);
        if (e != el) {
            const uint32_t n = M::r32(el + 0x4C);
            if ((int32_t)n > 0) {
                M::w32(e + 0x50, n);
                const uint32_t p = realloc_block<M>(ctx, sp, 0, n << 2);
                M::w32(e + 0x48, p);
                M::move(p, M::r32(el + 0x48), M::r32(el + 0x4C) << 2);
                M::w32(e + 0x4C, M::r32(el + 0x4C));
            }
        }
    }
    M::w32(tree + kBytes, M::r32(tree + kBytes) + kElement);
    place<M>(ctx, sp - 0xB0, M::r32(el), node, M::r32(node + kNum) - 1);
    ctx->gpr[1] = r1;
}
template void d3_OctreeAdd<MemDirect>(ppu_context*);
template void d3_OctreeAdd<MemOverlay>(ppu_context*);
