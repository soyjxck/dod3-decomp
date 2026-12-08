// D3FN 00775168 VisitNodeTree ret=none depth=2 state=wip
// (context, nodes, count, flag, a, b, c) (render thread, recursive): each node gets 00774BB8 (context, node, flag byte,
// a, b, c); one it accepts with children (0x48, count 0x4C) has them visited with its answer as the flag.
// D3ALSO 00774BB8 00775168
#include "cpu/decomp.h"

template <class M> void d3_VisitNodeTree(ppu_context* ctx)
{
    const uint32_t cx = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[4];
    const int32_t n = (int32_t)ctx->gpr[5];
    const uint64_t flag = ctx->gpr[6] & 0xFF, a = ctx->gpr[7], b = ctx->gpr[8], c = ctx->gpr[9];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xC0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t node = M::r32(list + (uint32_t)i * 4u);
        ctx->gpr[3] = cx;
        ctx->gpr[4] = node;
        ctx->gpr[5] = flag;
        ctx->gpr[6] = a;
        ctx->gpr[7] = b;
        ctx->gpr[8] = c;
        D3_CALL(M, ctx, 00774BB8);
        const uint64_t r = ctx->gpr[3];
        if (!(uint32_t)r) continue;
        const uint32_t kids = M::r32(node + 0x4C);
        if (!kids) continue;
        ctx->gpr[3] = cx;
        ctx->gpr[4] = M::r32(node + 0x48);
        ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)kids;
        ctx->gpr[6] = r;
        ctx->gpr[7] = a;
        ctx->gpr[8] = b;
        ctx->gpr[9] = c;
        D3_CALL(M, ctx, 00775168);
    }
    ctx->gpr[1] = sp;
}
template void d3_VisitNodeTree<MemDirect>(ppu_context*);
template void d3_VisitNodeTree<MemOverlay>(ppu_context*);
