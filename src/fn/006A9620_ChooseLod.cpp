// D3FN 006A9620 ChooseLod ret=r3,f1 depth=2
// (component, view, -, -, r6) (the static mesh LOD pick): a forced LOD (0xB8) above 0 gives min(it, the mesh's LOD
// count 0x40) - 1. Otherwise the bounds (component 4: origin 0x3C, extent 0x48) as a box built in the frame at 0x8C
// (its valid byte 1, the other three bytes of that word r6's, as the original's insert leaves them) go through
// 00E9740C (out at 0x70, 25); the squared distance from the view's point (0x370) to that box, times the view's LOD
// scale (0x4F0) squared, is compared with each LOD's range from the last (count 0xB0) down: LOD i covers
// [i, i + 1) * scale (0xBC) * the mesh's 0x54 / the LOD count, squared, the last one up to the constant at
// 0016D1FC. Returns the first LOD whose range holds it, else -1. The box's corners are stored with PPC NaN steps.
// f1 is left with the squared distance (before the scale), untouched with a forced LOD, as the original leaves it.
// D3ALSO 00E9740C
#include "d3/ppc_fp.h"

template <class M> void d3_ChooseLod(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], view = (uint32_t)ctx->gpr[4];
    const int32_t forced = (int32_t)M::r32(s + 0xB8);
    if (forced > 0) {
        const int32_t n = (int32_t)M::r32(M::r32(s + 0xA4) + 0x40);
        ctx->gpr[3] = (uint64_t)(int64_t)((n <= forced ? n : forced) - 1);
        return;
    }
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xF0);
    const uint32_t b = M::r32(s + 4);
    const float vx = d3_rf<M>(view + 0x370), vy = d3_rf<M>(view + 0x374), vz = d3_rf<M>(view + 0x378);
    const float ox = d3_rf<M>(b + 0x3C), ex = d3_rf<M>(b + 0x48), oy = d3_rf<M>(b + 0x40), ey = d3_rf<M>(b + 0x4C);
    const float oz = d3_rf<M>(b + 0x44), ez = d3_rf<M>(b + 0x50);
    d3_wf<M>(sp + 0x8C, fp::Ppc::sub(ox, ex));
    d3_wf<M>(sp + 0x90, fp::Ppc::sub(oy, ey));
    d3_wf<M>(sp + 0x94, fp::Ppc::sub(oz, ez));
    d3_wf<M>(sp + 0x98, fp::Ppc::add(ox, ex));
    d3_wf<M>(sp + 0x9C, fp::Ppc::add(oy, ey));
    d3_wf<M>(sp + 0xA0, fp::Ppc::add(oz, ez));
    M::w32(sp + 0xA4, ((uint32_t)ctx->gpr[6] & 0x00FFFFFFu) | 0x01000000u);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)sp + 0x70;
    ctx->gpr[4] = (uint64_t)sp + 0x8C;
    ctx->gpr[5] = 25;
    D3_CALL(M, ctx, 00E9740C);
    ctx->gpr[1] = entry;
    float d = d3_rf<M>(0x0016D1F8);
    const auto axis = [&](float v, float lo, float hi, bool first) {
        float t;
        if (!(v >= lo)) t = v - lo;
        else if (!(v <= hi)) t = v - hi;
        else return;
        d = first ? t * t : d3v::fma1(t, t, d);
    };
    axis(vx, d3_rf<M>(sp + 0x70), d3_rf<M>(sp + 0x7C), true);
    axis(vy, d3_rf<M>(sp + 0x74), d3_rf<M>(sp + 0x80), false);
    axis(vz, d3_rf<M>(sp + 0x78), d3_rf<M>(sp + 0x84), false);
    ctx->fpr[1] = d;
    const uint32_t mesh = M::r32(s + 0xA4);
    for (int32_t i = (int32_t)M::r32(s + 0xB0) - 1; i >= 0; i--) {
        const int32_t n = (int32_t)M::r32(mesh + 0x40);
        const float scale = d3_rf<M>(s + 0xBC), base = d3_rf<M>(mesh + 0x54), fn = (float)(double)n;
        const float lo = (float)(double)i * scale * base / fn;
        float hi = (float)(double)(i + 1) * scale * base / fn;
        if (i + 1 == n) hi = d3_rf<M>(0x0016D1FC);
        const float ls = d3_rf<M>(view + 0x4F0);
        const float dd = d * (ls * ls);
        if (dd < lo * lo) continue;
        if (dd > hi * hi || dd == hi * hi) continue;
        ctx->gpr[3] = (uint64_t)(int64_t)i;
        return;
    }
    ctx->gpr[3] = ~0ull;
}
template void d3_ChooseLod<MemDirect>(ppu_context*);
template void d3_ChooseLod<MemOverlay>(ppu_context*);
