// D3FN 01360594 PackRect ret=r3 depth=2 state=wip
// (packer, node, width, height, any size): a free place for a width x height rectangle in the packer's binary tree,
// from `node` down; the leaf's index, or -1. Nodes are 20 bytes { first child, second child, x, y, w, h (u16), used }
// in the array at 0x74 (or kept at 0x10 when that is 0; 0x78 is the count). A node with children tries the first
// (recursively) and then goes on with the second. A leaf that is used, too small, or (unless `any size`) would reach
// past the packer's width and height (0, 4) fails; one that fits exactly is the answer; otherwise it is cut in two along
// its longer remainder (two new nodes from 0120BC20, each recorded in the leaf before it is made) and the search goes
// on in the first. The calls are made at the original's stack depth, 0xE0 a level.
// D3ALSO 0120BC20
#include "cpu/decomp.h"

template <class M> void d3_PackRect(ppu_context* ctx)
{
    const uint32_t pk = (uint32_t)ctx->gpr[3];
    const uint64_t a5 = ctx->gpr[5], a6 = ctx->gpr[6], a7 = ctx->gpr[7];
    const uint32_t w = (uint32_t)a5, h = (uint32_t)a6;
    const uint64_t entry = ctx->gpr[1], sp = entry - 0xE0;
    uint64_t r3 = ctx->gpr[4];                       // the node, as its register came; later sign-extended
    const auto nodes = [&]() {
        const uint32_t p = M::r32(pk + 0x74);
        return p ? p : pk + 16;
    };
    const auto alloc = [&]() {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = 20;
        ctx->gpr[4] = pk + 16;
        D3_CALL(M, ctx, 0120BC20);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    const auto fill = [&](uint32_t n, uint32_t x, uint32_t y, uint32_t nw, uint32_t nh) {
        M::w32(n, 0xFFFFFFFFu);
        M::w32(n + 4, 0xFFFFFFFFu);
        M::w16(n + 8, (uint16_t)x);
        M::w16(n + 0xA, (uint16_t)y);
        M::w16(n + 0xC, (uint16_t)nw);
        M::w16(n + 0xE, (uint16_t)nh);
        M::w32(n + 0x10, 0);
    };
    for (;;) {
        const uint32_t at = (uint32_t)r3 * 20u;
        const uint32_t node = nodes() + at;
        const uint32_t second = M::r32(node + 4);
        const uint32_t nw = M::r16(node + 0xC), nx = M::r16(node + 8), nh = M::r16(node + 0xE), ny = M::r16(node + 0xA);
        const uint32_t first = M::r32(node);
        if (first != 0xFFFFFFFFu) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = pk;
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)first;
            ctx->gpr[5] = a5;
            ctx->gpr[6] = a6;
            ctx->gpr[7] = a7;
            d3_PackRect<M>(ctx);
            ctx->gpr[1] = entry;
            if ((int32_t)ctx->gpr[3] != -1) return;
            r3 = (uint64_t)(int64_t)(int32_t)second;
            continue;
        }
        if (M::r32(node + 0x10) || nw < w || nh < h ||
            (!(uint32_t)a7 && ((uint32_t)(nx + w) > M::r32(pk) || (uint32_t)(ny + h) > M::r32(pk + 4)))) {
            ctx->gpr[3] = ~0ull;
            return;
        }
        if (nw == w && nh == h) {
            ctx->gpr[3] = r3;
            return;
        }
        const uint32_t dw = nw - w, dh = nh - h;
        M::w32(node, M::r32(pk + 0x78));
        if (dh < dw) {
            if (const uint32_t n = alloc()) fill(n, nx, ny, w, nh);
            M::w32(nodes() + at + 4, M::r32(pk + 0x78));
            if (const uint32_t n = alloc()) fill(n, nx + w, ny, dw, nh);
        } else {
            if (const uint32_t n = alloc()) fill(n, nx, ny, nw, h);
            M::w32(nodes() + at + 4, M::r32(pk + 0x78));
            if (const uint32_t n = alloc()) fill(n, nx, ny + h, nw, dh);
        }
        r3 = (uint64_t)(int64_t)(int32_t)M::r32(nodes() + at);
    }
}
template void d3_PackRect<MemDirect>(ppu_context*);
template void d3_PackRect<MemOverlay>(ppu_context*);
