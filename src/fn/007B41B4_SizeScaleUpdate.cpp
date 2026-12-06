// D3FN 007B41B4 SizeScaleUpdate ret=none unused=r3,f1 depth=3
// UParticleModuleSizeScale::Update(Owner, Offset, DeltaTime): every particle's size is its base size times a value out of a
// table, by its time. Anything but a plain table goes to the lifted body.
#include "d3/gcm.h"
#include "d3/distribution_table.h"
D3_LIFTED_DECL(007B41B4);

template <class M> void d3_SizeScaleUpdate(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[4], d = (uint32_t)ctx->gpr[3] + 68;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) return;
    if (!d3p_has_table<M>(d)) return D3_LIFTED(M, ctx, 007B41B4);
    const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
    d3p_table t;
    d3p_load<M>(t, d);
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) continue;
        const d3p_v4 v = w3at::value3<M>(t, d3_rf<M>(p + kPRelativeTime));
        const d3p_v4 base = d3p_ld3<M>(p + kPBaseSize), size = d3p_mul(base, v);
        const float x = d3p_x(size), y = d3p_y(size), z = d3p_z(size);
        if (__builtin_expect(x != x || y != y || z != z, 0))
            d3p_st3<M>(p + kPSize, d3p_set(w3at::mul(d3p_x(base), d3p_x(v)), w3at::mul(d3p_y(base), d3p_y(v)), w3at::mul(d3p_z(base), d3p_z(v)), 0.0f));
        else d3p_st3<M>(p + kPSize, size);
    }
}
template void d3_SizeScaleUpdate<MemDirect>(ppu_context*);
template void d3_SizeScaleUpdate<MemOverlay>(ppu_context*);
