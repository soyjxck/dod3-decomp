// D3FN 00783CC0 ParticleBounds ret=r3,f1,v2 depth=2
// D3ALSO 00725A64
// UParticleSystemComponent::UpdateBounds: the box around its emitters' boxes, a little larger, or the template's own box
// moved with the component; and the sphere around it.
// A virtual slot, so it hands back what the original leaves: r3 the flag's bit or the constants' address, f1 the
// component's +C8 or the new middle's y, v2 what 00104450 leaves for the template's box (else as the calls leave it).
#include "d3/mesh_emitter.h"

namespace {
inline float sqrts(float x) { return (float)__builtin_sqrt((double)x); }
}

template <class M> void d3_ParticleBounds(ppu_context* ctx)
{
    const uint32_t comp = (uint32_t)ctx->gpr[3];
    if (M::r32(comp + 0x224) >> 18 & 1) {
        ctx->gpr[3] = 1;
        ctx->fpr[1] = d3_rf<M>(comp + 0xC8);
        return;
    }
    d3p_v4 lo, hi;
    const float half = d3_rf<M>(0x00783CB8);
    const uint32_t tmpl = M::r32(comp + 0x1D8);
    if (tmpl && (M::r32(tmpl + 0x64) >> 28 & 1)) {
        if (M::r8(tmpl + 0x90 + 24)) {
            lo = d3p_ld3<M>(tmpl + 0x90);
            hi = d3p_ld3<M>(tmpl + 0x9C);
            w3am::transform_box<M>(lo, hi, comp + 0x90);
            const float top = d3p_z(hi);            // v2: the box's top z in all four words, as stored (big-endian)
            uint32_t w;
            memcpy(&w, &top, 4);
            w = __builtin_bswap32(w);
            const uint32_t v2[4] = { w, w, w, w };
            memcpy(&ctx->vr[2], v2, 16);
        } else lo = hi = d3p_zero();
    } else {
        lo = hi = d3p_ld3<M>(comp + 0xC0);
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x160;
        for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(comp + 0x1EC); i++) {
            const uint32_t inst = M::r32(M::r32(comp + 0x1E8) + i * 4);
            if (!inst || (int32_t)M::r32(inst + kInstCount) <= 0) continue;
            uint32_t box = inst + kInstBox;
            const uint32_t code = M::r32(M::r32(M::r32(inst) + 0x44));
            if (code != 0x00725A64) {                   // (only the base class's is known: the box is kept in the instance)
                box = (uint32_t)ctx->gpr[1] + 280;
                ctx->gpr[3] = box;
                ctx->gpr[4] = inst;
                d3_icall<M>(ctx, code);
            }
            if (!M::r8(box + 24)) continue;
            const d3p_v4 a = d3p_ld3<M>(box), b = d3p_ld3<M>(box + 12);
            lo = d3p_sel_ge(lo, a, a, lo);
            hi = d3p_sel_ge(hi, b, hi, b);
        }
        ctx->gpr[1] = sp;
        const d3p_v4 size = d3p_mul(d3p_sub(hi, lo), d3p_set1(half)), more = d3p_set1(d3_rf<M>(0x00783CBC));
        lo = d3p_neg(d3p_madds(size, more, d3p_neg(lo)));
        hi = d3p_madds(size, more, hi);
    }
    const d3p_v4 ext = d3p_mul(d3p_sub(hi, lo), d3p_set1(half));
    const float x = d3p_x(ext), y = d3p_y(ext), z = d3p_z(ext);
    d3p_st3<M>(comp + 0x68, ext);
    d3p_st3<M>(comp + 0x5C, d3p_add(lo, ext));
    d3_wf<M>(comp + 0x74, sqrts(d3p_fmadds(z, z, d3p_fmadds(x, x, y * y))));
    ctx->gpr[3] = 0x00783CB8;
    ctx->fpr[1] = d3_rf<M>(comp + 0x60);
}
template void d3_ParticleBounds<MemDirect>(ppu_context*);
template void d3_ParticleBounds<MemOverlay>(ppu_context*);
