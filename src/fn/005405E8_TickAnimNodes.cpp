// D3FN 005405E8 TickAnimNodes ret=none unused=r3,f1 depth=3
// USkeletalMeshComponent::TickAnimNodes: the animation tree's nodes, parents before children, each ticked when its
// weight is above zero. The nodes' own functions that are met most are called directly (anim_tree.h).
#include "d3/anim_tree.h"
// D3ALSO 0034F9B0 00365C88 00359E18 0034B28C

namespace {
enum : uint32_t {
    kAnimTree = 0x1F0,      // USkeletalMeshComponent
    kTickArray = 0x1F4,     // TArray<UAnimNode*>; count at 0x1F8
    kAlwaysTick = 0x200,    // TArray<UAnimNode*>; count at 0x204
    kRelevant = 0x20C,      // TArray<UBOOL>, by place in the tick array
    kWeights = 0x218,       // TArray<FLOAT>, the same
    kTickTag = 0x38C,
    kInitTag = 0x390,
    kFlags = 0x3AC,
};
template <class M> inline void vcall(ppu_context* ctx, uint32_t node, uint32_t slot)
{
    ctx->gpr[3] = node;
    d3_icall<M>(ctx, d3_vcode<M>(node, slot));
}
}  // namespace

template <class M> void d3_TickAnimNodes(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const float dt = (float)ctx->fpr[1];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xC0;
    D3_CALL(M, ctx, 0036DDD4);
    uint32_t tree = 0;
    if (const uint32_t anim = M::r32(self + kAnimTree)) {
        uint32_t cls = M::r32(0x0199958C);
        if (!cls) {
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 0026E1A8);
            M::w32(0x0199958C, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 0026E068);
            cls = M::r32(0x0199958C);
        }
        if (!cls) tree = anim;
        else
            for (uint32_t c = M::r32(anim + 0x34); c; c = M::r32(c + 0x40))
                if (c == cls) {
                    tree = anim;
                    break;
                }
        if (tree) {
            if ((M::r32(tree + 0xCC) >> 30 & 1) && M::r32(self + 0x29C)) {
                ctx->gpr[1] = sp;
                return;
            }
            ctx->gpr[3] = tree;
            D3_CALL(M, ctx, 0036FFFC);
        }
    }
    const uint32_t n = M::r32(self + kTickArray + 4);
    M::fill(M::r32(self + kWeights), 0, n * 4);
    M::w32(self + kTickTag, M::r32(self + kTickTag) + 1);
    M::w32(M::r32(self + kWeights), 0x3F800000);
    const float zero = (int32_t)n > 0 ? d3_rf<M>(0x0034A550) : 0;
    /* A node's own function may change anything of the component: what the loop holds is read again after one. */
    uint32_t relevant = 0, weights = 0, nodes = 0;
    bool known = false;
    for (uint32_t i = 0; (int32_t)i < (int32_t)n; i++) {
        if (!known) {
            relevant = M::r32(self + kRelevant);
            weights = M::r32(self + kWeights);
            nodes = M::r32(self + kTickArray);
            known = true;
        }
        const uint32_t was = relevant + i * 4, wp = weights + i * 4;
        uint32_t node;
        const float w0 = d3_rf<M>(wp);
        if (M::r32(was) == 0) {
            if (w0 <= zero) continue;
            M::w32(was, 1);
            node = M::r32(nodes + i * 4);
            M::w32(node + 0x40, M::r32(node + 0x40) | 0xC0000000u);
            vcall<M>(ctx, node, 0x184);
            known = false;
            node = M::r32(M::r32(self + kTickArray) + i * 4);
        } else {
            node = M::r32(nodes + i * 4);
            if (!(w0 > zero)) {
                M::w32(was, 0);
                M::w32(node + 0x44, M::r32(self + kTickTag));
                vcall<M>(ctx, node, 0x188);
                known = false;
                M::w32(node + 0x40, M::r32(node + 0x40) & 0x3FFFFFFFu);
                M::w32(node + 0x58, M::r32(wp));
                continue;
            }
            M::w32(node + 0x40, M::r32(node + 0x40) & ~0x40000000u);
        }
        M::w32(node + 0x58, M::r32(wp));
        const uint32_t tag = M::r32(self + kInitTag);
        if (M::r32(node + 0x48) != tag) {
            M::w32(node + 0x48, tag);
            vcall<M>(ctx, node, 0x148);
            known = false;
        }
        if ((M::r32(self + kFlags) >> 31) && !(M::r32(node + 0x40) >> 29 & 1)) continue;
        M::w32(node + 0x44, M::r32(self + kTickTag));
        d3_tick_node<M>(ctx, node, dt);
        known = false;
    }
    int32_t count = (int32_t)M::r32(self + kAlwaysTick + 4);
    for (int32_t i = 0, seen = count; i < count; i++) {
        const uint32_t node = M::r32(M::r32(self + kAlwaysTick) + (uint32_t)i * 4);
        const uint32_t tag = M::r32(self + kInitTag);
        if (M::r32(node + 0x48) != tag) {
            M::w32(node + 0x48, tag);
            vcall<M>(ctx, node, 0x148);
            count = (int32_t)M::r32(self + kAlwaysTick + 4);
        }
        const uint32_t tick = M::r32(self + kTickTag);
        if (M::r32(node + 0x44) != tick) {
            M::w32(node + 0x44, tick);
            d3_tick_node<M>(ctx, node, dt);
            count = (int32_t)M::r32(self + kAlwaysTick + 4);
            if (seen != count) {
                seen = count;
                i = 0;
            }
        }
    }
    if (tree && !(M::r32(self + kFlags) >> 31)) {
        ctx->gpr[3] = tree;
        ctx->fpr[1] = dt;
        D3_CALL(M, ctx, 003700B8);
    }
    ctx->gpr[1] = sp;
}
template void d3_TickAnimNodes<MemDirect>(ppu_context*);
template void d3_TickAnimNodes<MemOverlay>(ppu_context*);
