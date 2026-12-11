// D3FN 00190260 TransformNoScale ret=f1 unused=r3,v2
// (component, out matrix, out scale): the component's scale (its uniform scale at 0x1B8 times the 3D scale at 0x1BC,
// and, unless its flags at 0x12C have bit 6, its owner's draw scale at 0x6C times 0x70) into `out scale`, and its
// local-to-world matrix (0x90) with that scale divided out of the first three rows into `out matrix`. When all three
// scales are below the constant at 00190254 (or not numbers), `out matrix` is the matrix at 01A0C4C0 instead.
// The division is the vector code's: an estimate 1/x refined three times, r = r * (2 - r * x), each step fused.
// f1 is left holding the third scale (single, as stored), made absolute when the first two were both small (the
// original takes its absolute value in place, in f1, only when it gets to the third test).
#include "cpu/decomp.h"
#include <math.h>

namespace {
enum : uint32_t { kSmall = 0x00190254, kTwo = 0x00190258, kIdentity = 0x01A0C4C0 };

// vmaddfp, one lane: one rounding.
inline float madd(float a, float c, float b) { return fmaf(a, c, b); }
// vnmsubfp, one lane: -(a * c - b).
inline float nmsub(float a, float c, float b) { return -fmaf(a, c, -b); }
inline float inverse(float x, float two)
{
    float r = 1.0f / x;     // vrefp, as the lifted code has it
    for (int i = 0; i < 3; i++) r = madd(r, nmsub(r, x, two), -0.0f);
    return r;
}
// What vmaddfp stores for a NaN in the lifted code.
template <class M> inline void put(uint32_t ea, float f)
{
    if (f != f) M::w32(ea, 0x7FC00000u);
    else d3_wf<M>(ea, f);
}
}  // namespace

template <class M> void d3_TransformNoScale(ppu_context* ctx)
{
    const uint32_t comp = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4], scale = (uint32_t)ctx->gpr[5];
    const float s = d3_rf<M>(comp + 0x1B8);
    float sx = d3_rf<M>(comp + 0x1BC) * s, sy = d3_rf<M>(comp + 0x1C0) * s, sz = d3_rf<M>(comp + 0x1C4) * s;
    d3_wf<M>(scale, sx);
    d3_wf<M>(scale + 4, sy);
    d3_wf<M>(scale + 8, sz);
    const uint32_t owner = M::r32(comp + 0x4C);
    if (owner && !(M::r32(comp + 0x12C) >> 6 & 1)) {
        const float ds = d3_rf<M>(owner + 0x6C);
        sx = sx * (d3_rf<M>(owner + 0x70) * ds);
        sy = sy * (d3_rf<M>(owner + 0x74) * ds);
        sz = sz * (d3_rf<M>(owner + 0x78) * ds);
        d3_wf<M>(scale, sx);
        d3_wf<M>(scale + 4, sy);
        d3_wf<M>(scale + 8, sz);
    }
    const float small = d3_rf<M>(kSmall);
    const bool small_xy = !(fabsf(sx) >= small) && !(fabsf(sy) >= small);
    ctx->fpr[1] = (double)(small_xy ? fabsf(sz) : sz);
    if (small_xy && !(fabsf(sz) >= small)) {
        for (uint32_t k = 0; k < 64; k += 4) M::w32(out + k, M::r32(kIdentity + k));
        return;
    }
    const uint32_t m = comp + 0x90;
    for (uint32_t k = 0; k < 64; k += 4) M::w32(out + k, M::r32(m + k));
    const float two = d3_rf<M>(kTwo);
    const float inv[3] = { inverse(sx, two), inverse(sy, two), inverse(sz, two) };
    for (uint32_t row = 0; row < 3; row++)
        for (uint32_t col = 0; col < 3; col++) {
            const uint32_t at = row * 16 + col * 4;
            put<M>(out + at, madd(d3_rf<M>(m + at), inv[row], -0.0f));
        }
}
template void d3_TransformNoScale<MemDirect>(ppu_context*);
template void d3_TransformNoScale<MemOverlay>(ppu_context*);
