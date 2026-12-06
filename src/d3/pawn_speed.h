// Where a pawn is in its animation (009362E8), and which weight of its motion holds there (00959A14).
#pragma once
#include "d3/pawn.h"

namespace d3pawn {

// the virtual at + 0x57C: 009362E8
template <class M> inline double anim_place(ppu_context* ctx, uint32_t p)
{
    const uint32_t d = slot<M>(p, 0x57C);
    if (d == 0x019602B0) {
        const uint32_t s = M::r32(p + 0x604 + M::r32(p + 0x60C) * 4);
        return s ? d3_rf<M>(s + 0xC4) * d3_rf<M>(0x009362E4) : d3_rf<M>(0x009362E0);
    }
    ctx->gpr[3] = p;
    vcall<M>(ctx, d);
    return ctx->fpr[1];
}

// 00959A14. r1 as the caller has it.
template <class M> inline uint32_t weight_class(ppu_context* ctx, uint32_t p)
{
    uint32_t v = M::r8(p + 0x1034);
    uint32_t cfg = M::r32(p + 0x5EC);
    if (cfg) {
        const uint32_t own = M::r8(cfg + 0x120);
        if (own) {
            if (!(M::r32(cfg + 0x13C) & 0x80000000)) v = own;
            else if (M::r32(cfg + 0x14C) & 0x400000) {
                const uint64_t sp = ctx->gpr[1];
                ctx->gpr[1] = sp - 0x90;
                const double at = anim_place<M>(ctx, p);
                ctx->gpr[1] = sp;
                cfg = M::r32(p + 0x5EC);
                if (!((double)(float)(double)(int32_t)M::r32(cfg + 0x228) > at) && !(at > (double)(float)(double)(int32_t)M::r32(cfg + 0x22C)))
                    v = M::r8(cfg + 0x120);
            }
        }
    }
    if (const uint32_t a = M::r8(p + 0x1035)) v = a;
    if (const uint32_t b = M::r8(p + 0x1036)) v = b;
    return v;
}

}  // namespace d3pawn
