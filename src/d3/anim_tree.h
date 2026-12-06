/*
 * The animation tree's tick: the nodes' TickAnim functions that are met most,
 * as values in registers, to be called from each other.
 *
 * UAnimNode: +3C the USkeletalMeshComponent, +40 flags, +44 the tick it was
 * ticked in, +48, +50 its place in the component's arrays, +58 its weight.
 * UAnimNodeBlendBase: +B4 TArray<FAnimBlendChild>, 24 bytes each: +08 the
 * node, +0C its weight.
 * USkeletalMeshComponent: +218 the weights of all nodes, by place.
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"

/* A node's virtual function at `slot`: its code. */
template <class M> static inline uint32_t d3_vcode(uint32_t object, uint32_t slot) { return M::r32(M::r32(M::r32(object) + slot)); }

/* 0034F9B0, UAnimNodeBlendBase's slot 1EC: the weight of child i added to its node's. */
template <class M> static inline void d3_child_weight(uint32_t self, uint32_t i)
{
    const uint32_t c = M::r32(self + 0xB4) + i * 24;
    const uint32_t node = M::r32(c + 8);
    if (!node) return;
    const uint32_t at = M::r32(M::r32(self + 0x3C) + 0x218) + M::r32(node + 0x50) * 4;
    const float one = d3_rf<M>(0x0008C3F0);
    const float w = d3v::fma1(d3_rf<M>(self + 0x58), d3_rf<M>(c + 0xC), d3_rf<M>(at));
    d3_wf<M>(at, w - one >= 0.0f ? one : w);
}
/* The loop at the end of the blend nodes' TickAnim: slot 1EC for every child. */
template <class M> static inline void d3_child_weights(ppu_context* ctx, uint32_t self)
{
    const int32_t n = (int32_t)M::r32(self + 0xB8);
    if (n <= 0) return;
    const uint32_t code = d3_vcode<M>(self, 0x1EC);
    if (code == 0x0034F9B0) {
        /* The places of the children's nodes are read ahead of the sums: each is a line of memory of its own. */
        const uint32_t children = M::r32(self + 0xB4);
        uint32_t weights = 0;
        float mine = 0, one = 0;
        for (int32_t i = 0; i < n; i++) {
            const uint32_t c = children + (uint32_t)i * 24, node = M::r32(c + 8);
            if (!node) continue;
            if (!weights) {
                weights = M::r32(M::r32(self + 0x3C) + 0x218);
                mine = d3_rf<M>(self + 0x58);
                one = d3_rf<M>(0x0008C3F0);
            }
            const uint32_t at = weights + M::r32(node + 0x50) * 4;
            const float w = d3v::fma1(mine, d3_rf<M>(c + 0xC), d3_rf<M>(at));
            d3_wf<M>(at, w - one >= 0.0f ? one : w);
        }
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    for (int32_t i = 0; i < n; i++) {
        ctx->gpr[3] = self;
        ctx->gpr[4] = (uint64_t)i;
        d3_icall<M>(ctx, i ? d3_vcode<M>(self, 0x1EC) : code);
    }
    ctx->gpr[1] = sp;
}

/* 00365C88, UAnimNodeBlendList::TickAnim */
template <class M> static inline void d3_tick_blend_list(ppu_context* ctx, uint32_t self, float dt)
{
    const uint64_t sp = ctx->gpr[1];
    if ((M::r32(self + 0x40) >> 30 & 1) && (M::r32(self + 0xDC) >> 30 & 1)) {
        const int32_t active = (int32_t)M::r32(self + 0xD8);
        if (active >= 0 && active < (int32_t)M::r32(self + 0xB8) &&
            d3_rf<M>(M::r32(self + 0xB4) + (uint32_t)active * 24 + 0xC) != d3_rf<M>(0x001B3910)) {
            ctx->gpr[1] = sp - 0x90;
            ctx->gpr[3] = self;
            ctx->gpr[4] = (uint64_t)(int64_t)active;
            ctx->fpr[1] = d3_rf<M>(0x001B3914);
            d3_icall<M>(ctx, d3_vcode<M>(self, 0x1F0));
            ctx->gpr[1] = sp;
        }
    }
    const float left = d3_rf<M>(self + 0xD4);
    if (!(left <= d3_rf<M>(0x001B3914))) {
        const int32_t n = (int32_t)M::r32(self + 0xB8);
        if (left > dt) {
            for (int32_t i = 0; i < n; i++) {
                const uint32_t c = M::r32(self + 0xB4) + (uint32_t)i * 24;
                const float w = d3_rf<M>(c + 0xC), t = d3_rf<M>(M::r32(self + 0xC8) + (uint32_t)i * 4);
                d3_wf<M>(c + 0xC, d3v::fma1((t - w) / left, dt, w));
            }
            d3_wf<M>(self + 0xD4, left - dt);
        } else {
            M::w32(self + 0xD4, 0);
            for (int32_t i = 0; i < n; i++)
                M::w32(M::r32(self + 0xB4) + (uint32_t)i * 24 + 0xC, M::r32(M::r32(self + 0xC8) + (uint32_t)i * 4));
        }
    }
    d3_child_weights<M>(ctx, self);
}

/* 00359E18, UAnimNodeBlend::TickAnim */
template <class M> static inline void d3_tick_blend(ppu_context* ctx, uint32_t self, float dt)
{
    const float left = d3_rf<M>(self + 0xD0);
    float w = d3_rf<M>(self + 0xC8);
    const uint32_t children = M::r32(self + 0xB4);
    if (!(left <= d3_rf<M>(0x00089B90))) {
        if (left > dt) {
            const float step = (d3_rf<M>(self + 0xCC) - w) / left;
            d3_wf<M>(self + 0xD0, left - dt);
            w = d3v::fma1(step, dt, w);
        } else {
            w = d3_rf<M>(self + 0xCC);
            M::w32(self + 0xD0, 0);
        }
        d3_wf<M>(self + 0xC8, w);
    }
    d3_wf<M>(children + 0xC, d3_rf<M>(0x00089B94) - w);
    d3_wf<M>(children + 0x24, w);
    d3_child_weights<M>(ctx, self);
}

/* TickAnim of a node (slot 15C), whatever its class. */
template <class M> static inline void d3_tick_node(ppu_context* ctx, uint32_t node, float dt)
{
    const uint32_t code = d3_vcode<M>(node, 0x15C);
    switch (code) {
    case 0x0034B28C: d3_child_weights<M>(ctx, node); return;      /* UAnimNodeBlendBase */
    case 0x00359E18: d3_tick_blend<M>(ctx, node, dt); return;     /* UAnimNodeBlend */
    case 0x00365C88: d3_tick_blend_list<M>(ctx, node, dt); return; /* UAnimNodeBlendList */
    }
    ctx->gpr[3] = node;
    ctx->fpr[1] = dt;
    d3_icall<M>(ctx, code);
}
