// D3FN 007AD320 DynamicParameterUpdate ret=f1 unused=r3 depth=3
// UParticleModuleParameterDynamic::Update(Owner, Offset, DeltaTime): up to four numbers a particle gives its material, out of
// tables by the particle's or the emitter's time, times a part of its velocity. The sets of numbers the game has code of its
// own for (one, the first two, three, all four); other sets and anything but plain tables go to the lifted body.
// A parameter: +8 bit 31 the emitter's time, +0xC which part of the velocity, +0x10 bit 31 the table too, +0x14 its table.
#include "d3/gcm.h"
#include "d3/distribution_table.h"
D3_LIFTED_DECL(007AD320);

template <class M> void d3_DynamicParameterUpdate(ppu_context* ctx)
{
    const uint32_t module = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4], at = (uint32_t)ctx->gpr[5];
    const uint32_t mask = M::r32(module + 0x50);
    if (!mask || !inst) return;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) return;
    const uint32_t data = M::r32(inst + kInstData);
    if (!data) return;
    const uint32_t indices = M::r32(inst + kInstIndices);
    if (!indices) return;
    if (!(mask == 15 || mask == 7 || mask == 3 || (mask < 16 && !(mask & (mask - 1))))) return D3_LIFTED(M, ctx, 007AD320);

    const bool scaled = M::r32(module + 0x54) >> 31;
    struct Param {
        d3p_table t;
        uint32_t to;
        int by;                 // 0 nothing, 1 to 3 a part of the velocity, 4 its length
        bool emitter, table;
    } params[4];
    int n = 0;
    for (uint32_t k = 0; k < 4; k++) {
        if (!(mask >> k & 1)) continue;
        const uint32_t d = M::r32(module + 0x44) + k * 48;
        Param& q = params[n++];
        q.to = at + k * 4;
        q.emitter = M::r32(d + 8) >> 31;
        q.by = 0;
        q.table = true;
        if (scaled) {
            const uint8_t by = M::r8(d + 0xC);
            q.by = by <= 4 ? by : 0;
            q.table = (M::r32(d + 0x10) >> 31) || by == 0;
        }
        if (!q.table) continue;
        if (!d3p_has_table<M>(d + 0x14)) return D3_LIFTED(M, ctx, 007AD320);
        d3p_load<M>(q.t, d + 0x14);
    }
    const uint32_t stride = M::r32(inst + kInstStride);
    const float one = d3_rf<M>(0x0008C3F0);
    // A virtual slot, so hand back the original's f1: the DeltaTime passed in unless a number was written, then the
    // last one written. r3: on the two- to four-number paths, 00105B78's scratch (a table entry's address) inside
    // the lookup w3at::value replaces; not reachable natively (Mac's liveness pass to prove unused).
    float lastv = 0.0f;
    bool wrote = false;
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) continue;
        for (int k = 0; k < n; k++) {
            const Param& q = params[k];
            float v = one;
            if (q.table) v = w3at::value<M>(q.t, d3_rf<M>(q.emitter ? inst + 0xE4 : p + kPRelativeTime));
            if (scaled) {
                float by = one;
                if (q.by == 4) {
                    const float x = d3_rf<M>(p + 0x30), y = d3_rf<M>(p + 0x34), z = d3_rf<M>(p + 0x38);
                    by = (float)__builtin_sqrt((double)w3at::madds(z, z, w3at::madds(x, x, w3at::mul(y, y))));
                } else if (q.by) by = d3_rf<M>(p + 0x2C + 4 * (uint32_t)q.by);
                v = w3at::mul(v, by);
            }
            d3_wf<M>(p + q.to, v);
            lastv = v;
            wrote = true;
        }
    }
    if (wrote) ctx->fpr[1] = (double)lastv;
}
template void d3_DynamicParameterUpdate<MemDirect>(ppu_context*);
template void d3_DynamicParameterUpdate<MemOverlay>(ppu_context*);
