// A pawn's material values: one scalar parameter of all its material instances (009965D0), and the shadow's (0099BCA8).
#pragma once
#include "d3/pawn.h"

namespace d3pawn {

// 009965D0: (pawn, name, value). Most of the time every instance has the value already. r1 as the caller has it.
template <class M> inline void set_all_scalars(ppu_context* ctx, uint32_t p, uint64_t name, double value)
{
    const uint64_t sp = ctx->gpr[1], raw = __builtin_bswap64(name);
    for (int32_t i = 0; i < (int32_t)M::r32(p + 0x21A4); i++) {
        const uint32_t m = M::r32(M::r32(p + 0x21A0) + (uint32_t)i * 4), d = slot<M>(m, 0x1F4);
        if (d == 0x01932490) {                              // 0020A788: nothing to do when the first of that name has it
            uint32_t at = M::r32(m + 0x22C);
            bool has = false;
            for (int32_t n = (int32_t)M::r32(m + 0x230); n > 0; n--, at += 28) {
                uint64_t v;
                M::rd(at, &v, 8);
                if (v != raw) continue;
                has = (double)d3_rf<M>(at + 8) == value;
                break;
            }
            if (has) continue;
        }
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = m;
        ctx->gpr[4] = name;
        ctx->fpr[1] = value;
        vcall<M>(ctx, d);
        ctx->gpr[1] = sp;
    }
}

// the virtual at + 0xD30
template <class M> inline void set_scalars(ppu_context* ctx, uint32_t p, uint64_t name, double value)
{
    const uint32_t d = slot<M>(p, 0xD30);
    if (d == 0x01961218) {
        set_all_scalars<M>(ctx, p, name, value);
        return;
    }
    ctx->gpr[3] = p;
    ctx->gpr[4] = name;
    ctx->fpr[1] = value;
    vcall<M>(ctx, d);
}

// 0099BCA8: the strength of the shadow (or of "Intensity7") goes towards its end value. r1 as the caller has it.
template <class M> inline void shadow_value(ppu_context* ctx, uint32_t p)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t mode = M::r8(p + 0x5E0);
    if (M::r32(p + 0x2ADC) & 0x40000) M::w32(p + 0x2D2C, 0x3ECCCCCD);
    else {
        const uint32_t f = M::r32(p + 0x524);
        const float step = d3_rf<M>(0x0099BC98), v = d3_rf<M>(p + 0x2D2C), dt = d3_rf<M>(p + 0x51C);
        if (f & 4) {
            const float low = d3_rf<M>(0x0099BC9C), to = -d3v::fma1(dt, step, -v);
            d3_wf<M>(p + 0x2D2C, (double)low - (double)to >= 0.0 ? low : to);
        } else {
            const float to = d3v::fma1(dt, step, v), high = d3_rf<M>(0x0099BCA0);
            d3_wf<M>(p + 0x2D2C, (double)to - (double)high >= 0.0 ? high : to);
        }
    }
    ctx->gpr[1] = sp - 0x80 - 0x70;
    const uint32_t out = (uint32_t)(sp - 0x80) + 0x70;
    ctx->gpr[3] = out;
    ctx->gpr[4] = high_mode(mode) ? 0x016214D8 : 0x016214E8;        // "ShadowIntensity", "Intensity7"
    ctx->gpr[5] = 0;
    ctx->gpr[6] = 1;
    D3_CALL(M, ctx, 0004F930);
    ctx->gpr[1] = sp - 0x80;
    set_scalars<M>(ctx, p, M::r64(out), d3_rf<M>(p + 0x2D2C));
    ctx->gpr[1] = sp;
}

}  // namespace d3pawn
